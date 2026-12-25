# contracts文件逐个说明

这里的文件让不同开发者使用同一套数据结构和函数入口。它们不会自己运行。大部分文件只定义“传递什么信息”；interfaces中的文件定义“模块应当提供哪些函数”。

`Types`表示数据类型，`Intent`表示想做的操作，`Outcome`表示处理结果。`Update`表示这次更新提供了什么，`Snapshot`表示程序目前保存了什么。`interfaces`在这里指模块接口，不是3333这样的网络端口。以I开头的类通常表示Interface，即由具体模块实现的接口。

## 一、数据文件：规定信息怎样装在一起

### IdentityTypes.h

- 用途：规定机器人、电脑终端、外设、视频和一次操作分别使用什么编号。
- 例子：例如RobotId表示机器人编号，RequestId区分两次不同的补弹请求。
- 使用方：通信、状态、页面等模块共同使用，避免各自把同一个编号定义成不同类型。
- 注意：这里只定义编号和运行模式，不会自动寻找设备或检查官方编号是否合法。

### OperationResult.h

- 用途：规定一个函数怎样告诉调用者：本地处理成功了，或者失败了及其原因。
- 例子：例如命令还没排入发送队列，就返回NotConnected并说明当前没有连接。
- 使用方：OperationResult可以在成功时带回数据；OperationStatus只表示成功或失败，不附带成功数据。
- 注意：使用者先检查ok()再取value()或error()；本地成功不能当作机器人执行成功。

### FieldValidityTypes.h

- 用途：给数据附上来历、收到时间和是否过期的信息。
- 例子：例如保存血量90时，同时记录来自哪台机器人、哪次连接、何时收到。
- 使用方：FieldState把一个数值和这些说明放在一起，区分未收到、正常和过期。
- 注意：这里只定义记录格式；具体多久算超时由状态模块决定，不在这里启动计时器。

### GeometryTypes.h

- 用途：统一位置、关节角度和坐标系的写法。
- 例子：例如CartesianPosition中的xMeters使用米，关节的positionRadians使用弧度。
- 使用方：地图、机械臂反馈和未来控制目标使用这些类型，避免接收方猜测单位。
- 注意：这里只保存坐标和角度；不计算机械臂运动，不负责地图坐标转换。

### MapTypes.h

- 地图内部用米。底图长 28 米、宽 15 米，原点在红方补给站侧的围挡交点，X 指向蓝方，Y 指向红方停机坪。切换视角只旋转显示。建筑位置参考 2027 超级对抗赛规则手册图 4-5。
- `MapUpdate` 表示一条新路线、一次雷达扫描或一个收到的标记。`MapSnapshot` 保存仍在显示时限内的数据。直接定位沿用 `RobotPositionSnapshot`，高度可缺省。未知位置不画点。
- `MapCalibration` 在配置文件的 `map` 项中读取。以下默认值用于本机联调，现场仍需对照已知位置复核。

| 配置 | 默认 | 含义 |
|---|---|---|
| positionMetersPerUnit | 1 | 定位原值乘以此数得到米 |
| markMetersPerUnit | 1 | 收到标记乘以此数得到米，发出时反向换算 |
| pathMetersPerOffset | 0.1 | 路线偏移量每单位的米数。起点固定用分米 |
| pathOffsetsFromPrevious | false | MQTT 协议第 65 页写明相对起点，改成 true 时按前一点累计 |
| yawClockwise | true | 正角暂按顺时针，原始 yaw 单位为度 |
| northOffsetDegrees | 0 | 正北在红方左视角下相对于屏幕向上的顺时针偏角 |
| role | 模拟 gunner，正式 observer | 云台手 gunner、半自动操作手 semiAutomatic、只读 observer |

### StateTypes.h

