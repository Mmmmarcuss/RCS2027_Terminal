# 文件功用：建立车端自定义bytes协议适配的独立构建目标。
# 开发说明：当前只编译占位文件；负责人实现时按实际需要添加PRIVATE依赖，禁止根目标统一暴露所有SDK。
add_library(terminal_robot_custom_data STATIC
    src/RobotCustomDataCodec.cpp
    src/RobotCustomPayloadDispatcher.cpp
)
target_link_libraries(terminal_robot_custom_data PUBLIC terminal::contracts)
target_include_directories(terminal_robot_custom_data PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
