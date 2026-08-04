#pragma once
#include <functional>
#include <queue>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>


namespace pez
{

struct TaskQueue
{
    std::queue<std::function<void()>> m_tasks;
    std::mutex                        m_mutex;
    std::atomic<uint32_t>             m_remaining_tasks = 0;

    bool                    m_sleep = false;
    std::mutex              m_sleep_mutex;
    std::condition_variable m_sleep_condition;

    template<typename TCallback>
    void addTask(TCallback&& callback)
    {
        std::lock_guard<std::mutex> lock_guard{m_mutex};
        m_tasks.push(std::forward<TCallback>(callback));
        ++m_remaining_tasks;
    }

    void getTask(std::function<void()>& target_callback)
    {
        {
            std::lock_guard<std::mutex> lock_guard{m_mutex};
            if (m_tasks.empty()) {
                return;
            }
            target_callback = std::move(m_tasks.front());
            m_tasks.pop();
        }
    }

    void wait()
    {
        std::unique_lock lock(m_sleep_mutex);
        if (m_sleep) {
            m_sleep_condition.wait(lock, [this] { return !m_sleep; });
        } else {
            std::this_thread::yield();
        }
    }

    void waitForCompletion() const
    {
        while (m_remaining_tasks > 0) {
            std::this_thread::yield();
        }
    }

    void workDone()
    {
        --m_remaining_tasks;
    }

    void sleep()
    {
        m_sleep = true;
    }

    void wakeup()
    {
        m_sleep = false;
        m_sleep_condition.notify_all();
    }
};

struct Worker
{
    uint64_t              m_id      = 0;
    std::thread           m_thread;
    std::function<void()> m_task    = nullptr;
    bool                  m_running = true;
    TaskQueue*            m_queue   = nullptr;

    Worker() = default;

    Worker(TaskQueue& queue, uint64_t const id)
        : m_id{id}
        , m_queue{&queue}
    {
        m_thread = std::thread([this](){
            run();
        });
    }

    void run()
    {
        while (m_running) {
            m_queue->getTask(m_task);
            if (m_task == nullptr) {
                m_queue->wait();
            } else {
                m_task();
                m_queue->workDone();
                m_task = nullptr;
            }
        }
    }

    void stop()
    {
        m_running = false;
        m_thread.join();
    }
};

struct ThreadPool final
{
    size_t              m_thread_count = 0;
    TaskQueue           m_queue;
    std::vector<Worker> m_workers;

    explicit
    ThreadPool(size_t const thread_count)
        : m_thread_count{thread_count}
    {
        m_workers.reserve(thread_count);
        for (size_t i{thread_count}; i--;) {
            m_workers.emplace_back(m_queue, m_workers.size());
        }
    }

    ~ThreadPool()
    {
        m_queue.wakeup();
        for (Worker& worker : m_workers) {
            worker.stop();
        }
    }

    template<typename TCallback>
    void addTask(TCallback&& callback)
    {
        m_queue.addTask(std::forward<TCallback>(callback));
    }

    void waitForCompletion()
    {
        m_queue.waitForCompletion();
    }

    template<typename TCallback>
    void dispatch(size_t element_count, TCallback&& callback)
    {
        const size_t batch_size = element_count / m_thread_count;
        for (size_t i{0}; i < m_thread_count; ++i) {
            const size_t start = batch_size * i;
            const size_t end   = start + batch_size;
            addTask([start, end, &callback]{ callback(start, end); });
        }

        if (batch_size * m_thread_count < element_count) {
            const uint32_t start = batch_size * m_thread_count;
            callback(start, element_count);
        }

        waitForCompletion();
    }

    template<typename TContainer, typename TCallback>
    void map(TContainer& container, TCallback&& callback)
    {
        dispatch(container.size(),[&callback](size_t const start, size_t const end) {
            for (size_t i{start}; i < end; ++i) {
                callback(i);
            }
        });
    }

    void sleep()
    {
        waitForCompletion();
        m_queue.sleep();
    }

    void wakeup()
    {
        m_queue.wakeup();
    }
};

}
