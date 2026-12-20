# 公共接口与必要语义

## 适用范围

contracts为内部C++17契约，不是官方线格式；命名空间terminal，当前ContractVersion=1。官方32类消息只在manifest登记，schema与完整动态契约目前覆盖RobotDynamicStatus。Match/Position/Engineer类型为首轮接口范围，扩展前必须核对官方或队内定义。

## 身份、存在性与时间

- RobotId=0在内部表示未绑定，不能当作真实会话身份；广播操作另有明确范围字段，不从RobotId=0推导。
- 默认运行模式为Simulation；端点host和port默认空/0，必须显式配置。正式Client ID和机器人身份在会话建立前核验。
- Update的optional为空表示未提供；0与false是有效值。列表optional为空与明确提供空列表不同，逐消息定义替换/增量语义。
- FieldState初始value为空、freshness=Unknown，无有效接收时间。数据过期保留旧值但标记Stale；链路恢复不自动把旧字段改为Fresh。
- DataSourceInfo.receivedAt只属于clockDomainId对应本机时钟；sourceUtcMilliseconds可选，不假定已同步。来源不能仅靠接收先后决定优先级。
- 会话sessionGeneration变化后旧回调/旧输入不能写回新会话；sequenceNumber只有原协议或接入层真实提供时填写，不伪造官方序列号。

## 公共调用约定

- 除IVideoFrameSource的latestFrame/status需允许跨线程读取安全快照外，各端口默认在实现的单一owner线程调用；需要跨线程调用时必须经适配器排队投递。
- OperationResult成功只说明本地校验/接收/排队成功。start不保证网络已连接；publish不保证Broker确认；submit不保证执行。异步状态经回调或订阅提供。
- 回调在owner线程串行触发，参数const引用只在回调期间有效，需要保留时复制值。不得在持内部锁时调用外部回调，不得同步递归进入修改接口。
- setCallbacks/setObserver替换先前回调；由创建者在启动前设置。多订阅接口返回非0 SubscriptionId，owner线程unsubscribe返回后不再开始该订阅的新回调。
- setCallbacks({})/setObserver({})用于卸载观察者；卸载返回后不开始旧观察者的新回调。已交给其他线程的任务必须借助会话代次或弱所有权自行失效。
- IMqttTransport、IInputDeviceSource、ITerminalLink的stop必须幂等，停止新数据交付和清理待发队列。若底层异步关闭，适配层需在owner线程完成关闭并串行报告终止状态，再销毁对象；接口本身不能在GUI线程阻塞等待网络。
- IRecorder退出先撤销生产者、请求后台flush并观察status，完成后销毁；IAudioPlayback先停止请求并卸载观察者；IVideoFrameSource生产者停止并卸载回调后再销毁。
- QObject实现不可直接在错误线程析构；组装层先停止生产、撤销订阅/回调，再结束工作线程并销毁依赖。
- 没有业务实现必须返回Unsupported或NotImplemented，不能默认返回success。未完成的占位类目前只有前向声明，不能实例化。

## 端口说明

| 端口 | 输入与输出 | 所有者/规则 |
|---|---|---|
| IMonotonicClock | now返回MonotonicTimePoint | 纯读取，必须无异常；测试时使用可控时钟 |
| IMqttTransport | 端点、订阅、发布请求；原始消息与链路/投递观察 | I/O线程；维护sessionGeneration；停止后不能补发旧控制请求 |
| IOfficialProtocolCodec | ReceivedMqttMessage→DecodedMessageContents；CommandIntent→EncodedMqttCommand | 纯转换，不碰Socket/UI；实例可不支持并发调用 |
| IStateReader | 一致快照与变更订阅 | 状态owner线程；snapshot的stateRevision描述同一次一致视图 |
| ICommandService | 意图提交/取消与结果订阅 | 业务owner线程；cancel只取消尚可取消的本地工作，不保证撤销已执行动作 |
| IVideoFrameSource | 最新共享只读帧、视频健康和帧通知 | 读取可跨线程；通知只提示取最新帧，避免逐帧排队 |
| IInputDeviceSource | 设备信息和采样回调 | 设备I/O线程；输入使能请求与车端确认分离 |
| ITerminalLink | TeamTerminal信封的收发和状态 | TeamTerminal I/O线程；先验证来源/版本/会话再交State，不默认代理控制 |
| IRecorder | 有界非阻塞入队、flush请求、健康观察 | 不在调用线程写文件；满载返回QueueFull并报告状态 |
| IAudioPlayback | 播报请求、取消、静音和结果 | 音频owner线程；静音不等于删除事件记录 |

## 字段错误、命令结果与视频内存

- decode整体格式损坏返回失败；字段级问题放fieldErrors，其余有效字段照常输出。协议检查不能把缺失字段变成0，也不能让一个坏字段阻止其他字段。
- CommandIntent默认monostate不可执行；deadline未提供不表示允许连续控制无限存活，连续控制通道必须补齐明确有效期策略后才启用。
- CommandOutcome区分本地、传输、Broker、官方或车端反馈。InferredStateChange只能表达明确标注的推断，不能冒充官方执行回执；是否允许推断成功需在对应命令策略中评审。
- 回放只读，正式命令出口保持禁用。requestId是内部关联号，不擅自加入官方字段；缺乏官方关联号时限制同类在途请求。
- VideoFrame和planes发布后不可变，生产者不得通过其他可写指针修改相同底层内存。hasValidRange只检查范围，解码/呈现模块仍需验证格式、平面数量、步长和宽高。
- 仅对解码后的显示帧采用最新帧策略；压缩视频不能无视参考依赖任意丢包。
- TerminalSyncMessage是进程内值类型，不可直接序列化其中的steady_clock对象。跨机器线格式需转换源年龄/同步证据，接收端重新记录本地时刻；terminal_sync.proto当前未定义实际字段。

## 约定变更

提交时列明新增/删除字段、默认值、单位、调用线程和兼容影响，更新本文件、头文件检查与使用方。新增完整消息契约前提供样本、方向、字段存在性和预期结果，不根据模拟器反向定义官方协议。

## 来源与权威

正式数据、车端自定义、TeamTerminal、模拟和回放分别标记来源。按字段确定权威来源，不按最后收到者覆盖。模拟与回放不得写入正式状态或发送真实操作。会话绑定机器人身份，页面切换不能改变消息归属。

## 线程和队列约定

Qt对象、Timer与Socket在所属线程管理。状态单写入；UI不阻塞等待网络、解码或磁盘。帧交接使用共享只读所有权和最新帧通知；赛事字段增量合并不得丢失不同optional字段。事件与命令结果独立有界队列，超载显式报告。队列容量和超时策略待目标机测量后配置，不在契约中虚构性能保证。

## 协议决策记录

当前官方schema只纳入已核对的RobotDynamicStatus 13字段；其余消息未实现。mqtt_topics.json只记录名称方向，频率、角色、状态落点待逐项核验。所有官方字段以当赛季协议及勘误为准。队内输入与TeamTerminal线格式另行定义，不改官方Topic或保留位。

## 模块依赖

协议模块不建网络连接，通信模块不解释业务字段。状态层单写入，展示模型只消费快照，app 负责组装。公共契约只依赖 C++17。各模块按需声明 CMake 依赖，避免把外部 SDK 传递给所有目标。模拟端独立运行，客户端不启动模拟器。视频与外设扩展前先确认所属线程、队列容量、错误报告和退出顺序。重装页归操作手模式。
