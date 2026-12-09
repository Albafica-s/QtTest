# 服务器：ChatServer 负责协议与路由，ClientSession 在线程池里处理每个连接。
qt_add_library(chatserver_core STATIC
    chatserver.cpp
    chatserver.h
    clientsession.cpp
    clientsession.h
    serverwindow.cpp
    serverwindow.h
)
target_link_libraries(chatserver_core PUBLIC Qt6::Widgets Qt6::Network chatcommon)
target_include_directories(chatserver_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

qt_add_executable(ChatServer WIN32 main.cpp)
target_link_libraries(ChatServer PRIVATE chatserver_core)
