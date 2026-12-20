# 模块分发说明

按方案 C 推进。第一阶段完成本机血量通路，第二阶段已完成整组动态状态的本机联调，之后按业务组并行。下表列出每个模块的目标。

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

实现前阅读docs/module_interface_rules.md；公共头文件和接口由使用方共同评审，避免多人各自创建同名数据模型。

## 机器人动态状态的实际调用顺序

1. app/main.cpp 选择配置。AppConfigLoader::load 检查配置，AppBootstrap::start 注册展示对象、状态通知和网络回调。
2. simulator/src/main.cpp 用共享的 robomaster2027.proto 生成消息，发给本机 Broker。MqttTopicRegistry 提供模拟 Topic。
3. MqttTransport::subscribe 登记 Topic，start 建立连接。subscribeToTopic 收到数据后组装 ReceivedMqttMessage 并触发 messageReceived。
4. AppBootstrap::receiveMessage 调用 ProtocolCodec::decode。解析成功且至少有一个有效字段时，stateUpdates 中有一条 RobotDynamicUpdate。
5. RobotStateStore::applyDynamicUpdate 按编号合并本次提供的字段。定时器独立调用 expireFields 和 DataExpiryPolicy::hasExpired 检查过期。
6. StateReader::notifyStateChanged 将快照交给订阅者。RobotViewModel::updateFromSnapshot 更新属性，RobotStatusCard.qml 和 DataFreshnessBadge.qml 显示文字。
7. MQTT 连接状态独立经过 LinkStatusViewModel::updateLinkStatus，在 AppShell.qml 显示。已连接不保证已收到数据。

## 第二阶段验收与第三阶段分工

对照 2027 通信协议 V1.0.0 第 2.2.11 节（印刷页 61–62）。第 4 字段 reserved 只原样保存，模拟发送 0。其余 12 项展示原值，布尔值显示“是”或“否”。模拟 Topic 和超时取值均为工程测试设置。

- 固定字节验证所有字段编号、类型、最大 uint32、损坏包与非有限浮点数。单个无效浮点数不阻断同包的其他合法字段。
- 本机集成测试采用 1600 毫秒阈值，检查完整包后只刷新血量时热量独立过期，再由下一次完整包恢复。默认演示阈值为 5000 毫秒，连续两次部分包通常不会触发过期。
- 第三阶段已完成表 2-1 全部 Topic 的本机收发联调。各业务组后续完成字段合并、过期策略与专用页面。

- A 负责协议映射、字段合并、按字段过期和单元测试。缺失字段保留旧值，布尔 false 与数值 0 均需覆盖。
- B 负责模拟消息扩展、展示模型和页面。使用与 A 约定的 StateSnapshot 作为交接点，保留位不赋予业务含义。
- 双方共同检查公共接口。由一人合并 AppBootstrap 和构建文件，避免同时修改公共入口。新模块先验证独立输入输出，test_support 只供测试和演示。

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
