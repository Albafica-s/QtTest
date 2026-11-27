cmake_minimum_required(VERSION 3.16)

project(HospitalSystem VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql Test)

# 数据访问、视图模型和界面放在静态库里，应用程序和单元测试共用同一份代码。
qt_add_library(hospital_core STATIC
    appinfo.h
    database.cpp
    database.h
    patientrepository.cpp
    patientrepository.h
    patientmodel.cpp
    patientmodel.h
    sexdelegate.cpp
    sexdelegate.h
    loginpage.cpp
    loginpage.h
    homepage.cpp
    homepage.h
    patientpage.cpp
    patientpage.h
    patientdialog.cpp
    patientdialog.h
    mainwindow.cpp
    mainwindow.h
    theme.cpp
    theme.h
)
target_link_libraries(hospital_core PUBLIC Qt6::Widgets Qt6::Sql)
target_include_directories(hospital_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# qrc 直接编进可执行文件：静态库中的资源对象如果没人引用，会被链接器丢弃。
qt_add_executable(HospitalSystem WIN32
    main.cpp
    resources.qrc
)
target_link_libraries(HospitalSystem PRIVATE hospital_core)

enable_testing()

qt_add_executable(tst_hospital
    tests/tst_hospital.cpp
)
target_link_libraries(tst_hospital PRIVATE hospital_core Qt6::Test)
add_test(NAME hospital COMMAND tst_hospital)
set_tests_properties(hospital PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# 用于生成实验报告截图的辅助工具，不影响程序本身。
qt_add_executable(capture_screenshots
    tools/capture_screenshots.cpp
    resources.qrc
)
target_link_libraries(capture_screenshots PRIVATE hospital_core)
