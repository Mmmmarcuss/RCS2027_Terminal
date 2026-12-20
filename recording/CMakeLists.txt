# 文件功用：建立文件日志、SQLite与只读回放的独立构建目标。
# 开发说明：当前只编译占位文件；负责人实现时按实际需要添加PRIVATE依赖，禁止根目标统一暴露所有SDK。
add_library(terminal_recording STATIC
    src/RecorderService.cpp
    src/FileLogWriter.cpp
    src/SqliteRecordWriter.cpp
    src/RecordingReplaySource.cpp
)
target_link_libraries(terminal_recording PUBLIC terminal::contracts)
target_include_directories(terminal_recording PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
