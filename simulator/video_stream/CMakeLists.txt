# 图传模拟工具只使用 Qt 网络和 FFmpeg。
add_executable(VideoStreamSimulator src/main.cpp src/VideoStreamSimulator.cpp src/VideoPacketSender.cpp)
target_include_directories(VideoStreamSimulator PRIVATE "${FFMPEG_ROOT}/include" ../../video/include)
target_link_directories(VideoStreamSimulator PRIVATE "${FFMPEG_ROOT}/lib")
target_link_libraries(VideoStreamSimulator PRIVATE Qt6::Network avformat avcodec)
