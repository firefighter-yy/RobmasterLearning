#ifndef SIMPLE_THREAD_SAFE_QUEUE_H
#define SIMPLE_THREAD_SAFE_QUEUE_H

#include <queue>
#include <mutex>

template<typename T>
class SimpleThreadSafeQueue {
private:
    std::queue<T> data_queue;  // 底层队列
    std::mutex mutex_;         // 互斥锁
    
public:
    SimpleThreadSafeQueue() {}
    
    // 入队
    void push(T new_value) {
        std::lock_guard<std::mutex> lock(mutex_);  // 自动加锁解锁
        data_queue.push(new_value);
    }
    
    // 尝试出队（非阻塞）
    bool try_pop(T& value) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (data_queue.empty()) {
            return false;  // 队列空，失败
        }
        value = data_queue.front();
        data_queue.pop();
        return true;  // 成功
    }
    
    // 队列是否为空
    bool empty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return data_queue.empty();
    }
    
    // 队列大小
    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return data_queue.size();
    }
};

#endif