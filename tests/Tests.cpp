// Run without arguments for the unit tests, or with image files to print what
// is tracked in each of them:  wpo_tests photo.jpg ...
#include "camera/CameraInput.h"
#include "osc/OscOutput.h"
#include "models/BundledTrackers.h"
#include "tracking/TrackingWorker.h"

#include <chrono>
#include <iostream>

using namespace wpo;

namespace
{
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

        beginTest ("Body");
        {
            TrackingResult body;
            body.kind = TrackingKind::body;
            auto messages = OscOutput::makeMessages (body, OscOutput::Format::standard, true);
            expectEquals ((int) messages.size(), 1);
            expect (messages[0].getAddressPattern().toString() == "/body/present");
            expectEquals (messages[0][0].getInt32(), 0);

            body.body.emplace();
            body.body->landmarks.fill ({ 0.25f, 0.5f, -0.1f });
            body.body->visibility.fill (0.7f);
            messages = OscOutput::makeMessages (body, OscOutput::Format::mediapipe2osc, true);
            expectEquals ((int) messages.size(), 3);
            expectEquals (messages[0][0].getInt32(), 1);
            expect (messages[1].getAddressPattern().toString() == "/body/landmarks");
            expectEquals (messages[1].size(), 33 * 3);
            expectEquals (messages[1][0].getFloat32(), 0.75f);
            expect (messages[2].getAddressPattern().toString() == "/body/visibility");
            expectEquals (messages[2].size(), 33);
        }

        TrackingResult face;
        face.kind = TrackingKind::face;
        face.face.emplace();
        face.face->landmarks.fill ({ 0.25f, 0.5f, -0.1f });
        face.face->expressions.fill (0.7f);

        beginTest ("Face");
        {
            const auto messages = OscOutput::makeMessages (face, OscOutput::Format::standard, true);
            expectEquals ((int) messages.size(), 3);
            expect (messages[0].getAddressPattern().toString() == "/face/present");
            expect (messages[1].getAddressPattern().toString() == "/face/landmarks");
            expectEquals (messages[1].size(), 478 * 3);
            expect (messages[2].getAddressPattern().toString() == "/face/expressions");
            expectEquals (messages[2].size(), 52);
        }

        beginTest ("Only what is chosen is sent, and single values match the long lists");
        {
            for (int i = 0; i < numFaceLandmarks; ++i)
                face.face->landmarks[(size_t) i].x = (float) i;

            for (int i = 0; i < numExpressions; ++i)
                face.face->expressions[(size_t) i] = (float) i;

            for (int i = 0; i < numHandLandmarks; ++i)
                result.hands[0].landmarks[(size_t) i].x = (float) i;

            auto messages = OscOutput::makeMessages (face, OscOutput::Format::standard, false,
                                                     OscSelection::fromString ("/face/expression/mouthSmileLeft /face/chin /no/such/thing"));
            expectEquals ((int) messages.size(), 2);
            expect (messages[0].getAddressPattern().toString() == "/face/chin");
            expectEquals (messages[0].size(), 3);
            expectEquals (messages[0][0].getFloat32(), 152.0f);
            expect (messages[1].getAddressPattern().toString() == "/face/expression/mouthSmileLeft");
            expectEquals (messages[1].size(), 1);
            expectEquals (messages[1][0].getFloat32(), 44.0f);

            const auto tips = OscSelection::fromString ("/hand/left/index/tip /hand/right/index/tip /hand/right/pinky/tip");
            messages = OscOutput::makeMessages (result, OscOutput::Format::standard, true, tips);
            expectEquals ((int) messages.size(), 2);
            expect (messages[0].getAddressPattern().toString() == "/hand/right/index/tip");
            expectEquals (messages[0][0].getFloat32(), 1.0f - 8.0f);
            expectEquals (messages[1][0].getFloat32(), 1.0f - 20.0f);

            messages = OscOutput::makeMessages (result, OscOutput::Format::mediapipe2osc, true, tips);
            expectEquals ((int) messages.size(), 1);
            expectEquals (messages[0].size(), 63);
            expect (OscOutput::makeMessages (face, OscOutput::Format::standard, true, OscSelection::fromString ({})).empty());
        }

