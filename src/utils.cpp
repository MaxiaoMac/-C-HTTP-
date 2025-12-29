#include "utils.h"
#include "config.h"
#include <iostream>
#include <fstream>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <unordered_map>


static const std::unordered_map<std::string, std::string> MIME_MAP = {
    {".html", "text/html; charset=utf-8"},
    {".css", "text/css; charset=utf-8"},
    {".js", "application/javascript"},
    {".jpg", "image/jpeg"},
    {".png", "image/png"},
    {".gif", "image/gif"},
    {".txt", "text/plain; charset=utf-8"},
    {".ico", "image/x-icon"}
};

void error_exit(const std::string& msg, const char* file, int line) {
    std::cerr << "[" << file << ":" << line << "] Error: " << msg;
    perror(" ");
    exit(EXIT_FAILURE);
}

bool set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) return false;
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK) != -1;
}

std::vector<std::string> split(const std::string& s, const std::string& delim) {
    std::vector<std::string> res;
    size_t start = 0, end = s.find(delim);
    while (end != std::string::npos) {
        res.push_back(s.substr(start, end - start));
        start = end + delim.size();
        end = s.find(delim, start);
    }
    res.push_back(s.substr(start));
    return res;
}

bool read_file(const std::string& path, std::string& out) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) return false;

    file.seekg(0, std::ios::end);
    size_t size = file.tellg();
    file.seekg(0, std::ios::beg);
    out.resize(size);
    file.read(&out[0], size);
    file.close();
    return true;
}

bool file_exists(const std::string& path) {
    struct stat st;
    return stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

std::string get_mime_type(const std::string& filename) {
    size_t dot_pos = filename.find_last_of('.');
    if (dot_pos == std::string::npos) return "application/octet-stream";

    std::string ext = filename.substr(dot_pos);
    auto it = MIME_MAP.find(ext);
    return it != MIME_MAP.end() ? it->second : "application/octet-stream";
}

std::string parse_post_form(const std::string& body, const std::string& key) {
    std::vector<std::string> pairs = split(body, "&");
    for (const auto& pair : pairs) {
        std::vector<std::string> kv = split(pair, "=");
        if (kv.size() == 2 && kv[0] == key) {
            return kv[1];
        }
    }
    return "";
}