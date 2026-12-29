#pragma once

#include "Types.h"

#include <atomic>
#include <map>
#include <span>

namespace wpo
{

/** Steadies landmarks with a One Euro filter: strong smoothing when still, where
    jitter shows, and little when moving fast, where lag shows.
    See Casiez et al., "1 Euro Filter", CHI 2012. */
class LandmarkSmoother
{
public:
    /** 0 is off, 1 the strongest. Callable from any thread. */
    void setAmount (float newAmount) { amount = newAmount; }

    void process (TrackingResult& result, double timeSeconds);

private:
    struct Channel
    {
        float value = 0.0f, speed = 0.0f;
    };

    struct State
    {
        double timeSeconds = 0.0;
        std::vector<Channel> channels;  // three per landmark
    };

    void smooth (std::span<Landmark> landmarks, State& state, double timeSeconds, float minCutoff) const;

    std::atomic<float> amount { 0.0f };
    std::map<int, State> states;  // whatever was tracked in the last frame
};

}  // namespace wpo
