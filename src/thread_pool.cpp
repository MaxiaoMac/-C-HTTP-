#include "thread_pool.h"
#include "utils.h"
#include <iostream>

ThreadPool::ThreadPool(size_t thread_num) : stop_(false) {
    //创建指定数量的工作线程
    for (size_t i = 0; i < thread_num; ++i) {
        threads_.emplace_back(&ThreadPool::worker, this);
    }
}

ThreadPool::~ThreadPool() {
    stop_ = true;
    cv_.notify_all(); //唤醒所有线程
    for (auto& t : threads_) {
        if (t.joinable()) {
            t.join();
        }
    }
}

void ThreadPool::submit(std::function<void()> task) {
    {
        std::lock_guard<std::mutex> lock(mtx_);
        if (stop_) {
            error_exit("ThreadPool is stopped");
            return;
        }
        tasks_.emplace(std::move(task));
    }
    cv_.notify_one(); //唤醒一个空闲线程
}

void ThreadPool::worker() {
    while (!stop_) {
        std::function<void()> task;
        //加锁获取任务
        {
            std::unique_lock<std::mutex> lock(mtx_);
            cv_.wait(lock, [this]() { 
                return stop_ || !tasks_.empty(); 
            });
            if (stop_ && tasks_.empty()) {
                return;
            }
            task = std::move(tasks_.front());
            tasks_.pop();
        }
        //执行任务
        try {
            task();
        } catch (const std::exception& e) {
            std::cerr << "Task execute error: " << e.what() << std::endl;
        }
    }
}