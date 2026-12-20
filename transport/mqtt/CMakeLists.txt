# 文件功用：建立MQTT连接、收发与重连的独立构建目标。
# 开发说明：公共头文件只传递实际依赖，预留入口不代表业务已完成。
add_library(terminal_transport_mqtt STATIC
    src/MqttTransport.cpp
)
target_link_libraries(terminal_transport_mqtt PUBLIC terminal::contracts)
target_include_directories(terminal_transport_mqtt PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(terminal_transport_mqtt PUBLIC Qt6::Mqtt PRIVATE terminal_message_schema)
