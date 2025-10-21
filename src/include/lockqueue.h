#pragma once

#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable> // pthread_condition_t

// 异步写日志的队列
template<typename T>
class LockQueue
{
public:
    // 多个 worker 线程都会写日志 queue
    void push(const T &data)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_queue.push(data);
        m_condvariable.notify_one(); // 写日志线程只有一个，所以只需要唤醒一个就行
    }

    // 一个线程读日志，写日志文件
    T pop()
    {
        std::unique_lock<std::mutex> lock(m_mutex);
        while (m_queue.empty())
        {
            // 日志队列为空，线程进入 wait 状态，并释放持有的锁
            m_condvariable.wait(lock);
        }

        T data = m_queue.front();
        m_queue.pop();
        return data;
    }

private:
    std::queue<T> m_queue;
    std::mutex m_mutex;
    std::condition_variable m_condvariable;
};