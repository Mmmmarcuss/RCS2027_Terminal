# 裁判系统模拟器

## 启动

1. 先退出旧的 RobotStatusSimulator，避免两个数据源交替覆盖。可以保留正在运行的 Mosquitto。
2. 双击本目录 StartSimulator.cmd，或在 Qt Creator 选择 RefereeSimulator。脚本默认使用本机 Qt 6.12.1 和 build/qt-debug。构建需要 Qt Widgets、MQTT、Protobuf。
3. 点击「连接本机」。默认使用 127.0.0.1 端口 18883。端口空闲时尝试启动 Program Files 下的 Mosquitto。关闭窗口只会关闭由本窗口启动的 Broker。点击「断开连接」可单独断开模拟器。
4. 运行 RCS2027_Terminal，参数填 --simulate。点击模拟器「开始发包」。所有 Topic 带 rcs2027/simulation/ 前缀。自选端口时客户端需使用 --config 指定相同端口的模拟配置。

## 地图联调

勾选「地图联调」并开始发包，每秒发送移动定位和 8 组模拟雷达数据，每 4 秒发送哨兵路径。手动编辑的 X、Y 和朝向不会被该演示覆盖。关闭联调后恢复原有定位样本，雷达和路径会依次过期。

勾选「模拟指令反馈」，客户端按 M 后选点并发送标记。模拟器收到 MapClickCmd 后回发 MapClickInfo。关闭反馈时只能看到上行记录。模拟回传只用于核对收发，不代表机器人已经执行指令。

联调默认绑定红方 3 号。用蓝方配置时，同时把模拟器 RobotPosition 的 robotId 和终端 boundRobotId 改成 103，重新运行终端。单纯切换显示视角不需要改编号。

## 操作和验收

- 快速调整直接更新内存中的场景。开启周期发送后，客户端血量应跟随变化。倒计时独立启停，到零后暂停。自动移动按圆形轨迹覆盖 X 和 Y。
- 右侧编辑区是快照。先「读取当前值」，用 Protobuf JSON 修改，点击「应用编辑」替换该消息的整个样本。bytes 用 Base64，uint64 用十进制字符串。切换 Topic 会舍弃未应用的编辑。单发使用已应用的值。
- 保存场景包含 23 个下行样本，不保存端口、反馈开关及发包状态。加载成功后暂停发包，加载失败保留原场景。场景文件限制 1 MiB。
- 周期目标为动态状态 10 Hz、比赛状态 5 Hz、自定义字节 50 Hz、其他定频组 1 Hz。实际频率受系统调度影响。Buff 需勾选持续增益。Event、PenaltyInfo、RobotPathPlanInfo、MapClickInfo、RadarInfoToClient、SentryCtrlResult 可手动单发。
- 开始发包后勾选「模拟指令反馈」，客户端发送 CommonCommand 并填写 {"cmd_type":1,"param":10}。默认弹量应从 120 增至 130。关闭反馈后仍能查看上行日志。
- 地图、性能、哨兵、飞镖、装配、能量机关和部分通用指令有简化反馈。键鼠和自定义控制只记录。反馈不校验比赛资格、经济、命中、装配过程或执行时序。哨兵结果固定模拟成功。雷达沿用项目暂定格式。
- 暂停发包后，客户端连接保持，默认约 5 秒后动态字段过期。此时单发损坏包应无法恢复有效状态。再单发正常动态状态验证恢复。
- 自动测试用 ctest --preset qt-debug。referee_scenarios 检查场景回读及无效输入，referee_loopback 用临时端口验证真实 MQTT 补弹回路。旧命令行程序继续用于 simulation_window。

## UDP 图传模拟器

`referee_system` 保留 MQTT 工具，`video_stream` 独立发送视频，无需启动 Broker。
在项目根目录、Qt 和 FFmpeg 的 bin 已加入 PATH 时，先启动终端，再运行发送端。

```powershell
Start-Process .\build\qt-debug\app\RCS2027_Terminal.exe -ArgumentList '--video-udp'
.\build\qt-debug\simulator\VideoStreamSimulator.exe ..\TestData\Video\test.h265
```

仅支持裸 HEVC 文件，按 60 FPS 向 127.0.0.1 的 UDP 3334 端口发送一次。
接收端监听所有 IPv4 接口，测试时保持单一发送源。默认组帧上限 4 MiB，等待 50 ms。
