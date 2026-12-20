# 文件功用：建立UDP视频重组、解码与阶段诊断的独立构建目标。
# 开发说明：当前只编译占位文件；负责人实现时按实际需要添加PRIVATE依赖，禁止根目标统一暴露所有SDK。
add_library(terminal_video STATIC
    src/VideoReceiver.cpp
    src/VideoFrameReassembler.cpp
    src/FfmpegVideoDecoder.cpp
    src/LatestVideoFrameBuffer.cpp
    src/VideoStatusMonitor.cpp
)
target_link_libraries(terminal_video PUBLIC terminal::contracts)
target_include_directories(terminal_video PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
