cmake_minimum_required(VERSION 3.16)

project(ChatRoom VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Test)

# subdirs 结构：公共协议库、服务器、客户端，测试和截图工具单独成目录。
add_subdirectory(chatcommon)
add_subdirectory(chatserver)
add_subdirectory(chatclient)

enable_testing()
add_subdirectory(tests)
add_subdirectory(tools)
