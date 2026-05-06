#include <mutex>
#include <iostream>
#include <thread>

class Counter{
private:
    std::mutex counter_mutex;
    int m_count=0;

public:
    void inc(){
        std::lock_guard lock(counter_mutex);
        m_count++;
    }
    int get(){
        std::lock_guard lock(counter_mutex);
        return m_count;}
};