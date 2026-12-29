#pragma once

#include "Types.h"

namespace wpo
{

/** One tracking model, or chain of models. Implement this to add a new one.
    process() and reset() are only ever called from one thread. */
class Tracker
{
public:
    virtual ~Tracker() = default;

    virtual TrackingKind getKind() const = 0;

    /** Tracks one frame, adding what it finds to the result. May take a while. */
    virtual void process (const Frame& frame, TrackingResult& result) = 0;

    /** Forgets everything carried over from earlier frames. */
    virtual void reset() = 0;
};

}  // namespace wpo
