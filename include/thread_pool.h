#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>

class ThreadPool {
private:
    std::vector<std::thread> threads_;           //工作线程数组
    std::queue<std::function<void()>> tasks_;    //任务队列
    std::mutex mtx_;                             //队列互斥锁
    std::condition_variable cv_;                 //条件变量
    std::atomic<bool> stop_;                     //线程池停止

    //线程工作函数
    void worker();

public:
    //构造函数
    explicit ThreadPool(size_t thread_num);
    ~ThreadPool();

    //提交任务
    void submit(std::function<void()> task);
};

#endif // THREAD_POOL_H