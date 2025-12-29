#include "http_server.h"
#include "http_parser.h"
#include "utils.h"
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <mysql/mysql.h>

HttpServer::HttpServer(int port, const std::string& root_dir) 
    : port_(port), root_dir_(root_dir), listen_fd_(-1), epoll_fd_(-1),
      thread_pool_(nullptr), mysql_pool_(nullptr) {}

HttpServer::~HttpServer() {
    if (listen_fd_ >= 0) close(listen_fd_);
    if (epoll_fd_ >= 0) close(epoll_fd_);
    delete thread_pool_;
    MySQLPool::destroy_instance();
}

void HttpServer::init() {
    // 1. 创建监听Socket
    listen_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd_ < 0) error_exit("socket create failed");

    // 设置端口复用
    int opt = 1;
    if (setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        error_exit("setsockopt failed");
    }

    // 设置非阻塞
    if (!set_nonblocking(listen_fd_)) error_exit("set_nonblocking failed");

    // 2. 绑定地址
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port_);
    if (bind(listen_fd_, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        error_exit("bind failed");
    }

    // 3. 监听
    if (listen(listen_fd_, LISTEN_BACKLOG) < 0) error_exit("listen failed");

    // 4. 创建epoll实例
    epoll_fd_ = epoll_create1(0);
    if (epoll_fd_ < 0) error_exit("epoll_create failed");

    // 5. 加入监听FD到epoll
    epoll_event ev;
    ev.events = EPOLLIN | EPOLLET;
    ev.data.fd = listen_fd_;
    if (epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, listen_fd_, &ev) < 0) {
        error_exit("epoll_ctl add listen_fd failed");
    }

    // 6. 初始化线程池和MySQL连接池
    thread_pool_ = new ThreadPool(THREAD_POOL_SIZE);
    mysql_pool_ = MySQLPool::get_instance();

    std::cout << "Server init success, listen on port: " << port_ << std::endl;
}

void HttpServer::start() {
    std::cout << "Server start running..." << std::endl;
    while (true) {
        int n = epoll_wait(epoll_fd_, events_, EPOLL_MAX_EVENTS, -1);
        if (n < 0) {
            if (errno == EINTR) continue;
            error_exit("epoll_wait failed");
        }

        // 处理事件
        for (int i = 0; i < n; ++i) {
            int fd = events_[i].data.fd;
            uint32_t events = events_[i].events;

            if (fd == listen_fd_) {
                handle_new_conn();
            } else {
                handle_client_event(fd, events);
            }
        }
    }
}

void HttpServer::handle_new_conn() {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    while (true) {
        int client_fd = accept(listen_fd_, (struct sockaddr*)&client_addr, &client_len);
        if (client_fd < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;
            perror("accept failed");
            break;
        }

        // 设置非阻塞
        if (!set_nonblocking(client_fd)) {
            close(client_fd);
            continue;
        }

        // 加入epoll
        epoll_event ev;
        ev.events = EPOLLIN | EPOLLET | EPOLLONESHOT;
        ev.data.fd = client_fd;
        if (epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, client_fd, &ev) < 0) {
            perror("epoll_ctl add client_fd failed");
            close(client_fd);
        }

        std::cout << "New client connected, fd: " << client_fd << std::endl;
    }
}

void HttpServer::handle_client_event(int fd, uint32_t events) {
    if (events & (EPOLLRDHUP | EPOLLHUP | EPOLLERR)) {
        close(fd);
        epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, fd, nullptr);
        std::cout << "Client fd " << fd << " disconnected" << std::endl;
    } else if (events & EPOLLIN) {
        // 提交任务到线程池
        thread_pool_->submit([this, fd]() {
            process_request(fd);
            // 重新注册事件
            epoll_event ev;
            ev.events = EPOLLIN | EPOLLET | EPOLLONESHOT;
            ev.data.fd = fd;
            epoll_ctl(epoll_fd_, EPOLL_CTL_MOD, fd, &ev);
        });
    }
}

