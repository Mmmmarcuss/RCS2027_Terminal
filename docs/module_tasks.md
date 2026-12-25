# 开发计划与验收

按功能逐项完成。每次先确定输入和预期结果，再实现、联调、运行回归测试并提交。优先复用 contracts 和现有模拟器。

| 阶段 | 目标 | 验收条件 |
|---|---|---|
| 01–03 已完成本机联调 | 框架、机器人动态状态、MQTT | 23 类下行和 9 类上行在本机走通，现场兼容性另验 |
| 03.5 已完成初版 | 独立裁判模拟器 | 场景保存恢复，模拟补弹 120 → 130，异常包不刷新状态 |
| 04 暂停 | 单路图传 | 完成下方七步，记录时延和丢帧情况 |
| 05 | 业务状态 | 依次接入比赛、机器人、全局战况、事件。每组验证缺失、零值、过期与恢复 |
| 06 本机联调完成 | 地图 | 双视角、定位、建筑状态、哨兵路线及手动标记回传通过。实机参数与正式雷达包待核实 |
| 07 | 操作手页面 | 视频、状态、地图同屏，连接异常可辨认 |
| 08 | 兵种功能 | 按实际需要逐项验证专属指令和反馈 |
| 09 | 稳定性 | 长时间运行、断流恢复、资源占用检查 |
| 10 | 实机与部署 | 目标机独立启动，逐项核验官方链路，重点复核雷达格式 |

## 第五阶段 · 公共状态管理

- [x] 5.1 [消息与字段分类](message_classification.md)
- [x] 5.2 本机联调。AppBootstrap 通过 Qt 排队调用解码，StateUpdateDispatcher 在主线程按会话及绑定编号检查更新。支持机器人动态、比赛和位置三个已有更新类型。其他业务消息按后续阶段逐组接入。
- [x] 5.3 GameStatus 十字段与比赛栏已完成本机测试。直接显示服务器下发的阶段时间，切换阶段清理旧计时和结算，局次改变时清理比赛、机器人动态及位置快照。只按本机接收时间过滤已排队的旧局消息。
- 5.4～5.10 本地联调入口为“战场”。SessionState 提供按主题的有效字段、血量合并、后勤、装配、事件及复活资格查询。属性参考见规则表 5-15～5-18。血量比例统一，不画上限槽。
- 5.11 模拟器设置 RobotRespawnStatus 的 isPendingRespawn=true，设置当前值、总值及资格，取消比赛暂停并开启指令回馈。读条完成后等待人工确认。敌方预计读条仅在比赛中观察到正血量变零时计算，假设零次购买、无加速，不能作为存活依据。
- 5.12 实机联调待办见外部开发进度表 T01～T20。

| 更新类型 | 延迟 | 过期 | 失效 |
|---|---:|---:|---:|
| 机器人动态（比赛示例） | 300 ms | 500 ms | 1000 ms |
| 机器人动态（模拟示例） | 3000 ms | 5000 ms | 10000 ms |
| 比赛 | 600 ms | 1000 ms | 2000 ms |
| 位置 | 3000 ms | 5000 ms | 10000 ms |

这些阈值是工程初值。机器人阈值按 robotFieldTimeoutMs 的 0.6、1、2 倍计算。每 50 ms 检查一次，断线立即失效并保留最后值。仅 Fresh 可作为操作资格依据。身份来自启动配置的 boundRobotId，尚未与实机静态身份交叉核验。

StateReader 的版本号表示可见变化，同值续期只更新时间。subscribeChanges 可按类别订阅，位置批量过期时无单一编号。AppBootstrap::topicStatistics() 按实际 Topic 提供累计收包、解析、字段异常、应用、拒绝、排队和最近一秒收包数。未产生 StateUpdate 的消息只计解析，不计应用。仅在主线程读取这些接口。

## 第四阶段

- [ ] 4.1 在 MSVC x64 下链接 FFmpeg，验证能找到 HEVC 解码器。
- [ ] 4.2 本地 H.265 文件解码，检查分辨率和帧数。
- [ ] 4.3 在 Qt Quick 连续显示视频，检查颜色和画面比例。
- [ ] 4.4 用本机发送端重现官方 UDP 分片格式。
- [ ] 4.5 重组后对照原帧字节，验证乱序、重复和缺片超时。
- [ ] 4.6 接入终端，确认视频与 MQTT 同时工作。
- [ ] 4.7 测试丢包、断流和恢复，记录端到端延迟及内存变化。

