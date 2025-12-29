#include "http_parser.h"
#include "utils.h"
#include <iostream>

bool HttpRequest::parse(const std::string& buf) {
    //分割请求头和请求体
    size_t sep_pos = buf.find("\r\n\r\n");
    if (sep_pos == std::string::npos) return false;

    //解析请求头部分
    std::string header_part = buf.substr(0, sep_pos);
    std::vector<std::string> lines = split(header_part, "\r\n");
    if (lines.empty()) return false;

    //解析请求行
    if (!parse_request_line(lines[0])) return false;

    //解析请求头
    if (lines.size() > 1 && !parse_headers(header_part)) return false;

    //解析请求体（POST）
    if (method_ == "POST") {
        body_ = buf.substr(sep_pos + 4);
    }

    //路径默认值
    if (path_ == "/") path_ = "/index.html";

    return true;
}

bool HttpRequest::parse_request_line(const std::string& line) {
    std::vector<std::string> parts = split(line, " ");
    if (parts.size() != 3) return false;

    method_ = parts[0];
    path_ = parts[1];
    version_ = parts[2];

    // 仅支持GET/POST
    if (method_ != "GET" && method_ != "POST") return false;

    return true;
}

bool HttpRequest::parse_headers(const std::string& header_part) {
    std::vector<std::string> lines = split(header_part, "\r\n");
    for (size_t i = 1; i < lines.size(); ++i) {
        size_t colon_pos = lines[i].find(": ");
        if (colon_pos == std::string::npos) continue;

        std::string key = lines[i].substr(0, colon_pos);
        std::string value = lines[i].substr(colon_pos + 2);
        headers_[key] = value;
    }
    return true;
}