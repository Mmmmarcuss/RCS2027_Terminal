# RCS2027 Terminal

第二阶段已实现 RobotDynamicStatus 的 13 个字段。默认离线，模拟模式只读展示绑定机器人的 12 项业务数据及各自的有效性，保留位只在协议和状态层保存。正式比赛端点、其他消息、指令发送和视频留待后续开发。

## 本机快速运行

在项目根目录打开 PowerShell。以下路径对应本机的 Qt 6.12.1 MSVC Debug 构建。第一条命令仅修改当前终端的环境。

```powershell
$env:Path = "D:\Qt\6.12.1\msvc2022_64\bin;" + $env:Path
$broker = Start-Process -FilePath 'C:\Program Files\mosquitto\mosquitto.exe' -ArgumentList '-p','18883' -WindowStyle Hidden -PassThru
Start-Sleep -Milliseconds 500
$simulator = Start-Process -FilePath '.\build\qt-debug\simulator\RobotStatusSimulator.exe' -WindowStyle Hidden -PassThru
Start-Process -FilePath '.\build\qt-debug\app\RCS2027_Terminal.exe' -ArgumentList '--simulate'
```

已有本机 Broker 监听 18883 时跳过启动 Broker 的命令。模拟器每秒发一次，血量循环 90、90、60、30、0。第 2、3 包只发送血量，其他包携带全部字段。停止模拟器后各项应保留各自最近的值，约 5 秒后显示“已过期”。停止测试时在同一个 PowerShell 中只关闭本次启动的进程。

```powershell
if ($simulator -and !$simulator.HasExited) { $simulator.Kill() }
if ($broker -and !$broker.HasExited) { $broker.Kill() }
```

Qt Creator 打开根 CMakeLists.txt，选择客户端目标并在运行参数中填 `--simulate`。也可单独运行 RobotStatusSimulator 目标。客户端会在断线后约 2 秒重试并重新订阅，Broker 重启后需再次启动模拟器。

## 配置和数据边界

- 无参数时离线。用 `--simulate` 加载打包的 [模拟配置](config/run_profiles/simulation.example.json)，或用 `--config 文件路径` 加载同格式本地文件。自定义配置建议放在 config/local 下。
- 仅允许 simulation 和 127.0.0.1。调整端口时同步修改 Broker 端口、模拟器第一个位置参数和客户端配置。每个并发客户端使用不同 clientId。
- `boundRobotId` 指定本次会话的数据归属，默认 3。消息体不携带机器人编号。当前单个模拟 Topic 只代表一台机器人。
- `robotFieldTimeoutMs` 是本机演示的公共阈值（兼容旧键 `healthTimeoutMs`）。每项从自身最近有效接收时间开始计时，互不续期，状态检查间隔 100 毫秒。未收到、有效、已过期分别显示。重复值续期，0 和 false 均有效，缺失字段、损坏包和保留消息不续期。
- 专用 Topic 为 `rcs2027/simulation/RobotDynamicStatus`，QoS 0。正式映射待核对。客户端的 publish 与 encode 当前返回 Unsupported。

## 技术选型

- C++17、Qt6、Qt Quick/QML、CMake。
- 官方通信：MQTT、Protobuf；优先采用Qt MQTT与Qt Protobuf。
- 视频：UDP、FFmpeg；显示通过独立VideoPresenter适配。
- 多终端：预留TCP与队内自定义数据协议。
- 记录：文件日志与SQLite。
- 当前GUI构建最低Qt6.8，建议使用已验证的Qt6.12.x MSVC环境；不构建GUI时contracts只需要C++17工具链。

## 项目架构

```text
MQTT传输 → 官方协议解析 → 分域状态管理 → 展示模型 → QML页面
页面/控制器 → 类型化操作 → 检查与调度 → 官方编码 → MQTT
UDP视频 → 重组 → FFmpeg解码 → 最新帧 → 视频呈现
```

| 目录 | 职责 |
|---|---|
| contracts | 公共值类型、抽象接口、身份与错误结果 |
| protocol2027、transport/mqtt | 官方协议编解码与传输 |
| state_management、command_workflows | 状态管理、业务用例和命令调度 |
| video、view_models、ui | 视频处理、展示适配和界面 |
| terminal_sync、device_input、robot_custom_data | 多终端、外设和车端自定义协议 |
| audio_announcements、recording | 事件播报、日志和记录 |
| app | 唯一组装、配置与启停入口 |
| simulator、test_support、tests | 独立对端、替身与验证 |

## 开发约定

1. 公共契约在contracts/include/terminal，只有C++17依赖，不放Qt对象、生成Protobuf类型或FFmpeg指针。
2. 对外接口与线程、生命周期的完整说明见docs/module_interface_rules.md。跨模块只通过明确接口交接，不直接修改其他模块内部状态。
3. optional缺失不更新该字段；0和false是有效值。未知状态不伪装成默认有效数值。
4. 每个状态有唯一写入者，保留机器人身份、来源、会话和有效时间；不同主机的本地单调时钟不能直接比较。
5. 页面只提交类型化意图。网络发布和Broker确认不代表机器人已执行；未知结果必须明确表示。
6. 视频、赛事状态、事件和命令采用各自有界缓冲策略；GUI线程不做同步网络等待、解码或磁盘写入。
7. 输入设备在线不代表实车使能；控制器接入、运动目标与车端反馈分别处理，重连不自动补发旧控制目标。
8. 正式与模拟配置分离；客户端默认离线，显式启用的模拟配置仅允许本机通信，fake只用于测试和演示。
9. 改动接口要同步更新契约文档、测试和使用方；contracts当前版本为1，跨终端线格式尚未冻结。
10. 只有RobotDynamicStatus的13字段已形成完整动态数据契约和schema子集；其他消息需要后续核对扩展。manifest列出消息名称不代表已实现。

## 构建与测试

在 VS 2022 x64 开发环境中准备 CMake、Ninja 和 Qt 对应的 bin 路径。Qt 版本需包含 MQTT、Protobuf 和 Quick。项目根目录执行以下命令，路径可按本机安装位置调整。

```powershell
cmake --preset qt-debug -DCMAKE_PREFIX_PATH=D:/Qt/6.12.1/msvc2022_64 -DProtobuf_PROTOC_EXECUTABLE=D:/Tools/protobuf/bin/protoc.exe
cmake --build --preset qt-debug
ctest --preset qt-debug
```

无 Qt 时使用下列命令验证公共契约与状态管理。

```powershell
cmake --preset contracts-debug
cmake --build --preset contracts-debug
ctest --preset contracts-debug
```

Qt 构建包含离线启动、拒绝比赛配置、契约、状态及协议测试。CMake 检测到 Mosquitto 时另启用 simulation_window，它通过临时端口运行独立 Broker、模拟器与离屏窗口，直接检查标签值和断线恢复。可用 `-DMOSQUITTO_EXECUTABLE=完整路径` 指定安装位置。

## 开发入口

- [阶段目标](ToDoList.md) · [分工与验收](docs/module_tasks.md)
- [公共类型与接口逐项说明](docs/contracts_guide.md) · [模块接口与运行规则](docs/module_interface_rules.md) · [命名约定](docs/naming_rules.md)
- 参考复旦 [系统架构](https://github.com/ClearWei/RM26_Client/blob/main/docs/architecture/overview.md) 与 [数据流](https://github.com/ClearWei/RM26_Client/blob/main/docs/architecture/data-flow.md)。模拟器和客户端只共享协议定义与 Topic 注册，状态层独立于 Qt，QML 通过展示模型取值。
