#ifndef CONFIG_H
#define CONFIG_H

#include <string>

//服务器基础配置
const int SERVER_PORT = 8080;                //监听端口
const std::string SERVER_ROOT = "./wwwroot"; //静态文件根目录
const int THREAD_POOL_SIZE = 4;              //线程池大小（建议=CPU核心数）
const int EPOLL_MAX_EVENTS = 1024;           //epoll最大监听事件数
const int BUFFER_SIZE = 4096;                //读写缓冲区大小
const int LISTEN_BACKLOG = 128;              //socket监听队列大小


const std::string MYSQL_HOST = "127.0.0.1";  //MySQL地址
const std::string MYSQL_USER = "root";       //MySQL用户名
const std::string MYSQL_PWD = "123456";      //MySQL密码（替换为你的密码）
const std::string MYSQL_DB = "test_db";      //目标数据库
const int MYSQL_SERVER_PORT = 3306;          //MySQL端口
const int MYSQL_POOL_SIZE = 5;               //连接池大小

#endif // CONFIG_H