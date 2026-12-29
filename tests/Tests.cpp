// Run without arguments for the unit tests, or with image files to print what
// is tracked in each of them:  wpo_tests photo.jpg ...
#include "camera/CameraInput.h"
#include "osc/OscOutput.h"
#include "tracking/HandTracker.h"
#include "tracking/TrackingWorker.h"

#include <WpoModels.h>

#include <chrono>
#include <iostream>

using namespace wpo;

namespace
{
std::span<const std::byte> bytes (const char* data, int size)
{
    return std::as_bytes (std::span (data, static_cast<size_t> (size)));
}

std::unique_ptr<HandTracker> makeHandTracker()
{
    return std::make_unique<HandTracker> (HandTracker::Models {
        .palmDetector = bytes (WpoModels::hand_detector_onnx, WpoModels::hand_detector_onnxSize),
        .landmarks = bytes (WpoModels::hand_landmarks_detector_onnx, WpoModels::hand_landmarks_detector_onnxSize),
        .gestureEmbedder = bytes (WpoModels::gesture_embedder_onnx, WpoModels::gesture_embedder_onnxSize),
        .gestureClassifier = bytes (WpoModels::canned_gesture_classifier_onnx, WpoModels::canned_gesture_classifier_onnxSize) });
}

Frame makeBlankFrame()
{
    return CameraInput::makeFrame (juce::Image (juce::Image::ARGB, 640, 480, true, juce::SoftwareImageType()));
}

TrackedHand makeHand (int id, bool isRight, float x)
{
    TrackedHand hand;
    hand.id = id;
    hand.isRight = isRight;
    hand.confidence = 0.9f;
    hand.landmarks.fill ({ x, 0.5f, -0.1f });
    return hand;
}

struct OscTests final : juce::UnitTest
{
    OscTests() : UnitTest ("OSC") {}

    void runTest() override
    {
        TrackingResult result;
        result.hands = { makeHand (0, true, 0.25f) };
        result.hands[0].gesture = "Victory";
        result.hands[0].gestureScore = 0.8f;

        beginTest ("mediapipe2osc format is 63 floats, x mirrored");
        {
            const auto messages = OscOutput::makeMessages (result, OscOutput::Format::mediapipe2osc, true);
            expectEquals ((int) messages.size(), 1);
            expect (messages[0].getAddressPattern().toString() == "/right");
            expectEquals (messages[0].size(), 63);
            expectEquals (messages[0][0].getFloat32(), 0.75f);
            expectEquals (messages[0][1].getFloat32(), 0.5f);
            expectEquals (messages[0][2].getFloat32(), -0.1f);
        }

        beginTest ("mediapipe2osc format is silent without hands");
        expect (OscOutput::makeMessages ({}, OscOutput::Format::mediapipe2osc, true).empty());

        beginTest ("Standard format");
        {
            const auto messages = OscOutput::makeMessages (result, OscOutput::Format::standard, false);
            expectEquals ((int) messages.size(), 4);
            expect (messages[0].getAddressPattern().toString() == "/hand/left/present");
            expectEquals (messages[0][0].getInt32(), 0);
            expect (messages[1].getAddressPattern().toString() == "/hand/right/present");
            expectEquals (messages[1][0].getInt32(), 1);
            expect (messages[2].getAddressPattern().toString() == "/hand/right/landmarks");
            expectEquals (messages[2].size(), 63);
            expectEquals (messages[2][0].getFloat32(), 0.25f);
            expect (messages[3].getAddressPattern().toString() == "/hand/right/gesture");
            expect (messages[3][0].getString() == "Victory");
            expectEquals (messages[3][1].getFloat32(), 0.8f);
        }

        beginTest ("Messages arrive over UDP");
        {
            juce::DatagramSocket socket;
            expect (socket.bindToPort (0, "127.0.0.1"));
            OscOutput output;
            output.setFormat (OscOutput::Format::mediapipe2osc);
            expect (output.connect ("127.0.0.1", socket.getBoundPort()));
            expect (output.send (result));
            expectEquals (socket.waitUntilReady (true, 2000), 1);
            char buffer[2048];
            // "/right" padded to 8, ",fff..." padded to 68, 63 floats
            expectEquals (socket.read (buffer, sizeof (buffer), false), 8 + 68 + 63 * 4);
        }
    }
};

struct SmootherTests final : juce::UnitTest
{
    SmootherTests() : UnitTest ("Smoothing") {}

    float run (LandmarkSmoother& smoother, float x, double time)
    {
        TrackingResult result;
        result.hands = { makeHand (0, true, x) };
        smoother.process (result, time);
        return result.hands[0].landmarks[0].x;
    }