void HttpServer::process_request(int fd) {
    // 读取请求数据
    char buf[BUFFER_SIZE] = {0};
    std::string request_buf;
    ssize_t n = 0;
    while ((n = read(fd, buf, sizeof(buf)-1)) > 0) {
        request_buf += buf;
        memset(buf, 0, sizeof(buf));
    }

    if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
        close(fd);
        epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, fd, nullptr);
        return;
    }

    if (request_buf.empty()) {
        close(fd);
        epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, fd, nullptr);
        return;
    }

    // 解析HTTP请求
    HttpRequest req;
    if (!req.parse(request_buf)) {
        std::string resp = build_response(400, "Bad Request", "text/plain");
        write(fd, resp.c_str(), resp.size());
        close(fd);
        epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, fd, nullptr);
        return;
    }

    std::string response_body;
    std::string content_type = "text/html";

    // 处理请求
    if (req.get_path().find("/api/user") != std::string::npos) {
        response_body = handle_db_query(req.get_body());
        content_type = "application/json; charset=utf-8";
    } else {
        response_body = handle_static_file(req.get_path());
        if (response_body.empty()) {
            std::string resp = build_response(404, "Not Found", "text/plain");
            write(fd, resp.c_str(), resp.size());
            close(fd);
            epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, fd, nullptr);
            return;
        }
        content_type = get_mime_type(req.get_path());
    }

    // 响应
    std::string resp = build_response(200, response_body, content_type);
    write(fd, resp.c_str(), resp.size());

    // 关闭连接
    close(fd);
    epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, fd, nullptr);
}

std::string HttpServer::build_response(int status_code, const std::string& body, const std::string& content_type) {
    std::string status_msg;
    switch (status_code) {
        case 200: status_msg = "OK"; break;
        case 400: status_msg = "Bad Request"; break;
        case 404: status_msg = "Not Found"; break;
        default: status_msg = "Internal Server Error"; status_code = 500;
    }

    std::string resp;
    resp += "HTTP/1.1 " + std::to_string(status_code) + " " + status_msg + "\r\n";
    resp += "Content-Type: " + content_type + "\r\n";
    resp += "Content-Length: " + std::to_string(body.size()) + "\r\n";
    resp += "Connection: close\r\n";
    resp += "\r\n";
    resp += body;

    return resp;
}

std::string HttpServer::handle_static_file(const std::string& path) {
    std::string file_path = root_dir_ + path;
    std::string content;
    if (file_exists(file_path) && read_file(file_path, content)) {
        return content;
    }
    return "";
}

std::string HttpServer::handle_db_query(const std::string& body) {
    // 解析user_id
    std::string user_id = parse_post_form(body, "user_id");
    if (user_id.empty()) {
        return "{\"code\":-1, \"msg\":\"user_id is required\"}";
    }

    // 获取MySQL连接
    MYSQL* conn = mysql_pool_->get_conn();
    if (!conn) {
        return "{\"code\":-1, \"msg\":\"db connect failed\"}";
    }

    // 构造SQL
    std::string sql = "SELECT id, name, age FROM user WHERE id = " + user_id + ";";
    std::string response;

    // 执行查询
    if (mysql_query(conn, sql.c_str())) {
        response = "{\"code\":-1, \"msg\":\"" + std::string(mysql_error(conn)) + "\"}";
    } else {
        MYSQL_RES* res = mysql_store_result(conn);
        if (!res) {
            response = "{\"code\":-1, \"msg\":\"" + std::string(mysql_error(conn)) + "\"}";
        } else {
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row) {
                response = "{\"code\":0, \"data\":{\"id\":\"" + std::string(row[0]) + "\", "
                           "\"name\":\"" + std::string(row[1]) + "\", "
                           "\"age\":\"" + std::string(row[2]) + "\"}}";
            } else {
                response = "{\"code\":-1, \"msg\":\"user not found\"}";
            }
            mysql_free_result(res);
        }
    }

    // 释放连接
    mysql_pool_->release_conn(conn);
    return response;
}