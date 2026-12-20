# 项目命名规则

适用于正式项目与练习项目。这些是本项目的团队约定；除工具要求和 C++ 保留名称外，并非语言强制规定。

## 一眼看出名字的种类

| 对象 | 写法 | 例子 |
|---|---|---|
| 模块目录、命名空间 | 小写单词，用下划线连接 | `state_management`、`view_models` |
| 类、结构体、枚举类型、类型别名 | 每个单词首字母大写 | `RobotStateStore`、`RobotDynamicUpdate`、`RobotId` |
| 类对应的文件 | 与类名大小写完全一致 | `RobotStateStore.h`、`RobotStateStore.cpp` |
| 多个公共类型放在一起的头文件 | 主题 + `Types.h`，新文件优先采用 | `IdentityTypes.h`、`StateTypes.h` |
| 函数、普通变量、参数、公共结构体字段 | 首词小写，后续单词首字母大写 | `applyDynamicUpdate()`、`robotUpdate`、`currentHealth` |
| 类的私有非静态数据成员 | 普通变量写法，末尾加一个 `_` | `robotStateTable_`、`qmlEngine_` |
| 枚举项、具名常量 | 每个单词首字母大写 | `Disconnected`、`ContractVersion` |
| 自行定义的宏、CMake 开关 | 大写单词，下划线连接 | `ROBOT_STATE_STORE_H`、`RCS_BUILD_APP` |
| CMake 构建目标 | `terminal_` + 模块名 | `terminal_state_management` |
| QML 类型文件 | 每个单词首字母大写 | `RobotStatusCard.qml` |
| QML 的 id、属性和对象注册名 | 首词小写，后续单词首字母大写 | `robotViewModel`、`healthText` |

`main.cpp`、`CMakeLists.txt`、工具生成文件、官方协议中的名字保留原有规则。尚未按 `Types.h` 统一的既有文件不因这条规则自动更名。

## 下划线究竟表示什么

末尾 `_` 表示本项目中“类的私有非静态数据成员”，无论它是整数、字符串、指针，还是另一个类的对象。例如 `int retryCount_` 和 `RobotStateStore robotStateStore_` 都使用 `_`。

公共数据结构的字段（如 `robotUpdate.currentHealth`）、局部变量、函数参数和成员函数不加尾部 `_`。它不表示“指针”，也不表示“所有类成员”；这种写法本身不会让变量变成私有，访问权限仍由 `private:` 等声明决定。

```cpp
class RobotStateStore {
public:
    void applyDynamicUpdate(const RobotDynamicUpdate &robotUpdate);
private:
    std::map<std::uint32_t, RobotDynamicSnapshot> robotStateTable_;
};
```

## 名字说明用途和数据含义

- 单个值用单数：`robotSnapshot`；一组同类值可用复数：`robotIds`。
- 按编号查找的一张表可以叫 `robotStateTable_`。这里的 `Table` 表示内存中的查找表，不承诺它是数据库表或 UI 表格；其键和值由类型声明说明。需要强调索引时可以用 `robotStateTableById_`。
- `Update` 表示本次提供的状态字段，不表示数值增减量；`Snapshot` 表示读取时保存状态的一份副本，不保证所有字段均已收到或仍然新鲜。
- 数值、文字分开命名：`currentHealth` 是血量数值，`healthText` 是显示文字。
- 函数尽量说明动作和对象：`applyDynamicUpdate()` 表示合并更新，`snapshotFor(robotId)` 表示读取指定机器人的状态副本。
- 布尔值优先用 `is`、`has`、`can`：`isOutOfCombat`、`canRemoteAmmo`。
- 数值有单位时写明单位，如 `remainingSeconds`、`xMeters`、`positionRadians`；不要给时间点类型错误地加上数值单位后缀。
- MQTT、QML、TCP 等缩写在类型名中按普通单词处理：`MqttTransport`、`qmlEngine_`；第三方提供的 `QObject` 等名称按原样使用。

## 大小写和符号

- 自行定义的代码标识符只使用英文字母、数字、下划线；不以数字开头，不使用中文、空格或连字符。Markdown 文档可以使用中文名。
- 不自行定义包含双下划线的标识符，不以 `_` 开头，避开 C++ 保留名称。
- 文件名、`#include`、CMake 路径、QML 资源路径必须大小写完全一致，不依赖 Windows 忽略大小写的行为。
- 仅改变大小写时，先重命名为一个唯一的临时文件名，再改为目标名；不要新建第二份同名源码。
- 改名同步更新声明、实现、调用、构建配置、QML 引用和文档；正式项目按当前目录命名，练习项目保留教学时的名称。
- 官方消息、字段编号、Topic、已有线格式及第三方 API 不按内部命名规则随意修改。

## 当前模块的直白含义

| 目录 | 负责什么 |
|---|---|
| `contracts` | 模块共同使用的数据类型和接口约定 |
| `state_management` | 保存、合并、查询状态和处理数据有效性 |
| `view_models` | 把状态整理成 QML 能读取和订阅的界面属性，也包含视频显示适配入口 |
| `ui` | 界面布局、控件和视觉显示 |
| `app` | 启动、创建对象和连接模块，保留 `AppBootstrap` 类名 |
| `command_workflows` | 处理用户操作、权限检查和指令调度 |

## IdentityTypes.h 的正式用途

它统一项目内部的身份和关联标识，不只放机器人编号：

| 名称 | 区分什么 |
|---|---|
| `RobotId` | 不同机器人 |
| `TerminalId` | 不同电脑终端 |
| `DeviceId` | 不同输入设备 |
| `VideoStreamId` | 不同视频流 |
| `RequestId` | 不同操作请求，用于关联发送进度和反馈 |
| `EventId` | 不同本地事件 |
| `SessionGeneration` | 新旧连接会话的代次 |
| `SequenceNumber` | 消息顺序编号 |
| `StateRevision` | 状态更新版本 |
| `SubscriptionId` | 已登记的通知订阅，便于取消 |
| `RunMode`、`UserRole` | 模拟/正式/回放模式，以及操作手/指挥角色 |
| `SessionInfo` | 汇总终端、绑定机器人、会话代次和运行模式 |
| `ContractVersion` | 公共约定版本号 |

它定义这些类型和默认值，不负责自动分配所有 ID、连接设备、验证官方编号、判断权限或执行去重。不同 `…Id` 使用不同结构体能减少混用；当前几个整数类型别名仍可能被混用，类型别名本身没有实现强类型隔离。
