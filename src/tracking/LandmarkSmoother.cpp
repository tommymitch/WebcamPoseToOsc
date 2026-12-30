#include "LandmarkSmoother.h"

#include <algorithm>
#include <cmath>

namespace wpo
{

namespace
{
constexpr float lightestCutoffHz = 10.0f, strongestCutoffHz = 0.5f;
constexpr float cutoffPerSpeed = 10.0f;  // Hz per image width per second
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
    const bool isNew = state.filters.empty();
    const auto seconds = static_cast<float> (timeSeconds - state.timeSeconds);
    state.timeSeconds = timeSeconds;
    state.filters.resize (landmarks.size() * 3);
    auto filter = state.filters.begin();

    for (auto& landmark : landmarks)
    {
        for (float* value : { &landmark.x, &landmark.y, &landmark.z })
        {
            if (isNew)
                filter->reset (*value);
            else
                *value = filter->process (*value, seconds, { minCutoff, cutoffPerSpeed });

            ++filter;
        }
    }
}

}  // namespace wpo
