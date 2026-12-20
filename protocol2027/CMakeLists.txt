# 用途：从同一份协议生成客户端和模拟器使用的消息类型。
# 开发说明：解析器单独链接，防止模拟器依赖客户端实现。
add_library(terminal_message_schema STATIC src/MqttTopicRegistry.cpp)
set_target_properties(terminal_message_schema PROPERTIES AUTOMOC ON)
target_include_directories(terminal_message_schema PUBLIC include "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(terminal_message_schema PUBLIC Qt6::Protobuf)
qt_add_protobuf(terminal_message_schema PROTO_FILES proto/robomaster2027.proto)

add_library(terminal_protocol2027 STATIC src/ProtocolCodec.cpp src/CommandEncoder.cpp)
target_include_directories(terminal_protocol2027 PUBLIC include)
target_link_libraries(terminal_protocol2027 PUBLIC terminal::contracts PRIVATE terminal_message_schema)
