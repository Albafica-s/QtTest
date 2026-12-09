qt_add_executable(tst_chat tst_chat.cpp)
target_link_libraries(tst_chat PRIVATE chatserver_core chatclient_core chatcommon Qt6::Test)
add_test(NAME chat COMMAND tst_chat)
set_tests_properties(chat PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
