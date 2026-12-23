# 独立模拟器共用输出目录，保留原启动脚本路径。
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
add_subdirectory(referee_system)
add_subdirectory(video_stream)