    void runTest() override
    {
        beginTest ("Off leaves values alone");
        LandmarkSmoother smoother;
        run (smoother, 0.2f, 0.0);
        expectEquals (run (smoother, 0.8f, 0.033), 0.8f);

        beginTest ("On reduces jitter but settles on the target");
        smoother.setAmount (1.0f);
        expectEquals (run (smoother, 0.5f, 1.0), 0.5f);
        const float jittered = run (smoother, 0.51f, 1.033);
        expect (jittered > 0.5f && jittered < 0.505f);

        float value = 0.0f;
        for (int i = 0; i < 90; ++i)
            value = run (smoother, 0.9f, 1.1 + i * 0.033);
        expectWithinAbsoluteError (value, 0.9f, 0.01f);

        beginTest ("A hand that comes back starts afresh");
        TrackingResult empty;
        smoother.process (empty, 5.0);
        expectEquals (run (smoother, 0.1f, 5.033), 0.1f);
    }
};

struct WorkerTests final : juce::UnitTest
{
    WorkerTests() : UnitTest ("Worker") {}

    struct SlowTracker final : Tracker
    {
        void process (const Frame&, TrackingResult&) override { std::this_thread::sleep_for (std::chrono::milliseconds (50)); }
        void reset() override {}
    };

    void runTest() override
    {
        beginTest ("Skips stale frames and finishes with the newest");
        std::atomic<int> count { 0 };
        std::atomic<double> last { 0.0 };
        TrackingWorker worker (std::make_unique<SlowTracker>(),
                               [&] (const Frame& frame, const TrackingResult&) { ++count; last = frame.timeSeconds; },
                               [] (const std::string&) {});

        for (int i = 1; i <= 50; ++i)
        {
            auto frame = makeBlankFrame();
            frame.timeSeconds = i;
            worker.submit (frame);
            std::this_thread::sleep_for (std::chrono::milliseconds (2));
        }

        for (int i = 0; i < 100 && last < 50.0; ++i)
            std::this_thread::sleep_for (std::chrono::milliseconds (20));

        expectEquals (last.load(), 50.0);
        expect (count < 25);
    }
};

struct HandTrackerTests final : juce::UnitTest
{
    HandTrackerTests() : UnitTest ("Hand tracker") {}

    void runTest() override
    {
        beginTest ("The models load, and find nothing in a blank image");
        TrackingResult result;
        makeHandTracker()->process (makeBlankFrame(), result);
        expect (result.hands.empty());
    }
};

OscTests oscTests;
SmootherTests smootherTests;
WorkerTests workerTests;
HandTrackerTests handTrackerTests;

bool trackImage (const juce::File& file)
{
    const auto image = juce::ImageFileFormat::loadFrom (file);

    if (! image.isValid())
    {
        std::cerr << "Cannot read " << file.getFullPathName() << "\n";
        return false;
    }

    const auto frame = CameraInput::makeFrame (juce::SoftwareImageType().convert (image).convertedToFormat (juce::Image::ARGB));
    const auto tracker = makeHandTracker();

    // The first frame needs the detector; later ones follow the hands.
    constexpr int repeats = 100;
    double firstMs = 0.0, laterMs = 0.0;
    TrackingResult result, firstResult;

    for (int i = 0; i <= repeats; ++i)
    {
        result = {};
        const auto start = std::chrono::steady_clock::now();
        tracker->process (frame, result);
        const auto ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - start).count();

        if (i == 0)
        {
            firstMs = ms;
            firstResult = result;
        }
        else
        {
            laterMs += ms / repeats;
        }
    }

    std::cout << file.getFileName() << ": first frame " << firstMs << " ms, then " << laterMs << " ms, "
              << firstResult.hands.size() << " hand(s), then " << result.hands.size() << "\n";

    for (const auto& hand : result.hands)
    {
        std::cout << "  " << (hand.isRight ? "right" : "left") << " " << hand.confidence << " "
                  << (hand.gesture.empty() ? "None" : hand.gesture) << " " << hand.gestureScore << "\n   ";

        for (const auto& landmark : hand.landmarks)
            std::cout << " " << landmark.x << "," << landmark.y << "," << landmark.z;

        std::cout << "\n";
    }

    return true;
}
}  // namespace

int main (int argc, char* argv[])
{
    if (argc > 1)
    {
        bool ok = true;

        for (int i = 1; i < argc; ++i)
            ok = trackImage (juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (argv[i]))) && ok;

        return ok ? 0 : 1;
    }

    juce::UnitTestRunner runner;
    runner.setAssertOnFailure (false);
    runner.runAllTests();

    int failures = 0;

    for (int i = 0; i < runner.getNumResults(); ++i)
        failures += runner.getResult (i)->failures;

    return failures == 0 ? 0 : 1;
}
