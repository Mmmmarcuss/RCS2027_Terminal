# 文件功用：建立队内终端数据同步的独立构建目标。
# 开发说明：当前只编译占位文件；负责人实现时按实际需要添加PRIVATE依赖，禁止根目标统一暴露所有SDK。
add_library(terminal_terminal_sync STATIC
    src/TerminalSyncService.cpp
    src/TcpTerminalLink.cpp
    src/TeamTerminalDirectory.cpp
    src/SyncMessageValidator.cpp
    src/DisabledTerminalLink.cpp
)
target_link_libraries(terminal_terminal_sync PUBLIC terminal::contracts)
target_include_directories(terminal_terminal_sync PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
