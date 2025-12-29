#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include "thread_pool.h"
#include "mysql_pool.h"
#include "config.h"
#include <string>
#include <sys/epoll.h>

class HttpServer {
public:
    HttpServer(int port, const std::string& root_dir);
    ~HttpServer();

    //初始化服务器
    void init();

    //启动服务器
    void start();

private:
    //处理新客户端连接
    void handle_new_conn();

    //处理客户端事件
    void handle_client_event(int fd, uint32_t events);

    //处理客户端请求
    void process_request(int fd);

    //构造HTTP响应
    std::string build_response(int status_code, const std::string& body, const std::string& content_type);

    //处理静态文件
    std::string handle_static_file(const std::string& path);

    //处理数据库查询
    std::string handle_db_query(const std::string& body);

    int port_;                     // 监听端口
    std::string root_dir_;         // 静态文件根目录
    int listen_fd_;                // 监听Socket FD
    int epoll_fd_;                 // epoll FD
    epoll_event events_[EPOLL_MAX_EVENTS]; // epoll事件数组
    ThreadPool* thread_pool_;      // 线程池指针
    MySQLPool* mysql_pool_;        // MySQL连接池指针
};

#endif // HTTP_SERVER_H