- 用途：规定解析出的新状态，以及程序已经保存的当前状态，分别长什么样。
- 例子：例如RobotDynamicUpdate表示这次收到的血量等字段；RobotDynamicSnapshot表示已保存的值及有效状态。
- 使用方：协议模块交出Update，状态模块处理后向展示模块提供Snapshot。
- 注意：没有提供的字段保持空，不填成0；当前13个机器人动态字段完整，其他状态以后继续扩展。

### EventTypes.h

- 用途：规定怎样描述一次值得提醒、记录或播报的事情。
- 例子：例如一条判罚通知、一次连接断开，包含事件编号、说明、严重程度和有效期。
- 使用方：提示框、语音和日志可以处理同一条TerminalEvent，不用各自重新解释原始消息。
- 注意：这里只有事件的数据格式；判断事件、过滤重复和显示弹窗在其他模块实现。

### CommandTypes.h

- 用途：规定用户想执行什么操作，以及这次操作目前处理到哪一步。
- 例子：例如请求补弹、地图标记或装配操作；CommandIntent描述请求，CommandOutcome描述结果。
- 使用方：界面或未来控制器提交请求，命令服务检查后再交给协议与通信模块。
- 注意：这里不发送网络消息；默认空请求不能执行，已发送或Broker确认不能冒充机器人已执行。

### MqttTransportTypes.h

- 用途：规定MQTT模块收发时需要装在一起的信息。
- 例子：例如ReceivedMqttMessage保存收到的Topic和原始字节；MqttPublishRequest保存准备发布的Topic和字节。
- 使用方：还定义服务器连接参数、连接状态，以及消息是否排队、提交或得到Broker确认。
- 注意：这里不理解血量等具体字段；收到的原始字节要交给协议模块解析。

### ProtocolMessageTypes.h

- 用途：规定协议解析器处理完消息后，交给其他模块什么结果。
- 例子：DecodedMessageContents可以带回状态更新、事件、字段错误或车端自定义数据；EncodedMqttCommand保存编码后的Topic和字节。
- 使用方：它连接原始网络消息与程序内部状态、操作请求。
- 注意：整个包损坏时报告失败；只有某字段错误时，其余合法字段仍应返回。实际解析代码不在本文件。

### VideoTypes.h

- 用途：规定已经解码的一张视频画面，以及视频是否正常的数据格式。
- 例子：VideoFrame记录画面宽高、像素格式和像素内存；VideoStreamStatus记录收包、解码、显示等阶段的情况。
- 使用方：视频处理模块提供画面，显示模块按约定读取，多处显示可以共用同一份只读画面。
- 注意：它不是UDP分片格式，也不会解码；发布后不能改像素内存，hasValidRange只检查内存范围。

### DeviceInputTypes.h

- 用途：规定电脑从未来控制器设备收到的一次输入包含什么。
- 例子：例如设备编号、各轴的值和单位、按钮、输入序号，以及是否请求使能。
- 使用方：设备适配器产生DeviceInputSample，再交给输入处理与控制权管理模块。
- 注意：这是操作手手中设备的输入，不是实车反馈；按下使能按钮也不代表机器人已经使能。

### ArmFeedbackTypes.h

- 用途：规定重装机器人机械臂返回的实测状态如何保存。
- 例子：例如实测关节角度、末端位置、夹爪是否闭合，以及车端确认的控制状态。
- 使用方：重装状态模块保存这些反馈，专属页面用它显示实车当前情况。
- 注意：它与DeviceInputTypes的控制器输入分开；目前未包含完整官方科技核心状态，也不实现控制或运动学。

### TerminalSyncTypes.h

- 用途：规定队内一台终端向另一台终端共享信息时，需要附带哪些说明。
- 例子：例如发送方编号、哪次连接、消息序号，以及共享的状态、更新或事件。
- 使用方：多终端同步模块用它区分来源、过滤重复并组织共享内容。
- 注意：这是程序内部格式；网络上的具体编码尚未确定，本机计时时间不能直接拿去与另一台电脑比较。

### RecordingTypes.h

