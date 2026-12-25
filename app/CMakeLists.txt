# 用途：组合桌面客户端，并向集成测试提供同一份界面和启动实现。
# 开发说明：使用 OBJECT 保证两个可执行文件都包含 Qt 资源。
add_library(terminal_app OBJECT VideoItem.h VideoItem.cpp AppBootstrap.cpp AppConfigLoader.cpp MessagePanel.cpp)
set_target_properties(terminal_app PROPERTIES AUTOMOC ON)
target_include_directories(terminal_app PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(terminal_app PUBLIC Qt6::Quick terminal_protocol2027
    terminal_state_management terminal_view_models terminal_transport_mqtt terminal_ui terminal_video)
qt_add_resources(terminal_app qml_resources PREFIX "/" BASE "${PROJECT_SOURCE_DIR}" FILES
    "${PROJECT_SOURCE_DIR}/config/run_profiles/simulation.example.json"
    "${PROJECT_SOURCE_DIR}/resources/maps/RMUC2027/battlefield.svg"
    "${PROJECT_SOURCE_DIR}/ui/App.qml"
    "${PROJECT_SOURCE_DIR}/ui/shell/AppShell.qml"
    "${PROJECT_SOURCE_DIR}/ui/shell/GlobalStatusBar.qml"
    "${PROJECT_SOURCE_DIR}/ui/shell/SettingsPage.qml"
    "${PROJECT_SOURCE_DIR}/ui/pages/operator/OperatorPage.qml"
    "${PROJECT_SOURCE_DIR}/ui/pages/operator/HeavyRobotPage.qml"
    "${PROJECT_SOURCE_DIR}/ui/pages/commander/CommanderPage.qml"
    "${PROJECT_SOURCE_DIR}/ui/components/VideoView.qml"
    "${PROJECT_SOURCE_DIR}/ui/components/MapView.qml"
    "${PROJECT_SOURCE_DIR}/ui/components/MapPanel.qml"
    "${PROJECT_SOURCE_DIR}/ui/components/RobotStatusCard.qml"
    "${PROJECT_SOURCE_DIR}/ui/components/AssemblyPanel.qml"
    "${PROJECT_SOURCE_DIR}/ui/components/SentryPanel.qml"
    "${PROJECT_SOURCE_DIR}/ui/components/DartPanel.qml"
    "${PROJECT_SOURCE_DIR}/ui/components/EventPanel.qml"
    "${PROJECT_SOURCE_DIR}/ui/components/CommandFeedbackPanel.qml"
    "${PROJECT_SOURCE_DIR}/ui/components/DataFreshnessBadge.qml"
)
qt_add_executable(RCS2027_Terminal main.cpp)
target_link_libraries(RCS2027_Terminal PRIVATE terminal_app)
if(BUILD_TESTING)
    add_test(NAME app_shell_startup COMMAND RCS2027_Terminal --smoke-test)
    set_tests_properties(app_shell_startup PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
