#include "CameraView.h"

#include <algorithm>
#include <numeric>

namespace
{
// Pairs of landmarks joined by a bone, from MediaPipe's hand model.
constexpr int bones[][2] { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 4 },
                           { 0, 5 }, { 5, 6 }, { 6, 7 }, { 7, 8 },
                           { 5, 9 }, { 9, 10 }, { 10, 11 }, { 11, 12 },
                           { 9, 13 }, { 13, 14 }, { 14, 15 }, { 15, 16 },
                           { 13, 17 }, { 17, 18 }, { 18, 19 }, { 19, 20 }, { 0, 17 } };
/** How near each landmark is to the camera, from 0 (far) to 1 (near), with the wrist
    at 0.3, as the rest of the hand is usually nearer. Measured against the size of the hand, so that it looks the same at any
    distance from the camera. */
std::array<float, wpo::numHandLandmarks> getNearness (const wpo::TrackedHand& hand, juce::Rectangle<float> imageSize)
{
    auto low = hand.landmarks[0], high = low;

    for (const auto& p : hand.landmarks)
    {
        low = { juce::jmin (low.x, p.x), juce::jmin (low.y, p.y), juce::jmin (low.z, p.z) };
        high = { juce::jmax (high.x, p.x), juce::jmax (high.y, p.y), juce::jmax (high.z, p.z) };
    }

    // z is on the same scale as x.
    const float size = juce::jmax ((high.x - low.x) * imageSize.getWidth(),
                                   (high.y - low.y) * imageSize.getHeight(),
                                   (high.z - low.z) * imageSize.getWidth(),
                                   1.0f);
    std::array<float, wpo::numHandLandmarks> nearness;

    for (size_t i = 0; i < nearness.size(); ++i)
        nearness[i] = juce::jlimit (0.0f, 1.0f, 0.3f - 1.7f * (hand.landmarks[i].z - hand.landmarks[0].z) * imageSize.getWidth() / size);

    return nearness;
}
}  // namespace

CameraView::CameraView()
{
    setOpaque (true);
}

CameraView::~CameraView()
{
    cancelPendingUpdate();
}

void CameraView::show (const juce::Image& newImage, const wpo::TrackingResult& newResult)
{
    {
        const juce::ScopedLock scopedLock (lock);
        pendingImage = newImage;
        pendingResult = newResult;
    }
    triggerAsyncUpdate();
}

void CameraView::handleAsyncUpdate()
{
    {
        const juce::ScopedLock scopedLock (lock);
        image = pendingImage;
        result = pendingResult;
    }
    message.clear();
    repaint();
}

void CameraView::setMirrored (bool shouldBeMirrored)
{
    mirrored = shouldBeMirrored;
    repaint();
}

void CameraView::setMessage (const juce::String& newMessage)
{
    cancelPendingUpdate();
    message = newMessage;
    image = {};
    result = {};
    repaint();
}

void CameraView::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);

    if (! image.isValid())
    {
        g.setColour (juce::Colours::lightgrey);
        g.setFont (juce::FontOptions (16.0f));
        g.drawFittedText (message, getLocalBounds().reduced (20), juce::Justification::centred, 4);
        return;
    }

    const auto area = juce::RectanglePlacement (juce::RectanglePlacement::centred)
                          .appliedTo (image.getBounds().toFloat(), getLocalBounds().toFloat());
    auto transform = juce::RectanglePlacement (juce::RectanglePlacement::stretchToFit)
                         .getTransformToFit (image.getBounds().toFloat(), area);

    if (mirrored)
        transform = transform.followedBy (juce::AffineTransform::scale (-1.0f, 1.0f, area.getCentreX(), area.getCentreY()));

    g.drawImageTransformed (image, transform);

    for (const auto& hand : result.hands)
    {
        const auto position = [&] (int index)
        {
            const auto& landmark = hand.landmarks[static_cast<size_t> (index)];
            return juce::Point<float> (landmark.x * (float) image.getWidth(), landmark.y * (float) image.getHeight()).transformedBy (transform);
        };

        g.setColour (hand.isRight ? juce::Colours::orange : juce::Colours::deepskyblue);

        for (const auto& bone : bones)
            g.drawLine ({ position (bone[0]), position (bone[1]) }, 3.0f);

        // Nearer landmarks are larger and more solid, and drawn over farther ones.
        const auto nearness = getNearness (hand, image.getBounds().toFloat());
        std::array<int, wpo::numHandLandmarks> order;
        std::iota (order.begin(), order.end(), 0);
        std::sort (order.begin(), order.end(), [&] (int a, int b) { return nearness[(size_t) a] < nearness[(size_t) b]; });

        for (const int i : order)
        {
            const float amount = nearness[(size_t) i];
            const float diameter = juce::jmap (amount, 4.0f, 20.0f);
            g.setColour (juce::Colours::white.withAlpha (juce::jmap (amount, 0.2f, 1.0f)));
            g.fillEllipse (juce::Rectangle<float> (diameter, diameter).withCentre (position (i)));
        }

        g.setColour (juce::Colours::white);

        auto label = juce::String (hand.isRight ? "Right" : "Left");

        if (! hand.gesture.empty())
            label << " - " << juce::String (hand.gesture).replaceCharacter ('_', ' ');

        g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
        g.drawText (label, juce::Rectangle<float> (200.0f, 20.0f).withCentre (position (0).translated (0.0f, 22.0f)), juce::Justification::centred);
    }
}
