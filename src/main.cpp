#include "http_server.h"
#include "config.h"
#include "utils.h"
#include <iostream>
#include <cstdlib>

int main(int argc, char* argv[]) {
    //解析端口
    int port = SERVER_PORT;
    if (argc >= 2) {
        port = atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            std::cerr << "Invalid port number" << std::endl;
            return EXIT_FAILURE;
        }
    }

    try {
        HttpServer server(port, SERVER_ROOT);
        server.init();
        server.start();
    } catch (const std::exception& e) {
        error_exit(std::string("Server error: ") + e.what());
    }

    return EXIT_SUCCESS;
}