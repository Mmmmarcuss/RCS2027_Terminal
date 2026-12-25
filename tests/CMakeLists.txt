# 文件功用：建立契约语义测试和逐头文件编译检查。
# 开发说明：后续模块测试分别放入对应目录，不依赖真实设备完成公共接口检查。
add_executable(contracts_test contracts/ContractSemanticsTest.cpp)
target_link_libraries(contracts_test PRIVATE terminal::contracts)
add_test(NAME contracts_semantics COMMAND contracts_test)
add_library(contracts_header_checks OBJECT
    contracts/standalone_header_tests/CheckIdentityTypes.cpp
    contracts/standalone_header_tests/CheckOperationResult.cpp
    contracts/standalone_header_tests/CheckFieldValidityTypes.cpp
    contracts/standalone_header_tests/CheckGeometryTypes.cpp
    contracts/standalone_header_tests/CheckArmFeedbackTypes.cpp
    contracts/standalone_header_tests/CheckStateTypes.cpp
    contracts/standalone_header_tests/CheckEventTypes.cpp
    contracts/standalone_header_tests/CheckCommandTypes.cpp
    contracts/standalone_header_tests/CheckMapTypes.cpp
    contracts/standalone_header_tests/CheckMqttTransportTypes.cpp
    contracts/standalone_header_tests/CheckVideoTypes.cpp
    contracts/standalone_header_tests/CheckDeviceInputTypes.cpp
    contracts/standalone_header_tests/CheckTerminalSyncTypes.cpp
    contracts/standalone_header_tests/CheckRecordingTypes.cpp
    contracts/standalone_header_tests/CheckAudioPlaybackTypes.cpp
    contracts/standalone_header_tests/CheckProtocolMessageTypes.cpp
    contracts/standalone_header_tests/CheckIMonotonicClock.cpp
    contracts/standalone_header_tests/CheckIMqttTransport.cpp
    contracts/standalone_header_tests/CheckIOfficialProtocolCodec.cpp
    contracts/standalone_header_tests/CheckIStateReader.cpp
    contracts/standalone_header_tests/CheckICommandService.cpp
    contracts/standalone_header_tests/CheckIVideoFrameSource.cpp
    contracts/standalone_header_tests/CheckIInputDeviceSource.cpp
    contracts/standalone_header_tests/CheckITerminalLink.cpp
    contracts/standalone_header_tests/CheckIRecorder.cpp
    contracts/standalone_header_tests/CheckIAudioPlayback.cpp
)
target_link_libraries(contracts_header_checks PRIVATE terminal::contracts)

add_executable(robot_state_test state_management/RobotStateStoreTest.cpp)
target_link_libraries(robot_state_test PRIVATE terminal_state_management)
add_test(NAME robot_state COMMAND robot_state_test)

if(RCS_BUILD_APP)
    add_executable(map_test map/MapTest.cpp)
    target_link_libraries(map_test PRIVATE terminal_app terminal_message_schema)
    add_test(NAME map_core COMMAND map_test)

    add_executable(session_state_test state_management/SessionStateTest.cpp)
    target_link_libraries(session_state_test PRIVATE Qt6::Core terminal_state_management terminal_message_schema)
    add_test(NAME session_state COMMAND session_state_test)
    add_executable(protocol_codec_test protocol/ProtocolCodecTest.cpp)
    target_link_libraries(protocol_codec_test PRIVATE terminal_protocol2027 Qt6::Core)
    add_test(NAME protocol_codec COMMAND protocol_codec_test)

    add_test(NAME reject_competition_profile COMMAND RCS2027_Terminal
        --config "${PROJECT_SOURCE_DIR}/config/run_profiles/competition.example.json")
    set_tests_properties(reject_competition_profile PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen" WILL_FAIL TRUE TIMEOUT 5)

    find_program(FFMPEG_EXECUTABLE ffmpeg HINTS "${FFMPEG_ROOT}/bin")
    if(FFMPEG_EXECUTABLE)
        add_executable(video_window_test integration/VideoWindowTest.cpp)
        target_link_libraries(video_window_test PRIVATE terminal_app)
        add_test(NAME video_window COMMAND video_window_test "${FFMPEG_EXECUTABLE}")
        set_tests_properties(video_window PROPERTIES TIMEOUT 30
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FORCE_STDERR_LOGGING=1")
    endif()

    find_program(MOSQUITTO_EXECUTABLE mosquitto HINTS "$ENV{ProgramFiles}/mosquitto")
    if(MOSQUITTO_EXECUTABLE)
        find_package(Qt6 REQUIRED COMPONENTS Network Test)
        add_executable(map_window_test integration/MapWindowTest.cpp)
        target_link_libraries(map_window_test PRIVATE terminal_app Qt6::Network Qt6::Test)
        add_dependencies(map_window_test RefereeSimulator)
        add_test(NAME map_window COMMAND map_window_test "${MOSQUITTO_EXECUTABLE}" $<TARGET_FILE:RefereeSimulator>)
        set_tests_properties(map_window PROPERTIES TIMEOUT 50
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_FORCE_STDERR_LOGGING=1")
        add_executable(simulation_window_test integration/SimulationWindowTest.cpp)
        target_link_libraries(simulation_window_test PRIVATE terminal_app Qt6::Network)
        add_dependencies(simulation_window_test RobotStatusSimulator)
        add_test(NAME simulation_window COMMAND simulation_window_test
            "${MOSQUITTO_EXECUTABLE}" $<TARGET_FILE:RobotStatusSimulator>)
        set_tests_properties(simulation_window PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1;QT_QUICK_CONTROLS_STYLE=Basic" TIMEOUT 60)
    else()
        message(STATUS "Mosquitto unavailable: skipping simulation_window integration test")
    endif()
endif()

if(RCS_BUILD_APP)
    add_executable(VideoUdpTest integration/VideoUdpTest.cpp)
    target_link_libraries(VideoUdpTest PRIVATE terminal_video)
    add_test(NAME video_fragments COMMAND VideoUdpTest)
endif()
