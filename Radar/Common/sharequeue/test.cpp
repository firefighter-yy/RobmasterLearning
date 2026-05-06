#include "SimpleThreadSafeQueue.h"
#include <iostream>
#include <thread>
#include <vector>

void producer(SimpleThreadSafeQueue<int>& queue,int id){
    for(int i=0;i<5;i++){
        int value=id*100+i;
        queue.push(value);
        std::cout<<"生产者"<<id<<"生产"<<value<<std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

void consumer(SimpleThreadSafeQueue<int>& queue,int id){
    int value;
    int count=0;
    while(count <10){
        if(queue.try_pop(value)){
            std::cout<<"消费者"<<id<<"消费"<<value<<std::endl;
            count++;
        }
        else{
            std::cout<<"消费者"<<id<<"等待..."<<std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
        }
    }
}

int main()
{
    SimpleThreadSafeQueue<int> queue;

    std::thread p1(producer,std::ref(queue),1);
    std::thread p2(producer,std::ref(queue),2);
    std::thread c1(consumer,std::ref(queue),1);
    std::thread c2(consumer,std::ref(queue),2);

    p1.join();
    p2.join();
    c1.join();
    c2.join();
    
    std::cout<<"最终队列大小:"<<queue.size()<<std::endl;
    return 0;
}