#include "CameraView.h"
#include "Skeletons.h"

#include <algorithm>
#include <numeric>
#include <span>

namespace
{
/** Landmarks ready to draw. */
struct Points
{
    std::vector<juce::Point<float>> positions;
    std::vector<float> nearness;  // 0 (far) to 1 (near)
    float size = 0.0f;            // of the whole, on screen
};

/** The nearest landmark gets a nearness of 1 and the farthest 0, with the rest in between
    according to their depth. */
Points makePoints (std::span<const wpo::Landmark> landmarks, juce::Rectangle<int> imageSize,
                   const juce::AffineTransform& toView)
{
    const auto width = (float) imageSize.getWidth(), height = (float) imageSize.getHeight();
    auto low = landmarks[0], high = low;

    for (const auto& p : landmarks)
    {
        low = { juce::jmin (low.x, p.x), juce::jmin (low.y, p.y), juce::jmin (low.z, p.z) };
        high = { juce::jmax (high.x, p.x), juce::jmax (high.y, p.y), juce::jmax (high.z, p.z) };
    }

    // z is on the same scale as x.
    const float size = juce::jmax ((high.x - low.x) * width, (high.y - low.y) * height, (high.z - low.z) * width, 1.0f);

    // Something almost flat, like an open hand facing the camera, uses only part of the
    // range. Otherwise tiny differences in depth would look large.
    const float range = juce::jmax ((high.z - low.z) * width, 0.25f * size);
    const float middle = 0.5f * (low.z + high.z);

    Points points;
    points.size = size * std::sqrt (std::abs (toView.getDeterminant()));

    for (const auto& p : landmarks)
    {
        points.positions.push_back (juce::Point<float> (p.x * width, p.y * height).transformedBy (toView));
        points.nearness.push_back (juce::jlimit (0.0f, 1.0f, 0.5f + (middle - p.z) * width / range));
    }

    return points;
}

template <size_t numLines>
void drawLines (juce::Graphics& g, juce::Colour colour, const int (&lines)[numLines][2], const Points& points, float thickness,
                std::span<const float> opacity = {})
{
    g.setColour (colour);

    for (const auto& line : lines)
    {
        const auto a = (size_t) line[0], b = (size_t) line[1];

        if (! opacity.empty())
            g.setColour (colour.withMultipliedAlpha (juce::jmin (opacity[a], opacity[b])));

        g.drawLine ({ points.positions[a], points.positions[b] }, thickness);
    }
}

/** Nearer landmarks are larger and more solid, and drawn over farther ones. The smallest
    and largest diameters are fractions of the size of the whole on screen, so the dots keep
    their proportions at any distance from the camera. */
void drawDots (juce::Graphics& g, const Points& points, float smallest, float largest, std::span<const float> opacity = {})
{
    std::vector<size_t> order (points.positions.size());
    std::iota (order.begin(), order.end(), (size_t) 0);
    std::sort (order.begin(), order.end(), [&points] (size_t a, size_t b) { return points.nearness[a] < points.nearness[b]; });

    for (const auto i : order)
    {
        const float amount = points.nearness[i];
        const float diameter = juce::jmax (1.0f, points.size * juce::jmap (amount, smallest, largest));
        g.setColour (juce::Colours::white.withAlpha (juce::jmap (amount, 0.35f, 1.0f) * (opacity.empty() ? 1.0f : opacity[i])));
        g.fillEllipse (juce::Rectangle<float> (diameter, diameter).withCentre (points.positions[i]));
    }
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

void CameraView::setImage (const juce::Image& image, double timeSeconds)
{
    // The trackers run at their own speeds, so an older frame can arrive after a newer one.
    if (timeSeconds >= pending.timeSeconds)
    {
        pending.image = image;
        pending.timeSeconds = timeSeconds;
    }
}

void CameraView::show (const juce::Image& image, double timeSeconds, const wpo::TrackingResult& result)
{
    {
        const juce::ScopedLock scopedLock (lock);
        setImage (image, timeSeconds);

        switch (result.kind)
        {
            case wpo::TrackingKind::hands: pending.hands = result.hands; break;
            case wpo::TrackingKind::body:  pending.body = result.body; break;
            case wpo::TrackingKind::face:  pending.face = result.face; break;
        }
    }
    triggerAsyncUpdate();
}

void CameraView::show (const juce::Image& image, double timeSeconds)
{
    {
        const juce::ScopedLock scopedLock (lock);
        setImage (image, timeSeconds);
    }
    triggerAsyncUpdate();
}

void CameraView::clear (wpo::TrackingKind kind)
{
    wpo::TrackingResult nothing;
    nothing.kind = kind;
    show ({}, -1.0, nothing);
}

void CameraView::handleAsyncUpdate()
{
    {
        const juce::ScopedLock scopedLock (lock);
        contents = pending;
    }

    if (contents.image.isValid())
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
    {
        const juce::ScopedLock scopedLock (lock);
        pending = {};
    }
    contents = {};
    message = newMessage;
    repaint();
}

void CameraView::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
    const auto& image = contents.image;

    if (! image.isValid())
    {
        g.setColour (juce::Colours::lightgrey);
        g.setFont (juce::FontOptions (16.0f));
        g.drawFittedText (message, getLocalBounds().reduced (20), juce::Justification::centred, 4);
        return;
    }

    const auto area = juce::RectanglePlacement (juce::RectanglePlacement::centred)
                          .appliedTo (image.getBounds().toFloat(), getLocalBounds().toFloat());
    auto toView = juce::RectanglePlacement (juce::RectanglePlacement::stretchToFit)
                      .getTransformToFit (image.getBounds().toFloat(), area);

    if (mirrored)
        toView = toView.followedBy (juce::AffineTransform::scale (-1.0f, 1.0f, area.getCentreX(), area.getCentreY()));

    g.drawImageTransformed (image, toView);

    if (contents.body)
        drawBody (g, *contents.body, toView);

    if (contents.face)
        drawFace (g, *contents.face, toView);

    for (const auto& hand : contents.hands)
        drawHand (g, hand, toView);
}

void CameraView::drawHand (juce::Graphics& g, const wpo::TrackedHand& hand, const juce::AffineTransform& toView) const
{
    const auto points = makePoints (hand.landmarks, contents.image.getBounds(), toView);
    drawLines (g, hand.isRight ? juce::Colours::orange : juce::Colours::deepskyblue, handLines, points, 3.0f);
    drawDots (g, points, 0.035f, 0.09f);

    auto label = juce::String (hand.isRight ? "Right" : "Left");

    if (! hand.gesture.empty())
        label << " - " << juce::String (hand.gesture).replaceCharacter ('_', ' ');

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText (label, juce::Rectangle<float> (200.0f, 20.0f).withCentre (points.positions[0].translated (0.0f, 22.0f)), juce::Justification::centred);
}

void CameraView::drawBody (juce::Graphics& g, const wpo::TrackedBody& body, const juce::AffineTransform& toView) const
{
    const auto points = makePoints (body.landmarks, contents.image.getBounds(), toView);
    drawLines (g, juce::Colours::limegreen, bodyLines, points, 3.0f, body.visibility);
    drawDots (g, points, 0.006f, 0.014f, body.visibility);
}

void CameraView::drawFace (juce::Graphics& g, const wpo::TrackedFace& face, const juce::AffineTransform& toView) const
{
    const auto points = makePoints (face.landmarks, contents.image.getBounds(), toView);
    drawLines (g, juce::Colours::violet, faceLines, points, 1.5f);
    drawDots (g, points, 0.004f, 0.016f);
}
