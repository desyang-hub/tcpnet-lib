cmake_minimum_required(VERSION 3.10)
project(tcpnet LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Output directories
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Compiler warnings
add_compile_options(-Wall -Wextra -Wpedantic -Werror)

# Source files
set(BASE_SOURCES
    src/base/Timestamp.cpp
    src/base/logging.cpp
)

set(NET_SOURCES
    src/net/Channel.cpp
    src/net/Poller.cpp
    src/net/EventLoop.cpp
    src/net/TcpConnection.cpp
    src/net/TcpServer.cpp
    src/net/TcpClient.cpp
)

# Library target
add_library(tcpnet STATIC ${BASE_SOURCES} ${NET_SOURCES})

target_include_directories(tcpnet
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(tcpnet PRIVATE pthread)

# Examples
add_subdirectory(examples)
