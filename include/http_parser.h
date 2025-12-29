#ifndef HTTP_PARSER_H
#define HTTP_PARSER_H

#include <string>
#include <unordered_map>

class HttpRequest {
public:
    //解析请求缓冲区
    bool parse(const std::string& buf);

    //获取请求方法
    std::string get_method() const { return method_; }

    //获取请求路径
    std::string get_path() const { return path_; }

    //获取HTTP版本
    std::string get_version() const { return version_; }

    //获取请求体
    std::string get_body() const { return body_; }

    //获取请求头
    std::string get_header(const std::string& key) const {
        auto it = headers_.find(key);
        return it != headers_.end() ? it->second : "";
    }

private:
    //解析请求行
    bool parse_request_line(const std::string& line);

    //解析请求头
    bool parse_headers(const std::string& header_part);

    std::string method_;                  // 请求方法（GET/POST）
    std::string path_;                    // 请求路径
    std::string version_;                 // HTTP版本
    std::unordered_map<std::string, std::string> headers_; // 请求头
    std::string body_;                    // 请求体（POST）
};

#endif // HTTP_PARSER_H