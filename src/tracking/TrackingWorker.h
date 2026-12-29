#pragma once

#include "LandmarkSmoother.h"
#include "Tracker.h"

#include <condition_variable>
#include <functional>
#include <mutex>
#include <string>
#include <thread>

namespace wpo
{

/** Runs a tracker on its own thread. Only the newest frame is kept while the
    tracker is busy, so a slow tracker skips frames instead of falling behind. */
class TrackingWorker
{
public:
    /** Both are called on the tracking thread. */
    using ResultCallback = std::function<void (const Frame&, const TrackingResult&)>;
    using ErrorCallback = std::function<void (const std::string&)>;

    TrackingWorker (std::unique_ptr<Tracker> tracker, ResultCallback onResult, ErrorCallback onError);

    /** Waits for the frame being tracked; no callback runs afterwards. */
    ~TrackingWorker();

    TrackingWorker (const TrackingWorker&) = delete;
    TrackingWorker& operator= (const TrackingWorker&) = delete;

    /** Hands over a frame without waiting for it to be tracked. */
    void submit (Frame frame);

    LandmarkSmoother& getSmoother() { return smoother; }

private:
    void run();

    std::unique_ptr<Tracker> tracker;
    ResultCallback onResult;
    ErrorCallback onError;
    LandmarkSmoother smoother;

    std::mutex mutex;
    std::condition_variable wake;
    Frame pending;
    bool stopping = false;

    std::thread thread;  // last, so that everything it uses exists first
};

}  // namespace wpo
