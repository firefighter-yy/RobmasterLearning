#ifndef __SHAREDQUEUE_H
#define __SHAREDQUEUE_H

#include <queue>
#include <mutex>
#include <condition_variable>

/**
 * @brief 线程安全的共享队列
 */
template <typename T>
class SharedQueue
{
public:
    SharedQueue();                  //初始化shareQueue对象
    ~SharedQueue();                 //对象销毁时调用

    void setDepth(size_t depth);    //设置深度限制

    T &front();                     //获得引用
    void pop();                     //单独删除

    void push(const T &item);       //拷贝版本，保留原对象，防止原数据丢失或修改
    void push(T &&item);            //移动版本，高效快捷，避免对图像拷贝

    size_t size();                  //获得队列元素数量
    bool empty();                   //判断队列是否为空

private:
    std::deque<T> queue_;
    std::mutex mutex_;
    std::condition_variable cond_;
    size_t depth = 0;
};

template <typename T>
SharedQueue<T>::SharedQueue()           //初始化sharequeue对象，属于SharedQueue<T>类
{
    this->depth = queue_.max_size();    //将depth设置为queue_容器的最大元素数量
};

template <typename T>
SharedQueue<T>::~SharedQueue() {}


template <typename T>
void SharedQueue<T>::setDepth(size_t depth) //设置深度，参数是无符号整数
{
    this->depth = depth;                    //把成员变量depth设置为传入的值
}

template <typename T>
bool SharedQueue<T>::empty()                //返回bool
{
    return size() ? false : true;           //根据size()返回值判断
}

template <typename T>
T &SharedQueue<T>::front()                  //返回T&:引用，避免拷贝
{
    std::unique_lock<std::mutex> mlock(mutex_); //是是使用互斥锁，防止数据竞争
    while (queue_.empty())                   
    {
        cond_.wait(mlock);                  
    }
    return queue_.front();                      //返回引用，获得队列头部的元素
}

template <typename T>
void SharedQueue<T>::pop()
{
    std::unique_lock<std::mutex> mlock(mutex_);
    while (queue_.empty())
    {
        cond_.wait(mlock);
    }
    queue_.pop_front();                         //删除头部元素
}

template <typename T>
void SharedQueue<T>::push(const T &item)       
{
    std::unique_lock<std::mutex> mlock(mutex_);
    queue_.push_back(item);                     //拷贝后，将数据放在队尾
    if (queue_.size() > this->depth)            //断当前队列深度是否大于设置的深度。如果大于，就删除头部元素。
    {
        queue_.pop_front();              
    }
    mlock.unlock();     // unlock before notificiation to minimize mutex con
    cond_.notify_one(); // notify one waiting thread
}

template <typename T>
void SharedQueue<T>::push(T &&item)             
{
    std::unique_lock<std::mutex> mlock(mutex_);
    queue_.push_back(std::move(item));              //将新数据移动放在队列尾部
    if (queue_.size() > this->depth)
    {
        queue_.pop_front();
    }
    mlock.unlock();     // unlock before notificiation to minimize mutex con
    cond_.notify_one(); // notify one waiting thread
}

template <typename T>
size_t SharedQueue<T>::size()
{
    std::unique_lock<std::mutex> mlock(mutex_);
    size_t size = queue_.size();
    mlock.unlock();
    return size;
}

#endif