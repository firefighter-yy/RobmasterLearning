#include <mutex>
#include <iostream>
#include <thread>

class Counter{
private:
    std::mutex counter_mutex;
    int m_count=0;

public:
    void increase(int n)
    {
        std::unique_lock lock(counter_mutex, std::defer_lock);
        while (n--){
            lock.lock();
            m_count++;
            lock.unlock();
        }
    }
    int get(){
        std::unique_lock lock(counter_mutex);
        return m_count;}
};

int main(void)
{
    Counter counter;
    auto increase = [](Counter& counter){counter.increase(10000);};
    std::thread th1(increase, std::ref(counter));
    std::thread th2(increase, std::ref(counter));

    th1.join();
    th2.join();

    std::cout<<"counter="<<counter.get()<<"\n";
}