- 用途：规定交给日志和记录模块保存的一条内容长什么样。
- 例子：例如记录发生时间、内容类别、严重程度和关联操作编号；RecorderStatus表示积压或写入故障。
- 使用方：业务模块提交RecordEntry，记录模块以后负责写文件或SQLite。
- 注意：这里不打开文件、不创建数据库；队列满或磁盘故障由记录模块明确报告。

### AudioPlaybackTypes.h

- 用途：规定怎样提出一次声音播放请求，以及怎样描述播放进度。
- 例子：例如请求播放某个声音素材，附上优先级、去重标记和最晚播放时间。
- 使用方：事件播报模块提出AudioPlaybackRequest，音频模块返回排队、播放中、结束或失败等结果。
- 注意：这里不播放声音；clipId对应哪个文件、哪些声音能打断其他声音，由音频模块实现。

## 二、interfaces文件：规定对方提供哪些函数

接口只声明函数。当前已实现本机 MQTT 接收、机器人动态状态全字段解码和状态读取，客户端发布与指令编码返回 Unsupported。

### interfaces/IMonotonicClock.h

- 用途：规定需要计算时间间隔的模块，可以向哪里询问当前计时时刻。
- 例子：模块调用now()，便可比较某字段距上次更新已经过去多久。
- 使用方：正式实现读取本机时钟；测试实现可以人为推进时间，方便测试超时。
- 注意：本接口只有读取时间的方法，没有网络、回调或排队行为；返回值不是用于显示的年月日时分秒。

### interfaces/IMqttTransport.h

- 用途：规定MQTT通信类必须提供哪些函数，供其他模块连接、订阅和发布消息。
- 例子：调用start、subscribe、publish、stop；收到消息或连接变化时，通过已登记的回调通知使用者。
- 使用方：MqttTransport 实现本机接收，AppBootstrap 将原始消息交给协议模块。
- 注意：接口本身不会连接服务器；函数成功返回只表示本地接收了请求，连接和投递结果要看后续通知。

### interfaces/IOfficialProtocolCodec.h

- 用途：规定官方消息解析器必须提供解码和编码两个入口。
- 例子：decode把收到的Topic与字节转换成状态等结果；encode把操作请求转换成Topic与字节。
- 使用方：通信模块负责送字节，状态与命令模块使用编解码结果。
- 注意：这是函数接口，ProtocolCodec 当前解析模拟动态状态；这两个调用没有本接口定义的异步回调，也不建立网络连接。

### interfaces/IStateReader.h

- 用途：规定界面等模块怎样读取当前状态，或登记一个状态更新通知函数。
- 例子：snapshot读取当前状态副本；subscribe登记更新通知；unsubscribe取消该通知。
- 使用方：展示模型和其他只读使用方通过这个入口获得同一个状态来源。
- 注意：这个入口不能修改血量等状态；返回的副本不会随以后收到的数据自动改变。

### interfaces/ICommandService.h

- 用途：规定操作请求交给命令服务时，可以调用哪些函数。
- 例子：submit提交一次操作；cancel尝试取消本地请求；subscribe登记这次处理过程的观察函数。
- 使用方：页面或输入模块提交请求，具体命令服务负责检查、排队和通知结果。
- 注意：本接口不会直接驱动机器人；取消本地请求不保证能撤销已发送或已执行的动作。

### interfaces/IVideoFrameSource.h

- 用途：规定显示模块从哪里取得最新一张已解码画面和视频状态。
- 例子：latestFrame取得指定视频流的最新帧；status读取状态；回调提示有新画面可取。
- 使用方：视频模块实现这个接口，显示模块通过它取图，不需要了解UDP和FFmpeg。
- 注意：没有可用帧时允许返回空指针；跨线程读帧必须安全，通知后取最新帧，不无限积压旧帧。

### interfaces/IInputDeviceSource.h

