#include <iostream>
#include <mutex>
#include <thread>
#include <chrono>
#include <string>
#include <condition_variable>
#include <sstream>

using namespace std::chrono_literals;

struct Channel1
{
private:
    std::mutex mutex_;
    std::condition_variable condVar;
    std::string sharedData;  

public:
    void getData()
    {
        auto tid = std::this_thread::get_id();
        std::unique_lock<std::mutex> lck(mutex_);
        std::cout << "接收方[" << tid << "]等待数据；" << std::endl;
        condVar.wait(lck, [this] { return !sharedData.empty(); });
        std::cout << "接收方[" << tid << "]得到数据:" << sharedData << std::endl;
        sharedData.clear();
    }

    void setData()
    {
        static int id = 1;
        std::stringstream ss;
        ss << "Hello #" << id;
        {
            std::unique_lock<std::mutex> lck(mutex_);
            sharedData = ss.str();
            std::cout << "\n发送方:第" << id << "条数据写入完毕;" << std::endl;
            id++;
        }
        condVar.notify_one();  
        std::this_thread::sleep_for(1ms);
    }
};

int main()
{
    Channel1 channel;
    
    std::thread write_th(&Channel1::setData, &channel);
    std::thread read_th(&Channel1::getData, &channel);

    read_th.join();
    write_th.join();
    
    return 0;
}