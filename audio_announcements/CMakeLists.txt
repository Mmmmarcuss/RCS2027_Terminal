# 文件功用：建立事件提示与音频播报的独立构建目标。
# 开发说明：当前只编译占位文件；负责人实现时按实际需要添加PRIVATE依赖，禁止根目标统一暴露所有SDK。
add_library(terminal_audio_announcements STATIC
    src/AudioAnnouncementService.cpp
    src/AudioAnnouncementPolicy.cpp
    src/AudioAnnouncementQueue.cpp
    src/QtAudioOutput.cpp
)
target_link_libraries(terminal_audio_announcements PUBLIC terminal::contracts)
target_include_directories(terminal_audio_announcements PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
