// Adapted from the anira project's Real-Time Neural Inference Workshop
// (https://github.com/anira-project/realtime-inference-workshop), Apache 2.0.
// Changed for WebcamPoseToOsc: restyled, merged into one file, BGRA input only.
#pragma once

#include "Types.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace wpo
{

struct Rect
{
    float x = 0.0f, y = 0.0f, width = 0.0f, height = 0.0f;

    float right() const { return x + width; }
    float bottom() const { return y + height; }

    bool contains (Vec2 p) const { return p.x >= x && p.x < right() && p.y >= y && p.y < bottom(); }
};

inline float intersectionOverUnion (const Rect& a, const Rect& b)
{
    const float w = std::max (0.0f, std::min (a.right(), b.right()) - std::max (a.x, b.x));
    const float h = std::max (0.0f, std::min (a.bottom(), b.bottom()) - std::max (a.y, b.y));
    const float overlap = w * h;
    const float total = a.width * a.height + b.width * b.height - overlap;
    return total > 0.0f ? overlap / total : 0.0f;
}

/** Transforms compose left to right. y points down, so positive rotation is clockwise. */
struct Affine2D
{
    float m00 = 1.0f, m01 = 0.0f, m02 = 0.0f;
    float m10 = 0.0f, m11 = 1.0f, m12 = 0.0f;

    Affine2D followedBy (const Affine2D& n) const
    {
        return { n.m00 * m00 + n.m01 * m10, n.m00 * m01 + n.m01 * m11, n.m00 * m02 + n.m01 * m12 + n.m02,
                 n.m10 * m00 + n.m11 * m10, n.m10 * m01 + n.m11 * m11, n.m10 * m02 + n.m11 * m12 + n.m12 };
    }

    Affine2D translated (float dx, float dy) const { return followedBy ({ 1.0f, 0.0f, dx, 0.0f, 1.0f, dy }); }
    Affine2D scaled (float factor) const { return followedBy ({ factor, 0.0f, 0.0f, 0.0f, factor, 0.0f }); }

    Affine2D rotated (float radians) const
    {
        const float c = std::cos (radians), s = std::sin (radians);
        return followedBy ({ c, -s, 0.0f, s, c, 0.0f });
    }

    Affine2D inverted() const
    {
        const float det = m00 * m11 - m01 * m10;
        const float inv = det != 0.0f ? 1.0f / det : 0.0f;
        const float i00 = m11 * inv, i01 = -m01 * inv, i10 = -m10 * inv, i11 = m00 * inv;
        return { i00, i01, -(i00 * m02 + i01 * m12), i10, i11, -(i10 * m02 + i11 * m12) };
    }

    Vec2 transform (Vec2 p) const { return { m00 * p.x + m01 * p.y + m02, m10 * p.x + m11 * p.y + m12 }; }
};

/** A rotated square in frame pixels, turned so that what is tracked is upright inside it. */
struct Region
{
    Vec2 centre;
    float size = 0.0f;
    float rotation = 0.0f;

    Rect bounds() const { return { centre.x - size * 0.5f, centre.y - size * 0.5f, size, size }; }

    /** From pixels of a square crop of this region to frame pixels. */
    Affine2D cropToFrame (int cropSize) const
    {
        const auto side = static_cast<float> (cropSize);
        return Affine2D().translated (-centre.x, -centre.y)
                         .rotated (-rotation)
                         .scaled (side / size)
                         .translated (side * 0.5f, side * 0.5f)
                         .inverted();
    }
};

/** The rotation of something whose upright direction is from -> to. */
inline float rotationFromUpright (Vec2 from, Vec2 to)
{
    return std::numbers::pi_v<float> * 0.5f - std::atan2 (-(to.y - from.y), to.x - from.x);
}

inline float sigmoid (float value)
{
    return 1.0f / (1.0f + std::exp (-value));
}

/** Samples a transformed square of the frame into an interleaved RGB tensor, with
    bilinear filtering, or by averaging when it shrinks. Averaging keeps the camera's noise
    from making the landmarks jump. White is 1 and black is `low`, as is anything outside the frame. */
inline void sampleToTensor (const Frame& frame, const Affine2D& destToSource, int destSize, float* dest, float low = 0.0f)
{
    const auto channel = [&frame] (int x, int y, int offset) -> float
    {
        if (x < 0 || y < 0 || x >= frame.width || y >= frame.height)
            return 0.0f;

        return static_cast<float> (frame.pixels[static_cast<std::ptrdiff_t> (y) * frame.stride + x * 4 + offset]);
    };

    const float scale = (1.0f - low) / 255.0f;

    // Frame pixels per tensor pixel, along one side.
    const float shrink = std::sqrt (std::abs (destToSource.m00 * destToSource.m11 - destToSource.m01 * destToSource.m10));

    if (const int samples = std::clamp (static_cast<int> (std::lround (shrink)), 1, 4); samples > 1)
    {
        const float step = 1.0f / static_cast<float> (samples);
        const float averageScale = scale * step * step;

        for (int y = 0; y < destSize; ++y)
        {
            for (int x = 0; x < destSize; ++x)
            {
                int sum[3] {};

                for (int i = 0; i < samples * samples; ++i)
                {
                    const auto p = destToSource.transform ({ static_cast<float> (x) + (static_cast<float> (i % samples) + 0.5f) * step,
                                                             static_cast<float> (y) + (static_cast<float> (i / samples) + 0.5f) * step });

                    if (p.x < 0.0f || p.y < 0.0f || p.x >= static_cast<float> (frame.width) || p.y >= static_cast<float> (frame.height))
                        continue;

                    const auto* pixel = frame.pixels + static_cast<std::ptrdiff_t> (p.y) * frame.stride + static_cast<std::ptrdiff_t> (p.x) * 4;

                    for (int c = 0; c < 3; ++c)
                        sum[c] += pixel[2 - c];  // BGRA -> RGB
                }

                for (const int total : sum)
                    *dest++ = low + static_cast<float> (total) * averageScale;
            }
        }

        return;
    }

    for (int y = 0; y < destSize; ++y)
    {
        for (int x = 0; x < destSize; ++x)
        {
            const auto p = destToSource.transform ({ static_cast<float> (x) + 0.5f, static_cast<float> (y) + 0.5f });
            const float fx = std::floor (p.x - 0.5f), fy = std::floor (p.y - 0.5f);
            const int x0 = static_cast<int> (fx), y0 = static_cast<int> (fy);
            const float tx = p.x - 0.5f - fx, ty = p.y - 0.5f - fy;

            for (const int offset : { 2, 1, 0 })  // BGRA -> RGB
            {
                const float top = std::lerp (channel (x0, y0, offset), channel (x0 + 1, y0, offset), tx);
                const float bottom = std::lerp (channel (x0, y0 + 1, offset), channel (x0 + 1, y0 + 1, offset), tx);
                *dest++ = low + std::lerp (top, bottom, ty) * scale;
            }
        }
    }
}

}  // namespace wpo
