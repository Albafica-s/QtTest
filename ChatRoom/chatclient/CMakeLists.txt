# 客户端：ChatClient 负责网络与协议，ClientWindow 只处理界面。
qt_add_library(chatclient_core STATIC
    chatclient.cpp
    chatclient.h
    clientwindow.cpp
    clientwindow.h
    appinfo.h
)
target_link_libraries(chatclient_core PUBLIC Qt6::Widgets Qt6::Network chatcommon)
target_include_directories(chatclient_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

qt_add_executable(ChatClient WIN32 main.cpp)
target_link_libraries(ChatClient PRIVATE chatclient_core)
