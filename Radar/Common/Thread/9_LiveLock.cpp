#include <iostream>
#include <thread>
#include <mutex>
#include <chrono>

using namespace std::chrono_literals;

class DemoClass
{
private:
    std::timed_mutex mtx1;
    std::timed_mutex cout_mtx;
    int count=0;

public:
    void func1(){
        while(true){
            std::unique_lock lock1(mtx1,std::defer_lock);
            std::unique_lock lock2(cout_mtx,std::defer_lock);
            if (!lock1.try_lock_for(100ms))
                continue;
            if (!lock2.try_lock_for(100ms))
                continue;
            count++;
            std::cout<<"[func1]Count="<<count<<"\n";
        }
        std::this_thread::sleep_for(1ms);
    }
    void func2(){
        while(true){
            std::unique_lock lock1(mtx1,std::defer_lock);
            std::unique_lock lock2(cout_mtx,std::defer_lock);
            if (!lock1.try_lock_for(100ms))
                continue;
            if (!lock2.try_lock_for(100ms))
                continue;
            count++;
            std::cout<<"[func2]Count="<<count<<"\n";
        }
        std::this_thread::sleep_for(1ms);
    }
    void calc(int n){
        for(int i=0;i<n;i++){
            if(n%2)
                func2();
            else
                func1();
        }
    }
};

int main(void)
{
    DemoClass demo;
    const int N1=10000;
    const int N2=10001;
    std::thread th1(DemoClass::calc,&demo,N1);
    std::thread th2(DemoClass::calc,&demo,N2);

    th1.join();
    th2.join();
}

//这段能够正常运行但是速度慢，可能的一种情况是：
/*
线程一获得mtx1，线程二获得cout_mtx
线程一尝试获得cout_mtx后失败，超时后进入下一循环，释放mtx1；同理可得线程二
*/