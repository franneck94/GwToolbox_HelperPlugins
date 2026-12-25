#pragma once

#include <functional>

// Wrapper around GW::GameThread::Enqueue that keeps track of the calls that did not run yet.
// The queue lives in gwca.dll, which outlives this plugin. If the plugin dll is unloaded while one of its calls is
// still queued, the game would jump into freed memory. Never call GW::GameThread::Enqueue directly in this repo.
//
// The call may run after the enqueuing function returned: Capture by value only!
namespace GameThreadQueue
{
void Start();

// Drop all calls from now on, including those that are queued but did not run yet
void Stop();

void Enqueue(std::function<void()> fn);

// Runs even if Stop was called in the meantime, to revert changes (e.g. hero flags) while the plugin gets unloaded.
// Has to be called before Stop
void EnqueueCleanup(std::function<void()> fn);

bool HasPendingCalls();
} // namespace GameThreadQueue