## 模块索引

| 工作包 | 目录 | 首轮交付 |
|---|---|---|
| 协议与MQTT | protocol2027、transport/mqtt | ReceivedMqttMessage/Update转换、连接与异步观察 |
| 状态与业务 | state_management、command_workflows | 字段独立有效性、只读快照、命令检查与结果 |
| 视频 | video | 有界重组、解码、不可变帧、阶段健康 |
| 展示与界面 | view_models、ui | 假状态、假帧下的独立页面 |
| 多终端 | terminal_sync | 版本、来源、会话、快照与恢复，先只读共享 |
| 控制器协作 | device_input、robot_custom_data | 输入与反馈契约评审，先验证无设备与模拟反馈 |
| 音频与记录 | audio_announcements、recording | 有界调度、去重过期、后台记录 |
| 联调工具 | simulator、test_support、tests | 同schema独立对端与异常场景 |

实现前阅读 [模块接口约定](module_interface_rules.md)。多终端、外设、语音和记录留到单终端核心功能稳定后再做。

## 机器人动态状态的实际调用顺序

1. app/main.cpp 选择配置。AppConfigLoader::load 检查配置，AppBootstrap::start 注册展示对象、状态通知和网络回调。
2. simulator/src/main.cpp 用共享的 robomaster2027.proto 生成消息，发给本机 Broker。MqttTopicRegistry 提供模拟 Topic。
3. MqttTransport::subscribe 登记 Topic，start 建立连接。subscribeToTopic 收到数据后组装 ReceivedMqttMessage 并触发 messageReceived。
4. AppBootstrap::receiveMessage 调用 ProtocolCodec::decode。解析成功且至少有一个有效字段时，stateUpdates 中有一条 RobotDynamicUpdate。
5. RobotStateStore::applyDynamicUpdate 按编号合并本次提供的字段。定时器独立调用 expireFields 和 DataExpiryPolicy::hasExpired 检查过期。
6. StateReader::notifyStateChanged 将快照交给订阅者。RobotViewModel::updateFromSnapshot 更新属性，RobotStatusCard.qml 和 DataFreshnessBadge.qml 显示文字。
7. MQTT 连接状态独立经过 LinkStatusViewModel::updateLinkStatus，在 AppShell.qml 显示。已连接不保证已收到数据。

## 状态与通信验收

对照 2027 通信协议 V1.0.0 第 2.2.11 节（印刷页 61–62）。第 4 字段 reserved 只原样保存，模拟发送 0。其余 12 项展示原值，布尔值显示“是”或“否”。模拟 Topic 和超时取值均为工程测试设置。

- 固定字节验证所有字段编号、类型、最大 uint32、损坏包与非有限浮点数。单个无效浮点数不阻断同包的其他合法字段。
- 本机集成测试采用 1600 毫秒阈值，检查完整包后只刷新血量时热量独立过期，再由下一次完整包恢复。默认演示阈值为 5000 毫秒，连续两次部分包通常不会触发过期。
- 第三阶段已完成表 2-1 全部 Topic 的本机收发联调。各业务组后续完成字段合并、过期策略与专用页面。

- 使用 [模拟器](../simulator/README.md) 联调，每组沿协议、状态、展示模型、页面逐层检查。

## 第 06 阶段地图验收

- `map_core` 验证大小地图坐标往返，含红蓝翻转、留白、缩放限制和配置。检查无效包、过期、换局、标记权限及正式雷达原包留存。
- `map_window` 在临时本机端口启动 Mosquitto、RefereeSimulator 和终端。实测鼠标选点、拖动缩放、编号标记、模拟回传和断线清理。
- 现场核对 RobotPosition 的单位、测速方向、标记坐标、路径增量、角色权限及 RadarInfoToClient 外层格式。按 [标定约定](contracts_guide.md) 调整。

## 后续完整集成检查

- [ ] 模块独立构建与demo。
- [x] RobotDynamicStatus 缺失/0/false 和字段独立有效性。
- [ ] 错误、过期、旧会话与来源冲突。
- [ ] 断连恢复不重放旧命令。
- [ ] 发送与执行证据区分。
- [ ] 视频阶段观测、有界内存和退出清理。
- [ ] 控制器无设备/未使能时禁止动作。
- [ ] 日志故障不阻塞实时路径。
- [ ] 实际赛事服务器、图传及目标机验证。
