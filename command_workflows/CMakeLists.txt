# 文件功用：建立类型化操作、命令调度和控制权的独立构建目标。
# 开发说明：当前只编译占位文件；负责人实现时按实际需要添加PRIVATE依赖，禁止根目标统一暴露所有SDK。
add_library(terminal_command_workflows STATIC
    src/UserActionGateway.cpp
    src/CommandService.cpp
    src/CommandScheduler.cpp
    src/RolePermissions.cpp
    src/DeviceInputService.cpp
    src/ControlAuthorityManager.cpp
    src/HeavyRobotService.cpp
)
target_link_libraries(terminal_command_workflows PUBLIC terminal::contracts)
target_include_directories(terminal_command_workflows PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
