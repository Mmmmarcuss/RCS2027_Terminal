# 05.1 MQTT 消息与业务状态分类

覆盖项目注册的 23 类下行和 9 类上行。先按业务找消息，再查字段编号和处理方式。UDP 视频单独处理。

**依据与边界**　消息名及字段来自 [项目 Proto](../protocol2027/proto/robomaster2027.proto)，方向与章节来自 [主题清单](../protocol2027/manifest/mqtt_topics.json)。频率和页码沿用项目外的《2027自定义终端_02-03-04通信开发说明书》对 2027 V1.0.0 表 2-1 和第 2 章的整理。本文未重新核验官方 PDF。字段分组、归属、有效期和使用方均为开发建议，部分模块仍为占位。

## 先确定更新规则

| 数据 | 保存、更新与失效 |
|---|---|
| 周期状态 | 本局内保留最新有效值。沿用 FieldState 和 DataExpiryPolicy，以单调时钟记录最后有效接收时间。初始建议连续 3 个周期未更新即标过期，10 Hz 为 300 ms，1 Hz 为 3 s。实测后调整。 |
| 字段缺失 | optional 缺失时保留旧值及原时间，显式 0 或 false 正常覆盖。首次缺失显示未知。非法值不刷新有效期。 |
| 列表 | repeated 在解析后无法区分缺失与空列表。依据各消息的完整快照或增量语义更新，未确认前避免用空列表清空已有数据。 |
| 事件与临时标记 | 事件保留本局有界历史，标记单独设置显示期限。触发式消息不按周期判掉线。 |
| 指令 | 只保存待处理操作与必要结果。MQTT 发布成功仅说明传输进度。重连后取消过期待处理项，禁止自动重放操作。 |
| 身份与会话 | 无编号消息仅使用已确认的当前机器人绑定，无可靠身份时暂不写入机器人表。换局清理本局累计值和事件，换连接隔离旧会话，过期数据收到新有效值后恢复。 |

## 消息索引

T 为终端，S 为服务器，R 为机器人。前八组为终端接收，第九组为终端发送。主责模块维护唯一业务数据，其他模块通过只读快照或事件通知使用。

