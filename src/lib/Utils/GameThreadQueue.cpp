#include "stl_includes.h"

#include <atomic>

#include <GWCA/Managers/GameThreadMgr.h>

#include "GameThreadQueue.h"

namespace
{
std::atomic<bool> accepts_calls = true;
std::atomic<uint32_t> num_pending_calls = 0U;
} // namespace

namespace GameThreadQueue
{
void Start()
{
    accepts_calls = true;
}

void Stop()
{
    accepts_calls = false;
}

void Enqueue(std::function<void()> fn)
{
    if (!accepts_calls)
        return;

    ++num_pending_calls;
    GW::GameThread::Enqueue([fn = std::move(fn)]() {
        if (accepts_calls)
            fn();
        --num_pending_calls;
    });
}

void EnqueueCleanup(std::function<void()> fn)
{
    if (!accepts_calls)
        return;

    ++num_pending_calls;
    GW::GameThread::Enqueue([fn = std::move(fn)]() {
        fn();
        --num_pending_calls;
    });
}

bool HasPendingCalls()
{
    return num_pending_calls != 0U;
}
} // namespace GameThreadQueue
