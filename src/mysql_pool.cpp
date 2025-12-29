#include "mysql_pool.h"
#include "config.h"
#include "utils.h"
#include <iostream>

//静态成员初始化
MySQLPool* MySQLPool::instance_ = nullptr;
std::mutex MySQLPool::instance_mtx_;

MySQLPool* MySQLPool::get_instance() {
    if (instance_ == nullptr) {
        std::lock_guard<std::mutex> lock(instance_mtx_);
        if (instance_ == nullptr) {
            instance_ = new MySQLPool();
        }
    }
    return instance_;
}

void MySQLPool::destroy_instance() {
    if (instance_) {
        delete instance_;
        instance_ = nullptr;
    }
}

MySQLPool::MySQLPool() : pool_size_(MYSQL_POOL_SIZE), stop_(false) {
    if (!init_pool()) {
        error_exit("MySQL pool init failed");
    }
}

MySQLPool::~MySQLPool() {
    stop_ = true;
    cv_.notify_all();
    //释放所有连接
    std::lock_guard<std::mutex> lock(queue_mtx_);
    while (!conn_queue_.empty()) {
        MYSQL* conn = conn_queue_.front();
        conn_queue_.pop();
        mysql_close(conn);
    }
}

bool MySQLPool::init_pool() {
    //创建指定数量的MySQL连接
    for (int i = 0; i < pool_size_; ++i) {
        MYSQL* conn = mysql_init(nullptr);
        if (!conn) {
            std::cerr << "mysql_init failed: " << mysql_error(conn) << std::endl;
            return false;
        }

        //连接数据库
        if (!mysql_real_connect(conn, MYSQL_HOST.c_str(), MYSQL_USER.c_str(),
                                MYSQL_PWD.c_str(), MYSQL_DB.c_str(), MYSQL_SERVER_PORT, nullptr, 0)) {
            std::cerr << "mysql_connect failed: " << mysql_error(conn) << std::endl;
            mysql_close(conn);
            return false;
        }

        //设置字符集为utf8
        mysql_set_character_set(conn, "utf8");
        conn_queue_.push(conn);
    }
    std::cout << "MySQL pool init success, pool size: " << pool_size_ << std::endl;
    return true;
}

MYSQL* MySQLPool::get_conn() {
    std::unique_lock<std::mutex> lock(queue_mtx_);
    //等待空闲连接
    cv_.wait(lock, [this]() { return stop_ || !conn_queue_.empty(); });
    
    if (stop_) return nullptr;

    MYSQL* conn = conn_queue_.front();
    conn_queue_.pop();
    return conn;
}

void MySQLPool::release_conn(MYSQL* conn) {
    if (!conn) return;

    std::lock_guard<std::mutex> lock(queue_mtx_);
    conn_queue_.push(conn);
    cv_.notify_one();
}