# 文件功用：导出C++17公共契约头文件，不链接Qt或FFmpeg。
# 开发说明：使用terminal::contracts目标；新增头文件需参与独立包含检查。
add_library(terminal_contracts INTERFACE)
add_library(terminal::contracts ALIAS terminal_contracts)
target_compile_features(terminal_contracts INTERFACE cxx_std_17)
target_include_directories(terminal_contracts INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