- 用途：规定未来控制器接入类怎样启动、停止、查询设备和交付输入。
- 例子：例如USB串口适配器收到关节和按钮后，通过sampleReceived交出DeviceInputSample。
- 使用方：输入处理模块使用这个接口，不必知道设备底层走串口还是其他有线接口。
- 注意：这里只有接口；设备读取、CRC检查等由适配器实现，关节映射和控制权交给业务模块。

### interfaces/ITerminalLink.h

- 用途：规定两台队内终端之间的连接如何启动、发送、接收和停止。
- 例子：同步服务调用send发送共享消息，对方消息到达后通过messageReceived通知。
- 使用方：以后可以由TCP适配器实现，模块使用方不直接操作底层Socket。
- 注意：它只交付共享消息，不直接改本地状态，也不自动获得操作其他机器人的权限。

### interfaces/IRecorder.h

- 用途：规定业务模块怎样提交记录，以及怎样查看记录模块是否工作正常。
- 例子：tryRecord尝试把记录放入后台队列；requestFlush提出写出积压内容的请求；status读取状态。
- 使用方：文件或SQLite记录器以后实现这些函数，其他模块无需直接访问磁盘。
- 注意：调用不能卡住实时处理；入队成功不表示已经落盘，flush请求返回也不能直接当作所有数据已保存。

### interfaces/IAudioPlayback.h

- 用途：规定播报模块怎样请求播放声音、取消请求、静音并接收播放结果。
- 例子：例如enqueue提交声音请求，观察函数收到排队、播放中、播放结束或失败的通知。
- 使用方：具体音频播放类以后实现接口，事件模块不用直接控制播放器。
- 注意：它不判断比赛事件是否值得播报；优先级和去重规则在audio_announcements处理。

## 三、用一条血量数据串起来

```text
1. MQTT模块收到Topic和二进制字节
   → 用MqttTransportTypes.h的ReceivedMqttMessage交给解析器

2. 解析器按IOfficialProtocolCodec.h的decode入口工作
   → 用ProtocolMessageTypes.h的DecodedMessageContents交出结果
   → 其中含有StateTypes.h的RobotDynamicUpdate

3. 状态模块保存更新
   → 用StateTypes.h的RobotDynamicSnapshot保存当前值
   → 用FieldValidityTypes.h记录来源、时间、正常或过期

4. 展示模型通过IStateReader.h读取或订阅状态
   → 再转换成QML可读取的属性，交给界面显示
```

例如，这次只收到热量时，Update中的血量为空；已有血量90继续保留。以后明确收到血量0，则用0更新。Snapshot是保存之后的状态副本，拿到一次副本并不等于订阅了后续更新。

## 四、几组容易混淆的文件

| 文件 | 区别 |
|---|---|
| MqttTransportTypes / ProtocolMessageTypes / StateTypes | 原始收发数据 / 编解码处理结果 / 程序内状态 |
| CommandTypes / ICommandService | 请求与结果的数据格式 / 提交和观察请求的函数入口 |
| VideoTypes / IVideoFrameSource | 画面和状态的数据格式 / 取得画面和状态的函数入口 |
| DeviceInputTypes / ArmFeedbackTypes | 操作手手中设备的输入 / 实车机械臂反馈 |
| EventTypes / AudioPlaybackTypes | 发生了什么 / 想播放什么声音 |
| OperationResult / CommandOutcome | 某个函数这一步成功或失败 / 一次操作随时间变化的整体处理状态 |
| DataSourceInfo / FieldState | 数据来历与时间说明 / 一个已保存字段的值及有效状态 |

## 五、建议阅读顺序

先看IdentityTypes、OperationResult、FieldValidityTypes、StateTypes，再看MqttTransportTypes、ProtocolMessageTypes和interfaces中的IMqttTransport、IOfficialProtocolCodec、IStateReader。之后按负责的模块阅读命令、视频或其他文件，不需要一次学完全部25个文件。

当前注释仅解释已经存在的定义，不代表具体业务已经实现。公共动态状态已覆盖13字段；官方科技核心完整状态及其他消息的数据结构还需后续核对扩展。
