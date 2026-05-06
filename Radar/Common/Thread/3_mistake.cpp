#include <future>
#include <iostream>
#include <thread>

void compute_pi(const long num_steps,std::promise<double>& promise){
    double step =1.0/num_steps;
    double sum=0.0;
    for(long i=0;i<num_steps;i++){
        double x=(i+0.5)*step;
        sum+=4.0/(1.0+x*x);
    }
    promise.set_value(sum*step);
}

void display(std::future<double>& receiver){
    double pi=receiver.get();
    std::cout<<"返回值="<<pi<<std::endl;
};
    /*在display函数中错误处理
    try{
        double pi=receiver.get();
        std::cout<<"返回值="<<pi<<std::endl;
    } catch(const std::exception& e) {
        std::cerr<<"获得结果时出错:"<<e.what()<<std::endl;
        }
    */

int main(void)
{
    const int N_STEPS = 100000000;
    std::promise<double>promise;
    auto receiver=promise.get_future();
    //std::shared_future<double> shared_receiver(promise.get_future());
    std::thread th1(compute_pi,N_STEPS,std::ref(promise));
    std::thread th2(display,std::ref(receiver));
    th1.join();
    th2.join();
}