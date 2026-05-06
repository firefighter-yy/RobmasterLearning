#include <iostream>
#include <thread>
#include <array>        //存放多个线程的容器
#include <cstdio>       //printf头文件

void greeting(int idx){
    //std::cout<<"Hello from thread"<<idx<<std::endl;
    printf("Hello from thread %d\n",idx);       //prinf是线程安全(多线程可以同时调用printf而不会造成输出混乱)
}

int main()
{
    const int N = 10;
    std::array<std::thread,N> workers;
    for(int i=0;i<N;i++)
    {
        workers[i]=std::thread(greeting,i);
    }

    for(auto& worker:workers)
    {
        worker.join();
    }
};