# 用途：构建独立的本机 MQTT 数据发送端。
# 开发说明：只链接 MQTT 与共享协议，独立进程运行。
add_executable(RobotStatusSimulator src/main.cpp)
target_link_libraries(RobotStatusSimulator PRIVATE Qt6::Mqtt terminal_message_schema)
