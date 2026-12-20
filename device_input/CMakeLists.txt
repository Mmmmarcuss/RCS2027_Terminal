# 文件功用：建立未来控制器设备接入的独立构建目标。
# 开发说明：当前只编译占位文件；负责人实现时按实际需要添加PRIVATE依赖，禁止根目标统一暴露所有SDK。
add_library(terminal_device_input STATIC
    src/InputDeviceRegistry.cpp
    src/DisabledInputAdapter.cpp
    src/RecordedDeviceInputAdapter.cpp
    src/UsbSerialDeviceInputAdapter.cpp
)
target_link_libraries(terminal_device_input PUBLIC terminal::contracts)
target_include_directories(terminal_device_input PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
