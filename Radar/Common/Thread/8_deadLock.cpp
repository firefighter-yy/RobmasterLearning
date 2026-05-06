#include <iostream>
#include <thread>
#include <mutex>
#include <chrono>

using namespace std::chrono_literals;

class DemoClass
{
private:
    std::mutex mtx1;
    std::mutex cout_mtx;
    int count=0;

public:
    void func1(){
        {
            std::lock_guard lock1(mtx1);
            std::lock_guard lock2(cout_mtx);
            std::cout<<"[func1]Count="<<count<<"\n";
        }
        std::this_thread::sleep_for(1ms);
    }
    void func2(){
        {
            std::lock_guard lock1(cout_mtx);
            std::lock_guard lock2(mtx1);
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

/*
可能死锁的情况：
线程一获得了mtx1，线程获得了cout_mtx
程序继续执行
线程一想要获得cout_mtx，但被线程二占有，所以进入阻塞状态
线程二想要获得mtx1，但被线程一占有，所以也进入阻塞状态
程序永远处于阻塞状态，无法执行下去
*/