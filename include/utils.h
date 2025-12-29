#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>
#include <sys/stat.h>

// 错误输出并退出
void error_exit(const std::string& msg, const char* file = __FILE__, int line = __LINE__);

//设置socket为非阻塞模式
bool set_nonblocking(int fd);

//分割字符串
std::vector<std::string> split(const std::string& s, const std::string& delim);

//读取文件内容（以二进制模式）
bool read_file(const std::string& path, std::string& out);

//判断文件是否存在
bool file_exists(const std::string& path);

//获取文件MIME类型
std::string get_mime_type(const std::string& filename);

//解析POST表单
std::string parse_post_form(const std::string& body, const std::string& key);

#endif // UTILS_H