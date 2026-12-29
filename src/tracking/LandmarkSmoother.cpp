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
        states.clear();
        return;
    }

    const float minCutoff = lightestCutoffHz * std::pow (strongestCutoffHz / lightestCutoffHz, strength);
    std::map<int, State> newStates;  // leaves out anything lost, so that it starts afresh

    const auto process = [&] (int key, std::span<Landmark> landmarks)
    {
        auto& state = newStates[key];

        if (const auto old = states.find (key); old != states.end())
            state = std::move (old->second);

        smooth (landmarks, state, timeSeconds, minCutoff);
    };

    for (auto& hand : result.hands)
        process (hand.id * 2 + (hand.isRight ? 1 : 0), hand.landmarks);

    if (result.body)
        process (-1, result.body->landmarks);

    if (result.face)
        process (-2, result.face->landmarks);

    states = std::move (newStates);
}

void LandmarkSmoother::smooth (std::span<Landmark> landmarks, State& state, double timeSeconds, float minCutoff) const
{
    const bool isNew = state.channels.empty();
    const auto seconds = static_cast<float> (timeSeconds - state.timeSeconds);
    state.timeSeconds = timeSeconds;
    state.channels.resize (landmarks.size() * 3);
    auto channel = state.channels.begin();

    for (auto& landmark : landmarks)
    {
        for (float* value : { &landmark.x, &landmark.y, &landmark.z })
        {
            if (isNew)
            {
                *channel = { *value, 0.0f };
            }
            else if (seconds > 0.0f)
            {
                const float speed = (*value - channel->value) / seconds;
                channel->speed += smoothingFactor (speedCutoffHz, seconds) * (speed - channel->speed);
                const float cutoff = minCutoff + cutoffPerSpeed * std::abs (channel->speed);
                channel->value += smoothingFactor (cutoff, seconds) * (*value - channel->value);
            }

            *value = channel->value;
            ++channel;
        }
    }
}

}  // namespace wpo
