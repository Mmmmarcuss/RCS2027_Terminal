# RCS2027 Terminal

已接入 2027 V1.0.0 表 2-1 的 23 类下行和 9 类上行。第 06 阶段已完成地图本机联调。默认离线，现场兼容性待验证。

## 地图联调

1. 用 Qt Creator 构建 RefereeSimulator 和 RCS2027_Terminal。先关掉旧的 RobotStatusSimulator，避免两个模拟器同时发包。
2. 启动 [RefereeSimulator](simulator/README.md)，点击「连接本机」，勾选「地图联调」和「模拟指令反馈」，点击「开始发包」。
3. 给终端填写运行参数 `--simulate`。按 M 或点击「地图」展开 [2027 赛场底图](resources/maps/RMUC2027/battlefield.svg)，左键选点后点击「发送标记」。白色十字是草稿，金色菱形是收到的标记。右键拖动放大后的地图，点击百分比复位。
4. 端口和绑定编号分别见 [模拟配置](config/run_profiles/simulation.example.json)。地图角色在 `map.role` 中设置。正式配置默认 `observer`，只可查看。场地坐标、角度和路径增量的标定项见 [地图约定](docs/contracts_guide.md)。

## 本地视频预览

在项目根目录运行以下 PowerShell 命令。播放模式独立于 MQTT，优先按媒体时间戳播放，缺失时依次使用帧时长、流帧率和 30 FPS 兜底。结束时保留末帧。使用 `--video-udp` 另行接收 UDP 图传。替换为 `--check-video` 可只检查解码统计。

```powershell
$env:Path = "D:\Tools\ffmpeg\bin;D:\Qt\6.12.1\msvc2022_64\bin;" + $env:Path
.\build\qt-debug\app\RCS2027_Terminal.exe --play-video ..\TestData\Video\test.h265
```

左上角显示约一秒内的解码 FPS、窗口提交新画面的 FPS、平均解码耗时和累计超时丢帧。平均耗时仅包含 FFmpeg 送包和取帧。过期超过一帧时可跳过颜色转换，持续过载时每 100 ms 至少尝试更新一次。计数不包含界面合并的刷新。播放结束后保留最近统计值。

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
- 模拟模式仅允许 127.0.0.1。调整端口时同步修改 Broker 端口、模拟器第一个位置参数和客户端配置。每个并发客户端使用不同 clientId。
- `boundRobotId` 指定本次会话的数据归属，默认 3。RobotDynamicStatus 本身不携带机器人编号。
- `robotFieldTimeoutMs` 是本机演示的公共阈值（兼容旧键 `healthTimeoutMs`）。每项从自身最近有效接收时间开始计时，互不续期，状态检查间隔 100 毫秒。未收到、有效、已过期分别显示。重复值续期，0 和 false 均有效，缺失字段、损坏包和保留消息不续期。
- 模拟 Topic 带 rcs2027/simulation/ 前缀，现场使用[清单](protocol2027/manifest/mqtt_topics.json)中的原名。

## 收发联调

1. 打开“裁判系统消息”，左侧选择下行 Topic 查看时间和单包 JSON。bytes 显示为 Base64。模拟器每秒发送一组样本，触发消息也定期发送，不模拟真实业务结果。
2. 右侧按示例填写 JSON，bytes 输入十进制数组。CustomControl 至多 60 字节，地图 robot_id 固定 7 字节。模拟器可在终端运行查看收包日志。
3. 键鼠和自定义流按住发送固定参数，QoS 0，目标上限 75 Hz，实际频率受系统调度影响。尚未接入物理设备采样。其余指令单发，QoS 1。地图按配置限频，云台手至少间隔 0.5 秒，半自动操作手至少间隔 3 秒且仅发给本机。其他触发指令至少间隔 100 毫秒。
4. Broker 确认仅表示代理收包。哨兵执行反馈见 SentryCtrlResult，resultCode 为 0 表示成功。断线停止周期发送，不重放旧指令。
5. 第 2.2.19 节印刷页 67–68 的 RadarInfoToClient 示例缺少编号。模拟模式临时按 8 组坐标与标志解析。正式模式只显示原始 HEX，待官方更正或实机复核。

## 现场配置

复制[正式模板](config/run_profiles/competition.example.json)至 config/local，填写实际 boundRobotId 和同编号字符串 clientId，将 networkEnabled 设为 true。网卡地址设为 192.168.12.2，用 --config 指定文件。正式服务器限定 192.168.12.1 端口 3333。每次发送前核对参数并确认。键鼠来源必须在官方选手端和自定义终端中二选一。面板用于联调，未校验现场角色、经济余额或机器人使能条件。UDP 3334 视频独立处理。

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
10. 动态状态按字段合并，其余消息在面板显示最近一包，专用业务页面后续开发。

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

Qt 构建包含离线启动、拒绝未填写的比赛模板、契约、状态及协议测试。CMake 检测到 Mosquitto 时另启用 simulation_window，它通过临时端口运行独立 Broker、模拟器与离屏窗口，直接检查标签值和断线恢复。可用 `-DMOSQUITTO_EXECUTABLE=完整路径` 指定安装位置。

## 开发入口

- [阶段目标](ToDoList.md) · [单人计划与验收](docs/module_tasks.md)
- [公共类型与接口逐项说明](docs/contracts_guide.md) · [模块接口与运行规则](docs/module_interface_rules.md) · [命名约定](docs/naming_rules.md)
- 参考复旦 [系统架构](https://github.com/ClearWei/RM26_Client/blob/main/docs/architecture/overview.md) 与 [数据流](https://github.com/ClearWei/RM26_Client/blob/main/docs/architecture/data-flow.md)。模拟器和客户端只共享协议定义与 Topic 注册，状态层独立于 Qt，QML 通过展示模型取值。


# 测试
> 启动MQTT Broker
```
& "C:\Program Files\mosquitto\mosquitto.exe" -p 18883 -v
```

> 启动模拟数据源
```
cd E:\RM\CustomTerminal\RCS2027_Terminal
$env:Path = "D:\Qt\6.12.1\msvc2022_64\bin;" + $env:Path
$env:QT_FORCE_STDERR_LOGGING = "1"
.\build\qt-debug\simulator\RobotStatusSimulator.exe
```

> 启动客户端
```
cd E:\RM\CustomTerminal\RCS2027_Terminal
$env:Path = "D:\Qt\6.12.1\msvc2022_64\bin;" + $env:Path
.\build\qt-debug\app\RCS2027_Terminal.exe --simulate
```
