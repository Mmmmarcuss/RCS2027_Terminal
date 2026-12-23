# 文件功用：建立统一来源的分域状态管理的独立构建目标。
# 开发说明：公共头文件只传递实际依赖，预留入口不代表业务已完成。
add_library(terminal_state_management STATIC
    src/MatchStateStore.cpp
    src/RobotStateStore.cpp
    src/BattlefieldStateStore.cpp
    src/LogisticsStateStore.cpp
    src/TerminalEventStore.cpp
    src/HeavyRobotStateStore.cpp
    src/LinkStatusStore.cpp
    src/DataExpiryPolicy.cpp
    src/StateReader.cpp
    src/StateUpdateDispatcher.cpp
)
target_link_libraries(terminal_state_management PUBLIC terminal::contracts)
target_include_directories(terminal_state_management PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