| 消息 | 主责模块 | 方向 | 频率或触发条件 | 协议章节与页码 |
|---|---|---|---|---|
| [KeyboardMouseControl](#msg1) | device_input | T→图传→R | 75 Hz | 2.2.1 p.50–52 |
| [CustomControl](#msg2) | robot_custom_data | T→图传→R | 75 Hz | 2.2.2 p.52 |
| [GameStatus](#msg3) | MatchStateStore | S→T | 5 Hz | 2.2.3 p.52–54 |
| [GlobalUnitStatus](#msg4) | BattlefieldStateStore | S→T | 1 Hz | 2.2.4 p.54–55 |
| [GlobalLogisticsStatus](#msg5) | LogisticsStateStore | S→T | 1 Hz | 2.2.5 p.55–56 |
| [GlobalSpecialMechanism](#msg6) | BattlefieldStateStore | S→T | 1 Hz | 2.2.6 p.56 |
| [Event](#msg7) | TerminalEventStore | S→T | 触发式 | 2.2.7 p.57–58 |
| [RobotInjuryStat](#msg8) | RobotStateStore | S→T | 1 Hz | 2.2.8 p.58 |
| [RobotRespawnStatus](#msg9) | RobotStateStore | S→T | 1 Hz | 2.2.9 p.59 |
| [RobotStaticStatus](#msg10) | RobotStateStore | S→T | 1 Hz | 2.2.10 p.59–61 |
| [RobotDynamicStatus](#msg11) | RobotStateStore | S→T | 10 Hz | 2.2.11 p.61–62 |
| [RobotModuleStatus](#msg12) | RobotStateStore | S→T | 1 Hz | 2.2.12 p.62–63 |
| [RobotPosition](#msg13) | BattlefieldStateStore | S→T | 1 Hz | 2.2.13 p.63 |
| [Buff](#msg14) | RobotStateStore | S→T | 获得时触发，此后 1 Hz 直到失去 | 2.2.14 p.63–64 |
| [PenaltyInfo](#msg15) | TerminalEventStore | S→T | 触发式 | 2.2.15 p.64–65 |
| [RobotPathPlanInfo](#msg16) | BattlefieldStateStore | S→T | 触发式 | 2.2.16 p.65 |
| [MapClickInfo](#msg17) | TerminalEventStore | S→T | 触发；限制见 1.3.1 | 2.2.17 p.65–66 |
| [MapClickCmd](#msg18) | CommandService | T→S | 触发；限制见 1.3.1 | 2.2.18 p.66–67 |
| [RadarInfoToClient](#msg19) | BattlefieldStateStore | S→T | 触发式 | 2.2.19 p.67–68 |
| [CustomByteBlock](#msg20) | robot_custom_data | R→图传→T | 50 Hz | 2.2.20 p.68 |
| [AssemblyCommand](#msg21) | CommandService | T→S | 触发，最高 10 Hz | 2.2.21 p.68 |
| [TechCoreMotionStateSync](#msg22) | HeavyRobotStateStore | S→T | 1 Hz | 2.2.22 p.69 |
| [RobotPerformanceSelectionCommand](#msg23) | CommandService | T→S | 触发，最高 10 Hz | 2.2.23 p.69–70 |
| [RobotPerformanceSelectionSync](#msg24) | RobotStateStore | S→T | 1 Hz | 2.2.24 p.70 |
| [CommonCommand](#msg25) | CommandService | T→S | 触发，最高 10 Hz | 2.2.25 p.70–71 |
| [RuneActivateCommand](#msg26) | CommandService | T→S | 触发，最高 10 Hz | 2.2.26 p.71 |
| [RuneStatusSync](#msg27) | BattlefieldStateStore | S→T | 1 Hz | 2.2.27 p.71–72 |
| [SentryStatusSync](#msg28) | RobotStateStore | S→T | 1 Hz | 2.2.28 p.72 |
| [DartCommand](#msg29) | CommandService | T→S | 触发，最高 10 Hz | 2.2.29 p.72–73 |
| [DartSelectTargetStatusSync](#msg30) | BattlefieldStateStore | S→T | 1 Hz | 2.2.30 p.73 |
| [SentryCtrlCommand](#msg31) | CommandService | T→S | 触发，最高 10 Hz | 2.2.31 p.73–74 |
| [SentryCtrlResult](#msg32) | CommandService | S→T | 触发式 | 2.2.32 p.74 |

下表中 [] 表示 repeated，其余为项目声明的 optional。编号是 Protobuf 字段号，不是字节偏移。

## 1 比赛

<a id="msg3"></a>

### GameStatus

**MatchStateStore** · 用于比赛栏、指挥页。按比赛和局次保存。阶段切换时重置计时基准，暂停时停止本地推算。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 局次与比分 | 1 `current_round` uint32<br>2 `total_rounds` uint32<br>3 `red_score` uint32<br>4 `blue_score` uint32 |
| 阶段与计时 | 5 `current_stage` uint32<br>6 `stage_countdown_sec` int32<br>7 `stage_elapsed_sec` int32<br>8 `is_paused` bool |
| 结果与结束原因 | 9 `game_result` uint32<br>10 `end_reason` uint32 |

## 2 战场

<a id="msg4"></a>

### GlobalUnitStatus

**BattlefieldStateStore** · 用于全局面板、地图。按局保存。红蓝与敌我分别映射，数组按协议槽位读取，不能覆盖本机高频血量。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 己方基地 | 1 `base_health` uint32<br>2 `base_status` uint32<br>3 `base_shield` uint32 |
| 红方前哨 | 4 `outpost_R_health` uint32<br>5 `outpost_R_status` uint32 |
| 对方基地 | 6 `enemy_base_health` uint32<br>7 `enemy_base_status` uint32<br>8 `enemy_base_shield` uint32 |
| 蓝方前哨 | 9 `outpost_B_health` uint32<br>10 `outpost_B_status` uint32 |
| 全局血量和弹量 | 11 `robot_health` uint32[]<br>12 `robot_bullets` int32[] |
| 双方累计伤害与CP | 13 `total_damage_ally` uint32<br>14 `total_damage_enemy` uint32<br>15 `total_CP_ally` uint32<br>16 `total_CP_enemy` uint32 |

<a id="msg6"></a>

### GlobalSpecialMechanism

**BattlefieldStateStore** · 用于机制提示、地图。按相同下标配对，以机制编号索引。长度不匹配时拒绝整组并记录异常。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 机制编号与剩余时间 | 1 `mechanism_id` uint32[]<br>2 `mechanism_time_sec` int32[] |

<a id="msg13"></a>

### RobotPosition

**BattlefieldStateStore** · 用于地图、指挥页。按机器人保存位置和朝向，过期隐藏实时标记。坐标到屏幕的换算交给地图层。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 空间坐标 | 1 `x` float<br>2 `y` float<br>3 `z` float |
| 朝向 | 4 `yaw` float |
| 机器人编号 | 5 `robot_id` uint32 |

<a id="msg16"></a>

### RobotPathPlanInfo

**BattlefieldStateStore** · 按发送方保留最新路径。两轴各 49 项。消息面板保留原始偏移，地图按配置换算成米。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 意图与起点 | 1 `intention` uint32<br>2 `start_pos_x` uint32<br>3 `start_pos_y` uint32 |
| 路径偏移序列 | 4 `offset_x` int32[]<br>5 `offset_y` int32[] |
| 发送方 | 6 `sender_id` uint32 |

<a id="msg19"></a>

### RadarInfoToClient

**BattlefieldStateStore** · 仅模拟器约定 8 组 X、Y、标志三元组，定位离线时隐藏。正式包保留原始字节，核实外层格式前不生成目标坐标。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 雷达原始条目 | 1 `radar_single_robot_info` uint32[] |

<a id="msg27"></a>

### RuneStatusSync

**BattlefieldStateStore** · 用于机关面板。按本局机关保存，状态与统计分别展示。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 机关状态 | 1 `rune_status` uint32 |
| 激活臂与平均环数 | 2 `activated_arms` uint32<br>3 `average_rings` float |

<a id="msg30"></a>

### DartSelectTargetStatusSync

**BattlefieldStateStore** · 用于飞镖面板。保存同步状态。注意下行 open 是整数，上行是布尔值。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 目标 | 1 `target_id` uint32 |
| 开启状态 | 2 `open` uint32 |

## 3 后勤

<a id="msg5"></a>

### GlobalLogisticsStatus

**LogisticsStateStore** · 用于资源栏、补给页。按局和阵营保存。余额和累计获得量分别更新，指令发出后等待下行更新。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 当前与累计经济 | 1 `remaining_economy` uint32<br>2 `total_economy_obtained` uint64 |
| 科技与加密等级 | 3 `tech_level` uint32<br>4 `encryption_level` uint32 |

## 4 事件

<a id="msg7"></a>

### Event

**TerminalEventStore** · 用于提示、语音、复盘。按到达顺序追加，按事件类型解释参数。保留未知事件原文，相同类型可连续发生。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 事件类型与参数 | 1 `event_id` int32<br>2 `param` string |

<a id="msg15"></a>

### PenaltyInfo

**TerminalEventStore** · 用于处罚提示、复盘。追加本次处罚，累计次数取最新值。提示结束后保留本局记录。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 处罚类型与作用时间 | 1 `penalty_type` uint32<br>2 `penalty_effect_sec` uint32 |
| 累计次数 | 3 `total_penalty_num` uint32 |

<a id="msg17"></a>

### MapClickInfo

**SessionState / BattlefieldStateStore** · 事件记录保留收到的标记，地图只展示 5 秒。编号标记跟随有效定位，位置未知时只显示编号。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 接收范围与对象 | 1 `is_send_all` uint32<br>2 `robot_id` bytes |
| 模式及目标 | 3 `mode` uint32<br>4 `enemy_id` uint32 |
| 字符与类型 | 5 `ascii` uint32<br>6 `type` uint32 |
| 地图坐标 | 7 `map_x` float<br>8 `map_y` float |

## 5 机器人

<a id="msg8"></a>

### RobotInjuryStat

**RobotStateStore** · 用于受击统计、复盘。按机器人保存最近统计，禁止将每次收到的累计值再次相加。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 总伤害 | 1 `total_damage` uint32 |
| 各来源伤害 | 2 `collision_damage` uint32<br>3 `small_projectile_damage` uint32<br>4 `large_projectile_damage` uint32<br>5 `dart_splash_damage` uint32<br>6 `module_offline_damage` uint32<br>7 `offline_damage` uint32<br>8 `penalty_damage` uint32<br>9 `server_kill_damage` uint32 |
| 击杀者 | 10 `killer_id` uint32 |

<a id="msg9"></a>

### RobotRespawnStatus

**RobotStateStore** · 用于复活面板、指令校验。按机器人更新。过期时禁用依赖资格的操作，不能用余额推断允许复活。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 复活状态与进度 | 1 `is_pending_respawn` bool<br>2 `total_respawn_progress` uint32<br>3 `current_respawn_progress` uint32 |
| 免费资格 | 4 `can_free_respawn` bool |
| 付费成本与资格 | 5 `gold_cost_for_respawn` uint32<br>6 `can_pay_for_respawn` bool |

<a id="msg10"></a>

### RobotStaticStatus

**RobotStateStore** · 用于状态栏、配置页。先核对身份。与动态值按同一机器人合并。机器人连接状态和终端 MQTT 状态分别保存。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 连接与存活 | 1 `connection_state` uint32<br>2 `field_state` uint32<br>3 `alive_state` uint32 |
| 身份与类型 | 4 `robot_id` uint32<br>5 `robot_type` uint32 |
| 性能与等级 | 6 `performance_system_shooter` uint32<br>7 `performance_system_chassis` uint32<br>8 `level` uint32 |
| 血量热量及冷却 | 9 `max_health` uint32<br>10 `max_heat` uint32<br>11 `heat_cooldown_rate` float |
| 功率与能量上限 | 12 `max_power` uint32<br>13 `max_buffer_energy` uint32<br>14 `max_chassis_energy` uint32 |

<a id="msg11"></a>

### RobotDynamicStatus

**RobotStateStore** · 用于操作手状态栏、补给页。沿用现有逐字段合并。保留字段不参与业务计算。消息自身不含机器人编号。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 血量热量射速 | 1 `current_health` uint32<br>2 `current_heat` float<br>3 `last_projectile_fire_rate` float |
| 保留字段 | 4 `reserved` uint32 |
| 缓冲能量 | 5 `current_buffer_energy` uint32 |
| 经验与升级 | 6 `current_experience` uint32<br>7 `experience_for_upgrade` uint32 |
| 发射统计与余弹 | 8 `total_projectiles_fired` uint32<br>9 `remaining_ammo` uint32 |
| 脱战与倒计时 | 10 `is_out_of_combat` bool<br>11 `out_of_combat_countdown` uint32 |
| 远程补给资格 | 12 `can_remote_heal` bool<br>13 `can_remote_ammo` bool |

<a id="msg12"></a>

### RobotModuleStatus

**RobotStateStore** · 用于故障面板。按机器人和部件分别更新。图传部件状态不能代替 UDP 画面监测。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 电源定位与灯条 | 1 `power_manager` uint32<br>2 `rfid` uint32<br>3 `light_strip` uint32 |
| 发射机构 | 4 `small_shooter` uint32<br>5 `big_shooter` uint32 |
| 定位装甲与图传 | 6 `uwb` uint32<br>7 `armor` uint32<br>8 `video_transmission` uint32 |
| 电容主控与模块 | 9 `capacitor` uint32<br>10 `main_controller` uint32<br>11 `modular_42mm` uint32 |

<a id="msg14"></a>

### Buff

**RobotStateStore** · 用于增益栏、语音。按机器人和增益类型保存多个条目。剩余时间归零时结束，失联时标未知。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 机器人与增益类型 | 1 `robot_id` uint32<br>2 `buff_type` uint32 |
| 等级 | 3 `buff_level` int32 |
| 最大与剩余时间 | 4 `buff_max_time` uint32<br>5 `buff_left_time` uint32 |

<a id="msg24"></a>

### RobotPerformanceSelectionSync

**RobotStateStore** · 用于配置页。按机器人保存同步值，与静态性能字段分开，避免覆盖。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 发射底盘与哨兵选项 | 1 `shooter` uint32<br>2 `chassis` uint32<br>3 `sentry_control` uint32 |

<a id="msg28"></a>

### SentryStatusSync

**RobotStateStore** · 用于哨兵专页。按哨兵身份保存，过期后显示未知。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 姿态 | 1 `posture_id` uint32 |
| 弱化与供电 | 2 `is_weakened` bool<br>3 `is_powered` bool |

## 6 重装

<a id="msg22"></a>

### TechCoreMotionStateSync

**HeavyRobotStateStore** · 用于重装专页。按装配过程保存，切换步骤时重置步骤计时，过期停止推算。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 难度上限与基础状态 | 1 `maximum_difficulty_level` uint32<br>2 `basic_state` uint32 |
| 放入移动旋转 | 3 `putin_state` uint32<br>4 `move_state` uint32<br>5 `rotate_state` uint32 |
| 对方核心 | 6 `enemy_core_status` uint32 |
| 总计时与步骤计时 | 7 `remain_time_all` uint32<br>8 `remain_time_step` uint32 |

## 7 自定义数据

<a id="msg20"></a>

### CustomByteBlock

**robot_custom_data** · 用于队内功能。按会话和来源交给队内协议解析，载荷上限按现有索引取 300 字节。未定义内容仅作诊断。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 自定义载荷 | 1 `data` bytes |

## 8 指令结果

<a id="msg32"></a>

### SentryCtrlResult

**CommandService** · 用于哨兵反馈、事件记录。按会话和命令编号匹配待处理操作，迟到或无法匹配的结果仅记录。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 命令编号与结果码 | 1 `command_id` uint32<br>2 `result_code` uint32 |

## 9 上行

<a id="msg1"></a>

### KeyboardMouseControl

**device_input** · 用于键鼠控制。输入源启用时采样当前值，失焦清除按键，断线不回放。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 鼠标位移与滚轮 | 1 `mouse_x` int32<br>2 `mouse_y` int32<br>3 `mouse_z` int32 |
| 左右键 | 4 `left_button_down` bool<br>5 `right_button_down` bool |
| 键盘位图 | 6 `keyboard_value` uint32 |
| 中键 | 7 `mid_button_down` bool |

<a id="msg2"></a>

### CustomControl

**robot_custom_data** · 用于自定义控制。按队内格式构造，校验长度。CustomByteBlock 为独立反向通道。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 自定义载荷 | 1 `data` bytes |

<a id="msg18"></a>

### MapClickCmd

**MessagePanel / AppBootstrap / MqttTransport** · 地图页与调试面板共用标记校验与限频。MapClickInfo 用于展示收到的标记，不能当作逐条执行确认。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 接收范围与对象 | 1 `is_send_all` uint32<br>2 `robot_id` bytes |
| 模式及目标 | 3 `mode` uint32<br>4 `enemy_id` uint32 |
| 字符与类型 | 5 `ascii` uint32<br>6 `type` uint32 |
| 地图坐标 | 7 `map_x` float<br>8 `map_y` float |

<a id="msg21"></a>

### AssemblyCommand

**CommandService** · 用于重装装配。按操作校验难度，观察 TechCoreMotionStateSync 的步骤变化。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 装配操作与难度 | 1 `operation` uint32<br>2 `difficulty` uint32 |

<a id="msg23"></a>

### RobotPerformanceSelectionCommand

**CommandService** · 用于性能选择。暂存待选值，以下行 RobotPerformanceSelectionSync 展示当前选择。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 发射底盘与哨兵选项 | 1 `shooter` uint32<br>2 `chassis` uint32<br>3 `sentry_control` uint32 |

<a id="msg25"></a>

### CommonCommand

**CommandService** · 用于通用操作。按类型校验参数。补给观察余弹或血量，复活观察复活进度和存活状态。状态变化仅供核对。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 命令类型与参数 | 1 `cmd_type` uint32<br>2 `param` uint32 |

<a id="msg26"></a>

### RuneActivateCommand

**CommandService** · 用于能量机关操作。观察 RuneStatusSync，禁止直接改写激活状态。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 激活请求 | 1 `activate` uint32 |

<a id="msg29"></a>

### DartCommand

**CommandService** · 用于飞镖操作。分离目标、开启和确认操作。下行选靶状态不能证明已发射，断线不自动重发。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 目标 | 1 `target_id` uint32 |
| 开启请求 | 2 `open` bool |
| 发射确认 | 3 `launch_confirm` bool |

<a id="msg31"></a>

### SentryCtrlCommand

**CommandService** · 用于哨兵控制。同一会话内限制同编号并发，等待 SentryCtrlResult，超时显示结果未知。

| 字段用途 | 编号、原始字段名与类型 |
|---|---|
| 控制命令编号 | 1 `command_id` uint32 |

## 5.2 首轮验收

以同一机器人为例，先用 RobotStaticStatus 建立身份与血量上限，再用 RobotDynamicStatus 更新当前血量。GlobalUnitStatus 单独保留全局视角，RobotPosition 更新地图位置。四者按机器人编号关联，各自保留时间戳。

1. 模拟血量 100 → 缺失 → 0，预期依次显示 100、100、0，缺失不刷新时间。
2. 停止动态消息并继续发送位置，血量应过期，位置仍可更新。恢复动态消息后血量重新有效。
3. 更换机器人并注入旧会话消息，界面不得继承上一台机器人的血量。
4. 发出补弹指令后保持原余弹，收到有效下行时再更新。断线重连不得重复发送。