        beginTest ("Every address is valid and unique, and choices survive being saved");
        {
            juce::StringArray addresses;
            OscSelection all;

            for (size_t i = 0; i < getOscItems().size(); ++i)
            {
                juce::OSCAddress { getOscItems()[i].address };  // throws if not valid
                addresses.addIfNotAlreadyThere (getOscItems()[i].address);
                all.set (i, true);
            }

            expectEquals (addresses.size(), (int) getOscItems().size());
            expect (all.toString() == addresses.joinIntoString (" "));
            expect (OscSelection::fromString (all.toString()).toString() == all.toString());
            expect (OscSelection().toString() == "/hand/left/present /hand/left/landmarks /hand/left/gesture "
                                                 "/hand/right/present /hand/right/landmarks /hand/right/gesture "
                                                 "/body/present /body/landmarks /body/visibility "
                                                 "/face/present /face/landmarks /face/expressions");
        }

        beginTest ("Even the largest message arrives over UDP");
        {
            juce::DatagramSocket socket;
            expect (socket.bindToPort (0, "127.0.0.1"));
            OscOutput output;
            expect (output.connect ("127.0.0.1", socket.getBoundPort()));
            expect (output.send (face));
            char buffer[16384];
            expectEquals (socket.waitUntilReady (true, 2000), 1);
            socket.read (buffer, sizeof (buffer), false);  // present
            expectEquals (socket.waitUntilReady (true, 2000), 1);
            // address padded to 16, type tags to 1436, 1434 floats
            expectEquals (socket.read (buffer, sizeof (buffer), false), 16 + 1436 + 1434 * 4);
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
        TrackingKind getKind() const override { return TrackingKind::hands; }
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

struct TrackerTests final : juce::UnitTest
{
    TrackerTests() : UnitTest ("Trackers") {}

    void runTest() override
    {
        beginTest ("The models load, and find nothing in a blank image");
        TrackingResult result;
        makeHandTracker()->process (makeBlankFrame(), result);
        makeBodyTracker()->process (makeBlankFrame(), result);
        makeFaceTracker()->process (makeBlankFrame(), result);
        expect (result.hands.empty() && ! result.body && ! result.face);
    }
};

OscTests oscTests;
SmootherTests smootherTests;
WorkerTests workerTests;
TrackerTests trackerTests;

void print (std::span<const Landmark> landmarks)
{
    std::cout << "   ";

    for (const auto& landmark : landmarks)
        std::cout << " " << landmark.x << "," << landmark.y << "," << landmark.z;

    std::cout << "\n";
}

bool trackImage (const juce::File& file)
{
    const auto image = juce::ImageFileFormat::loadFrom (file);

    if (! image.isValid())
    {
        std::cerr << "Cannot read " << file.getFullPathName() << "\n";
        return false;
    }

    const auto frame = CameraInput::makeFrame (juce::SoftwareImageType().convert (image).convertedToFormat (juce::Image::ARGB));
    std::cout << file.getFileName() << "\n";

    for (const auto& tracker : { std::unique_ptr<Tracker> (makeHandTracker()), std::unique_ptr<Tracker> (makeBodyTracker()), std::unique_ptr<Tracker> (makeFaceTracker()) })
    {
        // The first frame needs the detector; later ones follow what it found.
        constexpr int repeats = 50;
        double firstMs = 0.0, laterMs = 0.0;
        TrackingResult result;

        for (int i = 0; i <= repeats; ++i)
        {
            result = {};
            const auto start = std::chrono::steady_clock::now();
            tracker->process (frame, result);
            const auto ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - start).count();
            (i == 0 ? firstMs : laterMs) += i == 0 ? ms : ms / repeats;
        }

        const char* const names[] { "hands", "body", "face" };
        std::cout << " " << names[(int) tracker->getKind()] << ": first frame " << firstMs << " ms, then " << laterMs << " ms\n";

        for (const auto& hand : result.hands)
        {
            std::cout << "  " << (hand.isRight ? "right" : "left") << " " << hand.confidence << " "
                      << (hand.gesture.empty() ? "None" : hand.gesture) << " " << hand.gestureScore << "\n";
            print (hand.landmarks);
        }

        if (result.body)
        {
            std::cout << "  body " << result.body->confidence << "\n";
            print (result.body->landmarks);
        }

        if (result.face)
        {
            std::cout << "  face " << result.face->confidence;

            for (size_t i = 0; i < expressionNames.size(); ++i)
                if (result.face->expressions[i] > 0.3f)
                    std::cout << " " << expressionNames[i] << "=" << result.face->expressions[i];

            std::cout << "\n";
            print (result.face->landmarks);
        }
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
