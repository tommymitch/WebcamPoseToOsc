#include "CameraView.h"
#include "Skeletons.h"
#include "Style.h"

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

/** Draws a finger as three lines that cross each other and meet at both ends, like the
    ones in the mica lab logo. */
void drawFinger (juce::Graphics& g, const int (&finger)[5], const Points& points)
{
    // A smooth curve through the joints (a Catmull-Rom spline).
    constexpr int stepsPerBone = 10, numSteps = 4 * stepsPerBone;
    std::array<juce::Point<float>, numSteps + 1> curve;
    float length = 0.0f;

    for (int i = 0; i <= numSteps; ++i)
    {
        const int bone = juce::jmin (i / stepsPerBone, 3);
        const float t = (float) (i - bone * stepsPerBone) / (float) stepsPerBone;
        const auto joint = [&] (int n) { return points.positions[(size_t) finger[juce::jlimit (0, 4, n)]]; };
        const auto a = joint (bone - 1), b = joint (bone), c = joint (bone + 1), d = joint (bone + 2);
        curve[(size_t) i] = (b * 2.0f + (c - a) * t + (a * 2.0f - b * 5.0f + c * 4.0f - d) * (t * t)
                             + (b * 3.0f - a - c * 3.0f + d) * (t * t * t)) * 0.5f;

        if (i > 0)
            length += curve[(size_t) i].getDistanceFrom (curve[(size_t) i - 1]);
    }

    // Less spread for a finger that looks short because it points at the camera.
    const float spread = juce::jmin (0.02f * points.size, 0.06f * length);
    const juce::PathStrokeType stroke (juce::jlimit (1.2f, 2.5f, 0.006f * points.size), juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    for (int line = 0; line < 3; ++line)
    {
        juce::Path path;

        for (int i = 0; i <= numSteps; ++i)
        {
            const auto direction = curve[(size_t) juce::jmin (i + 1, numSteps)] - curve[(size_t) juce::jmax (i - 1, 0)];
            const auto sideways = juce::Point<float> (-direction.y, direction.x) / juce::jmax (direction.getDistanceFromOrigin(), 0.001f);
            const float t = (float) i / (float) numSteps;
            const float offset = spread * std::sin (juce::MathConstants<float>::pi * t)
                                 * std::sin (juce::MathConstants<float>::twoPi * (1.1f * t + (float) line / 3.0f));
            const auto point = curve[(size_t) i] + sideways * offset;

            if (i == 0)
                path.startNewSubPath (point);
            else
                path.lineTo (point);
        }

        g.strokePath (path, stroke);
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
    g.fillAll (Style::charcoal);

    juce::Path frame;
    frame.addRoundedRectangle (getLocalBounds().toFloat(), Style::cornerSize);
    g.reduceClipRegion (frame);
    g.fillAll (Style::darkCharcoal);

    const auto& image = contents.image;

    if (! image.isValid())
    {
        g.setColour (Style::paleGrey);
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
    g.setColour (hand.isRight ? Style::rightHand : Style::leftHand);

    for (const auto& finger : fingers)
        drawFinger (g, finger, points);

    drawDots (g, points, 0.02f, 0.05f);

    auto label = juce::String (hand.isRight ? "Right" : "Left");

    if (! hand.gesture.empty())
        label << " - " << juce::String (hand.gesture).replaceCharacter ('_', ' ');

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (17.0f));
    g.drawText (label, juce::Rectangle<float> (200.0f, 20.0f).withCentre (points.positions[0].translated (0.0f, 22.0f)), juce::Justification::centred);
}

void CameraView::drawBody (juce::Graphics& g, const wpo::TrackedBody& body, const juce::AffineTransform& toView) const
{
    auto points = makePoints (body.landmarks, contents.image.getBounds(), toView);

    // Close to the camera, most of the body is outside the picture. The dots should not
    // grow with the part that cannot be seen.
    const float imageHeight = (float) contents.image.getHeight() * std::sqrt (std::abs (toView.getDeterminant()));
    points.size = juce::jmin (points.size, imageHeight);

    auto opacity = body.visibility;

    // Leaves out the few points on the face and hands when those are tracked in detail.
    if (contents.face)
        std::fill_n (opacity.begin(), 11, 0.0f);

    for (const auto& hand : contents.hands)
        for (size_t i = hand.isRight ? 18 : 17; i < 23; i += 2)
            opacity[i] = 0.0f;

    drawLines (g, Style::body, bodyLines, points, 2.5f, opacity);
    drawDots (g, points, 0.008f, 0.018f, opacity);
}

void CameraView::drawFace (juce::Graphics& g, const wpo::TrackedFace& face, const juce::AffineTransform& toView) const
{
    const auto points = makePoints (face.landmarks, contents.image.getBounds(), toView);
    drawLines (g, Style::face, faceLines, points, 1.5f);
}
