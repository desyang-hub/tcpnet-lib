cmake_minimum_required(VERSION 3.10)

add_executable(simple_echo SimpleEcho.cpp)
target_link_libraries(simple_echo PRIVATE tcpnet)

add_executable(callback_echo CallbackEcho.cpp)
target_link_libraries(callback_echo PRIVATE tcpnet)

add_executable(echo_server EchoServer.cpp)
target_link_libraries(echo_server PRIVATE tcpnet)

add_executable(echo_client EchoClient.cpp)
target_link_libraries(echo_client PRIVATE tcpnet)
