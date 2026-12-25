#pragma once

#include "math/Math.hpp"
#include "core/task/Task.hpp"
#include "core/task/WorkQueue.hpp"
#include "core/container/Vector.hpp"
#include "core/service/ServiceProvider.hpp"
#include "core/memory/MemoryUtility.hpp"

namespace slug::core
{
struct TaskHandle
{
    TReferencePtr<Task> p;

    TaskHandle() = default;

    explicit TaskHandle(TReferencePtr<Task> t)
        : p(std::move(t))
    {}

    bool Valid() const noexcept
    {
        return p.get() != nullptr;
    }

    void Wait() const;

    bool Completed() const noexcept
    {
        if (!p.get())
        {
            return true;
        }
        return p->IsFinished();
    }

    bool Canceled() const noexcept
    {
        if (!p.get())
        {
            return false;
        }
        return p->IsCanceled();
    }

    bool Cancel() const
    {
        if (!p.get())
        {
            return false;
        }
        return p->Cancel();
    }
};

struct ParallelForOptions
{
    size_t grain = 0;
    TaskPriority priority = TaskPriority::Normal;

    ParallelForOptions()
    {
    }

    ParallelForOptions(size_t _grain)
        : grain(_grain)
    {
    }
};

class TaskSystem : public core::IService
{
public:
    SLUG_DECLARE_SOBJECT_TYPEINFO(TaskSystem, core::IService)
    SLUG_SERVICE_CUSTOM_REGISTER(slug::core::TaskSystem)

    constexpr static uint32_t GRAIN_BIAS_RATE = 4;
    struct Desc
    {
        uint32_t workerCount = 4;
    };

    explicit TaskSystem(const Desc& desc);
    ~TaskSystem();

    TaskSystem(const TaskSystem&) = delete;
    TaskSystem& operator=(const TaskSystem&) = delete;

    void Initialize();
    void Terminate();
    void Wait(const TaskHandle& task);
    bool Cancel(const TaskHandle& task);
    static TaskSystem* GetCurrentWorkerSystem() noexcept;
    void HelpWhileWaiting(const core::TSharedFuture<void>& future);

    TaskHandle Launch(Task::Func func, std::span<const TaskHandle> prerequisites = {},
        TaskPriority priority = TaskPriority::Normal);
    void Enqueue(const TReferencePtr<Task>& t);
    void OnTaskFinished() noexcept;

    template<typename FuncType>
    core::TSharedFuture<void> ParallelForAsync(size_t begin, size_t end, const ParallelForOptions& options, FuncType body)
    {
        if (begin >= end)
        {
            core::TPromise<void> p;
            core::TSharedFuture<void> f = p.get_future();
            p.set_value();
            return f;
        }

        size_t grain = (options.grain == 0) ? m_desc.workerCount * GRAIN_BIAS_RATE : options.grain;
        const size_t count = end - begin;
        const size_t numChunks = (count + grain - 1) / grain;

        // 実行完了待ちのタスクを生成
        TReferencePtr<Task> joinTask(NewObject<Task>(options.priority));
        joinTask->pending.store(static_cast<int32_t>(numChunks), core::MemoryOrderRelaxed);
        core::TSharedFuture<void> future = joinTask->GetFuture();

        // 実行完了待ちタスクを実行タスクに依存させる。
        // 実行タスクが全て実行されれば、実行完了待ちタスクが実行されWaitが解除される。
        for (size_t c = 0; c < numChunks; ++c)
        {
            const size_t chunkBegin = begin + c * grain;
            const size_t chunkEnd = math::TMin(end, chunkBegin + grain);

            TReferencePtr<Task> t = NewObject<Task>([=](){
                 for (size_t i = chunkBegin; i < chunkEnd; ++i)
                 {
                     body(i);
                 }
            }, options.priority);

            t->TryAddDependent(joinTask);
            t->pending.store(0, core::MemoryOrderRelaxed);
            Enqueue(t);
        }
        return future;
    }

    template<typename FuncType>
    void ParallelFor(size_t begin, size_t end, const ParallelForOptions& options, FuncType body)
    {
        core::TSharedFuture<void> future = ParallelForAsync(begin, end, options, body);
        HelpWhileWaiting(future);
    }

private:
    void WorkerMain();

private:
    Desc m_desc;
    bool m_initialized = false;
    core::TAtomic<bool> m_stopFlag { false };
    core::TAtomic<int32_t> m_inflight { 0 };

    Mutex m_shutdownMutex;
    ConditionVariable m_shutdownCv;

    WorkQueue m_queue;
    core::TVector<core::Thread> m_workers;

    static thread_local TaskSystem* s_workerSystem;
};
using TaskSystemPtr = TReferencePtr<TaskSystem>;

inline void TaskHandle::Wait() const
{
    if (!p.get())
    {
        return;
    }
    TaskSystem* sys = TaskSystem::GetCurrentWorkerSystem();
    if (sys != nullptr)
    {
        sys->HelpWhileWaiting(p->GetFuture());
    }
    else
    {
        p->GetFuture().wait();
    }
}
}
