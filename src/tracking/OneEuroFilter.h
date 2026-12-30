#pragma once

#include <cmath>
#include <numbers>

namespace wpo
{

/** Steadies one value: strong smoothing when still, where jitter shows, and little when
    moving fast, where lag shows. See Casiez et al., "1 Euro Filter", CHI 2012. */
class OneEuroFilter
{
public:
    struct Settings
    {
        float minCutoffHz = 1.0f;     // when still
        float cutoffPerSpeed = 0.0f;  // Hz added for each unit per second
    };

    void reset (float newValue) { *this = {}; value = newValue; }

    float process (float input, float seconds, Settings settings)
    {
        if (seconds > 0.0f)
        {
            constexpr float speedCutoffHz = 1.0f;
            speed += smoothingFactor (speedCutoffHz, seconds) * ((input - value) / seconds - speed);
            value += smoothingFactor (settings.minCutoffHz + settings.cutoffPerSpeed * std::abs (speed), seconds) * (input - value);
        }

        return value;
    }

private:
    static float smoothingFactor (float cutoffHz, float seconds)
    {
        const float r = 2.0f * std::numbers::pi_v<float> * cutoffHz * seconds;
        return r / (r + 1.0f);
    }

    float value = 0.0f, speed = 0.0f;
};

}  // namespace wpo
