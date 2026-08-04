#pragma once
#include <atomic>
#include <functional>
#include <future>


namespace pez
{

struct AsyncTask
{
public:
    AsyncTask() = default;

    virtual ~AsyncTask()
    {
        if (m_running.load()) {
            m_future.wait();
        }
    }

    [[nodiscard]]
    bool isUpdated() const
    {
        return m_future.valid() && m_updated.load() && isDone();
    }

    [[nodiscard]]
    bool isDone() const
    {
        return m_future.valid() && !m_running.load();
    }

    void setConsumed()
    {
        m_updated.store(false);
    }

    /// Blocks until the task is done
    void waitForCompletion() const
    {
        if (m_running.load()) {
            m_future.wait();
        }
    }

protected:
    void runTask()
    {
        // Don't allow multiple concurrent runs
        if (m_running.load()) {
            return;
        }

        m_running.store(true);
        m_future = std::async(std::launch::async, [this]{
            m_updated.store(true);
            task();
            m_running.store(false);
        });
    }

    virtual void task() = 0;

private:
    std::future<void>     m_future;
    std::function<void()> m_task;
    std::atomic<bool>     m_updated{true};
    std::atomic<bool>     m_running{false};
};

}