#include "TrackingWorker.h"

#include <chrono>
#include <exception>

namespace wpo
{

TrackingWorker::TrackingWorker (std::unique_ptr<Tracker> trackerToUse, ResultCallback resultCallback, ErrorCallback errorCallback)
    : tracker (std::move (trackerToUse)),
      onResult (std::move (resultCallback)),
      onError (std::move (errorCallback)),
      thread ([this] { run(); })
{
}

TrackingWorker::~TrackingWorker()
{
    {
        const std::lock_guard lock (mutex);
        stopping = true;
    }
    wake.notify_one();
    thread.join();
}

void TrackingWorker::submit (Frame frame)
{
    {
        const std::lock_guard lock (mutex);
        std::swap (pending, frame);
    }
    wake.notify_one();
    // Any skipped frame is released here, outside the lock.
}

void TrackingWorker::run()
{
    for (;;)
    {
        Frame frame;
        {
            std::unique_lock lock (mutex);
            wake.wait (lock, [this] { return stopping || pending.isValid(); });

            if (stopping)
                return;

            std::swap (frame, pending);
        }

        try
        {
            const auto start = std::chrono::steady_clock::now();
            TrackingResult result;
            result.kind = tracker->getKind();
            tracker->process (frame, result);
            smoother.process (result, frame.timeSeconds);
            result.processingMs = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - start).count();
            onResult (frame, result);
        }
        catch (const std::exception& e)
        {
            onError (e.what());
            return;
        }
    }
}

}  // namespace wpo
