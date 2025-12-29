#指定CMake最低版本
cmake_minimum_required(VERSION 3.10)

#项目名称和语言
project(http_server LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#设置编译选项
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O2")

#查找MySQL库
find_library(MYSQL_LIB mysqlclient)
if(NOT MYSQL_LIB)
    message(FATAL_ERROR "MySQL library not found! Please install libmysqlclient-dev.")
endif()

#查找pthread库
find_package(Threads REQUIRED)

#收集所有源文件
file(GLOB SOURCES 
    ${CMAKE_SOURCE_DIR}/*.cpp
)

#生成可执行文件
add_executable(http_server ${SOURCES})

#链接依赖库
target_link_libraries(http_server 
    PRIVATE 
    Threads::Threads
    ${MYSQL_LIB}
)

#指定可执行文件输出路径
set(EXECUTABLE_OUTPUT_PATH ${CMAKE_BINARY_DIR}/bin)

#复制wwwroot目录到构建目录
file(COPY ${CMAKE_SOURCE_DIR}/wwwroot DESTINATION ${CMAKE_BINARY_DIR}/bin)