#include "LandmarkSmoother.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace wpo
{

namespace
{
constexpr float lightestCutoffHz = 10.0f, strongestCutoffHz = 0.5f;
constexpr float speedCutoffHz = 1.0f;
constexpr float cutoffPerSpeed = 10.0f;  // Hz per image width per second

float smoothingFactor (float cutoffHz, float seconds)
{
    const float r = 2.0f * std::numbers::pi_v<float> * cutoffHz * seconds;
    return r / (r + 1.0f);
}
}  // namespace

void LandmarkSmoother::process (TrackingResult& result, double timeSeconds)
{
    const float strength = std::clamp (amount.load(), 0.0f, 1.0f);

    if (strength <= 0.0f)
    {
        hands.clear();
        return;
    }

    std::erase_if (hands, [&result] (const auto& entry)
    {
        return std::none_of (result.hands.begin(), result.hands.end(), [&entry] (auto& hand)
        {
            return hand.id == entry.first && hand.isRight == entry.second.isRight;
        });
    });

    const float minCutoff = lightestCutoffHz * std::pow (strongestCutoffHz / lightestCutoffHz, strength);

    for (auto& hand : result.hands)
    {
        const auto [entry, isNew] = hands.try_emplace (hand.id);
        auto& state = entry->second;
        const auto seconds = static_cast<float> (timeSeconds - state.timeSeconds);
        state.isRight = hand.isRight;
        state.timeSeconds = timeSeconds;

        for (std::size_t i = 0; i < hand.landmarks.size(); ++i)
        {
            auto& landmark = hand.landmarks[i];
            std::size_t index = i * 3;

            for (float* value : { &landmark.x, &landmark.y, &landmark.z })
            {
                auto& channel = state.channels[index++];

                if (isNew)
                {
                    channel = { *value, 0.0f };
                }
                else if (seconds > 0.0f)
                {
                    const float speed = (*value - channel.value) / seconds;
                    channel.speed += smoothingFactor (speedCutoffHz, seconds) * (speed - channel.speed);
                    const float cutoff = minCutoff + cutoffPerSpeed * std::abs (channel.speed);
                    channel.value += smoothingFactor (cutoff, seconds) * (*value - channel.value);
                }

                *value = channel.value;
            }
        }
    }
}

}  // namespace wpo
