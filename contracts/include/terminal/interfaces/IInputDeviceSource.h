/**
 * 文件用途：规定未来控制器接入类怎样启动、停止、查询设备和交付输入。
 * 举个例子：例如USB串口适配器收到关节和按钮后，通过sampleReceived交出DeviceInputSample。
 * 谁来使用：输入处理模块使用这个接口，不必知道设备底层走串口还是其他有线接口。
 * 开发时注意：这里只有接口；设备读取、CRC检查等由适配器实现，关节映射和控制权交给业务模块。
 */
#pragma once
#include "../DeviceInputTypes.h"
#include <functional>

namespace terminal {
struct DeviceInputCallbacks {
    std::function<void(const InputDeviceInfo&)> deviceChanged;
    std::function<void(const DeviceInputSample&)> sampleReceived;
    std::function<void(const Error&)> errorOccurred;
};
class IInputDeviceSource {
public:
    virtual ~IInputDeviceSource() = default;
    virtual OperationStatus start() = 0;
    virtual void stop() = 0;
    virtual InputDeviceInfo deviceInfo() const = 0;
    virtual void setCallbacks(DeviceInputCallbacks callbacks) = 0;
};
}
