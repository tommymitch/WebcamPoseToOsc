#pragma once

#include "OneEuroFilter.h"
#include "Types.h"

#include <atomic>
#include <map>
#include <span>

namespace wpo
{

/** Steadies landmarks, each value with its own One Euro filter. */
class LandmarkSmoother
{
public:
    /** 0 is off, 1 the strongest. Callable from any thread. */
    void setAmount (float newAmount) { amount = newAmount; }

    void process (TrackingResult& result, double timeSeconds);

private:
    struct State
    {
        double timeSeconds = 0.0;
        std::vector<OneEuroFilter> filters;  // three per landmark
    };

    void smooth (std::span<Landmark> landmarks, State& state, double timeSeconds, float minCutoff) const;

    std::atomic<float> amount { 0.0f };
    std::map<int, State> states;  // whatever was tracked in the last frame
};

}  // namespace wpo
