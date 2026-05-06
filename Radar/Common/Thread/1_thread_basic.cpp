#include <iostream>
#include <thread>

void hello(const std::string& name)
{
    std::cout<<"hello,"<<name<<".[Thread ID="<<std::this_thread::get_id()<<"]\n";
}

int main()
{
    std::thread mythread(hello,std::string("world"));
    if(mythread.joinable())
        mythread.join();
    return 0;
}