# 文件功用：建立测试支持头文件目标。
# 开发说明：只供测试或演示程序链接，正式app禁止链接此目标。
add_library(terminal_test_support INTERFACE)
target_link_libraries(terminal_test_support INTERFACE terminal::contracts)
target_include_directories(terminal_test_support INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
