#ifndef MYSQL_POOL_H
#define MYSQL_POOL_H

#include <mysql/mysql.h>
#include <string>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <atomic>

// MySQL连接池（单例模式）
class MySQLPool {
public:
    // 获取单例实例
    static MySQLPool* get_instance();

    // 销毁连接池
    static void destroy_instance();

    // 获取一个数据库连接
    MYSQL* get_conn();

    // 释放连接（放回连接池）
    void release_conn(MYSQL* conn);

    // 获取连接池大小
    int get_pool_size() const { return pool_size_; }

private:
    // 私有构造/析构（单例）
    MySQLPool();
    ~MySQLPool();
    MySQLPool(const MySQLPool&) = delete;
    MySQLPool& operator=(const MySQLPool&) = delete;

    //初始化连接池
    bool init_pool();

    static MySQLPool* instance_;       
    static std::mutex instance_mtx_; 

    std::queue<MYSQL*> conn_queue_; 
    std::mutex queue_mtx_;
    std::condition_variable cv_;        //条件变量
    int pool_size_;                     //连接池大小
    std::atomic<bool> stop_;            //停止标志
};

#endif // MYSQL_POOL_H