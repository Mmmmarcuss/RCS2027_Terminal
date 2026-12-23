# 文件功用：建立UDP视频重组、解码与阶段诊断的独立构建目标。
# 开发说明：仅桌面构建需要 FFmpeg，依赖限定在视频模块内部。
add_library(terminal_video STATIC
    src/VideoReceiver.cpp

    src/FfmpegVideoDecoder.cpp
    src/LatestVideoFrameBuffer.cpp
    src/VideoStatusMonitor.cpp
)
target_link_libraries(terminal_video PUBLIC terminal::contracts)
target_include_directories(terminal_video PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

if(RCS_BUILD_APP)
    find_package(Qt6 REQUIRED COMPONENTS Network)
    target_sources(terminal_video PRIVATE src/VideoFrameReassembler.cpp src/VideoPacketParser.cpp src/VideoUdpReceiver.cpp)
    target_link_libraries(terminal_video PUBLIC Qt6::Network)
    set(FFMPEG_ROOT "$ENV{FFMPEG_ROOT}" CACHE PATH "FFmpeg development package directory")
    if(NOT FFMPEG_ROOT)
        message(FATAL_ERROR "Set FFMPEG_ROOT to the FFmpeg directory containing include and lib.")
    endif()
    message(STATUS "FFmpeg root: ${FFMPEG_ROOT}")

    target_include_directories(terminal_video PRIVATE "${FFMPEG_ROOT}/include")
    foreach(component IN ITEMS avcodec avformat avutil swscale)
        if(NOT EXISTS "${FFMPEG_ROOT}/include/lib${component}/${component}.h")
            message(FATAL_ERROR "Missing FFmpeg header: lib${component}/${component}.h under ${FFMPEG_ROOT}/include")
        endif()

        # 切换 SDK 目录后重新查找，避免混用不同版本的头文件和库。
        string(TOUPPER "${component}" component_upper)
        find_library(FFMPEG_${component_upper}
            NAMES ${component}
            PATHS "${FFMPEG_ROOT}/lib"
            NO_DEFAULT_PATH NO_CACHE REQUIRED
        )
        message(STATUS "FFmpeg ${component}: ${FFMPEG_${component_upper}}")
        target_link_libraries(terminal_video PRIVATE "${FFMPEG_${component_upper}}")
    endforeach()

    target_compile_definitions(
        terminal_video PRIVATE TERMINAL_HAS_FFMPEG
    )
endif()
