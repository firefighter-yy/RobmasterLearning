#include <deque>
#include <iostream>

int main()
{
    std::deque<int> dq;

    //1. 在两端添加元素
    dq.push_back(30);       //尾部添加：{30}
    dq.push_front(20);      //头部添加：{20,30}
    dq.push_back(40);       //{20.30.40}
    dq.push_front(10);      //{10,20,30,40}

    //2. 访问元素
    std::cout<<dq[0]<<std::endl;        //10,随机访问，不检查边界
    std::cout<<dq.at(1)<<std::endl;     //20, 随机访问，检查边界(越界抛出异常)
    std::cout<<dq.front()<<std::endl;   //10, 第一个元素
    std::cout<<dq.back()<<std::endl;    //40, 最后一个元素

    //3. 在两端删除元素
    dq.pop_back();          //移除40 ->{10,20,30}
    dq.pop_front();         //移除10 ->{20,30}

    //4. 获取大小
    std::cout<<"Size:" <<dq.size()<<std::endl;      // 2

    //5. 遍历(与其他容器类似)
    for(int num : dq){
        std::cout<<num<<" ";   // 20 30
    }
    std::cout<<std::endl;

    //6. 清空
    dq.clear();

    return 0;
}