#pragma once
#include <future>
#include <functional>


namespace pez
{

struct AsyncTask2
{

    AsyncTask2() = default;

    explicit
    AsyncTask2(std::function<void()> task)
        : m_task{std::move(task)}
    {}

    AsyncTask2(AsyncTask2&&) = default;
    AsyncTask2& operator=(AsyncTask2&&) = default;

    ~AsyncTask2()
    {
        if (isRunning()) {
            wait();
        }
    }

    bool run()
    {
        if (isRunning()) {
            return false;
        }
        m_future = std::async(std::launch::async, m_task);
        return true;
    }

    void wait()
    {
        if (m_future.valid()) {
            m_future.wait();
        }
    }

    void get()
    {
        m_future.get();
    }
    
    [[nodiscard]]
    bool isRunning() const
    {
        return m_future.valid() && m_future.wait_for(std::chrono::seconds(0)) != std::future_status::ready;
    }

    [[nodiscard]]
    bool isDone() const
    {
        return m_future.valid() && m_future.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
    }

private:
    std::future<void>     m_future;
    std::function<void()> m_task;
};

}
