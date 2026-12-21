# 用途：构建独立的本机 MQTT 数据发送端。
# 开发说明：只链接 MQTT 与共享协议，独立进程运行。
add_executable(RobotStatusSimulator src/main.cpp)
target_link_libraries(RobotStatusSimulator PRIVATE Qt6::Mqtt terminal_message_schema)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
add_executable(RefereeSimulator WIN32 src/RefereeSimulator.cpp)
target_link_libraries(RefereeSimulator PRIVATE Qt6::Widgets Qt6::Mqtt terminal_message_schema)
if(BUILD_TESTING)
    add_test(NAME referee_scenarios COMMAND RefereeSimulator --self-test)
    set_tests_properties(referee_scenarios PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1" TIMEOUT 15)
endif()

if(BUILD_TESTING AND WIN32 AND EXISTS "$ENV{ProgramFiles}/mosquitto/mosquitto.exe")
    add_test(NAME referee_loopback COMMAND RefereeSimulator --loopback-test)
    set_tests_properties(referee_loopback PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1" TIMEOUT 20)
endif()
