# 客户端和服务器共用的 JSON 协议与界面主题。
qt_add_library(chatcommon STATIC
    chatprotocol.cpp
    chatprotocol.h
    theme.cpp
    theme.h
)
target_link_libraries(chatcommon PUBLIC Qt6::Core Qt6::Widgets)
target_include_directories(chatcommon PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
