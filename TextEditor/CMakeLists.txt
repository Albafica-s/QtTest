cmake_minimum_required(VERSION 3.16)

project(TextEditor VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Test)

# 主窗口与各个对话框放在静态库里，应用程序和单元测试共用同一份代码。
qt_add_library(texteditor_core STATIC
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    codeeditor.cpp
    codeeditor.h
    finddialog.cpp
    finddialog.h
    replacedialog.cpp
    replacedialog.h
    aboutdialog.cpp
    aboutdialog.h
    theme.cpp
    theme.h
)
target_link_libraries(texteditor_core PUBLIC Qt6::Widgets)
target_include_directories(texteditor_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# qrc 直接编进可执行文件：静态库中的资源对象如果没人引用，会被链接器丢弃。
qt_add_executable(TextEditor WIN32
    main.cpp
    resources.qrc
)
target_link_libraries(TextEditor PRIVATE texteditor_core)

enable_testing()

qt_add_executable(tst_texteditor
    tests/tst_texteditor.cpp
)
target_link_libraries(tst_texteditor PRIVATE texteditor_core Qt6::Test)
add_test(NAME texteditor COMMAND tst_texteditor)
set_tests_properties(texteditor PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# 用于生成实验报告截图的辅助工具，不影响编辑器本身。
qt_add_executable(capture_screenshots
    tools/capture_screenshots.cpp
    resources.qrc
)
target_link_libraries(capture_screenshots PRIVATE texteditor_core)
