// 用途：检查手动输入的 JSON 类型，显示最近一包与最后一次发送进度。
// 开发说明：bytes 输入为十进制字节数组，协议层负责实际线格式。
#include "MessagePanel.h"
#include "terminal/protocol/MqttTopicRegistry.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDateTime>
#include <QUuid>
#include <QTimer>
#include <cmath>
#include <limits>

namespace terminal::app {
namespace {
QStringList topicNames(const std::vector<std::string>& names) {
    QStringList result;
    for (const auto& name : names) result.append(QString::fromStdString(name));
    return result;
}

template<class T>
bool readField(QJsonValue value, T& target) {
    if constexpr (std::is_same_v<T, bool>) {
        if (!value.isBool()) return false;
        target = value.toBool();
    } else if constexpr (std::is_arithmetic_v<T>) {
        const double number = value.toDouble();
        if (!value.isDouble() || !std::isfinite(number) || number < std::numeric_limits<T>::lowest()
            || number > std::numeric_limits<T>::max() || (std::is_integral_v<T> && number != std::trunc(number)))
            return false;
        target = static_cast<T>(number);
    } else {
        if (!value.isArray()) return false;
        const auto items = value.toArray();
        if constexpr (std::is_same_v<T, ByteBuffer>) {
            if (items.size() > 60) return false;
            target.resize(items.size());
        }
        if (items.size() != target.size()) return false;
        for (qsizetype i = 0; i < items.size(); ++i)
            if (!readField(items.at(i), target[i])) return false;
    }
    return true;
}

bool parseCommand(const QString& name, const QJsonObject& fields, CommandPayload& payload) {
    if (name == "KeyboardMouseControl" && fields.size() == 7) {
        KeyboardMouseIntent value;
        if (!readField(fields.value("mouse_x"), value.mouseX)) return false;
        if (!readField(fields.value("mouse_y"), value.mouseY)) return false;
        if (!readField(fields.value("mouse_z"), value.mouseZ)) return false;
        if (!readField(fields.value("left_button_down"), value.isLeftButtonDown)) return false;
        if (!readField(fields.value("right_button_down"), value.isRightButtonDown)) return false;
        if (!readField(fields.value("keyboard_value"), value.keyboardMask)) return false;
        if (!readField(fields.value("mid_button_down"), value.isMiddleButtonDown)) return false;
        payload = value;
        return true;
    }
    if (name == "CustomControl" && fields.size() == 1) {
        CustomControlIntent value;
        if (!readField(fields.value("data"), value.data)) return false;
        payload = value;
        return true;
    }
    if (name == "MapClickCmd" && fields.size() == 8) {
        MapMarkIntent value;
        if (!readField(fields.value("is_send_all"), value.sendScope)) return false;
        if (!readField(fields.value("robot_id"), value.robotIds)) return false;
        if (!readField(fields.value("mode"), value.mode)) return false;
        if (!readField(fields.value("enemy_id"), value.enemyId)) return false;
        if (!readField(fields.value("ascii"), value.ascii)) return false;
        if (!readField(fields.value("type"), value.markType)) return false;
        if (!readField(fields.value("map_x"), value.mapX)) return false;
        if (!readField(fields.value("map_y"), value.mapY)) return false;
        payload = value;
        return true;
    }
    if (name == "AssemblyCommand" && fields.size() == 2) {
        AssemblyIntent value;
        if (!readField(fields.value("operation"), value.operation)) return false;
        if (!readField(fields.value("difficulty"), value.difficulty)) return false;
        payload = value;
        return true;
    }
    if (name == "RobotPerformanceSelectionCommand" && fields.size() == 3) {
        PerformanceSelectionIntent value;
        if (!readField(fields.value("shooter"), value.shooter)) return false;
        if (!readField(fields.value("chassis"), value.chassis)) return false;
        if (!readField(fields.value("sentry_control"), value.sentryControl)) return false;
        payload = value;
        return true;
    }
    if (name == "CommonCommand" && fields.size() == 2) {
        CommonCommandIntent value;
        if (!readField(fields.value("cmd_type"), value.commandType)) return false;
        if (!readField(fields.value("param"), value.parameter)) return false;
        payload = value;
        return true;
    }
    if (name == "RuneActivateCommand" && fields.size() == 1) {
        RuneActivateIntent value;
        if (!readField(fields.value("activate"), value.activate)) return false;
        payload = value;
        return true;
    }
    if (name == "DartCommand" && fields.size() == 3) {
        DartIntent value;
        if (!readField(fields.value("target_id"), value.targetId)) return false;
        if (!readField(fields.value("open"), value.open)) return false;
        if (!readField(fields.value("launch_confirm"), value.launchConfirm)) return false;
        payload = value;
        return true;
    }
    if (name == "SentryCtrlCommand" && fields.size() == 1) {
        SentryIntent value;
        if (!readField(fields.value("command_id"), value.commandId)) return false;
        payload = value;
        return true;
    }
    return false;
}
}

QString MessagePanel::sample(QString name) const {
    if (name == "KeyboardMouseControl") return R"({"mouse_x": 0, "mouse_y": 0, "mouse_z": 0, "left_button_down": false, "right_button_down": false, "keyboard_value": 0, "mid_button_down": false})";
    if (name == "CustomControl") return R"({"data": [1, 2, 3]})";
    if (name == "MapClickCmd") return R"({"is_send_all": 1, "robot_id": [0, 0, 0, 0, 0, 0, 0], "mode": 1, "enemy_id": 0, "ascii": 0, "type": 1, "map_x": 1, "map_y": 1})";
    if (name == "AssemblyCommand") return R"({"operation": 0, "difficulty": 1})";
    if (name == "RobotPerformanceSelectionCommand") return R"({"shooter": 1, "chassis": 1, "sentry_control": 0})";
    if (name == "CommonCommand") return R"({"cmd_type": 1, "param": 10})";
    if (name == "RuneActivateCommand") return R"({"activate": 1})";
    if (name == "DartCommand") return R"({"target_id": 1, "open": false, "launch_confirm": false})";
    if (name == "SentryCtrlCommand") return R"({"command_id": 1})";
    return {};
}

QStringList MessagePanel::incoming() const { return topicNames(protocol::MqttTopicRegistry::incoming()); }
QStringList MessagePanel::outgoing() const { return topicNames(protocol::MqttTopicRegistry::outgoing()); }

void MessagePanel::updateLink(const MqttLinkStatus& link) {
    connected_ = link.state == ConnectionState::Connected;
    if(!connected_ || generation_!=link.sessionGeneration){
        state_={};
        stopStream();
        refreshSnapshot();
    }
    generation_ = link.sessionGeneration;
    if (!connected_) {
        streamTimer_.stop();
        streamName_.clear();
        latest_.clear();
    }
    emit linkChanged();
}

void MessagePanel::receive(const DecodedMessageContents& contents) {
    const auto name = QString::fromStdString(contents.messageName);
    const auto json = QJsonDocument::fromJson(QByteArray::fromStdString(contents.fieldsJson));
    if(connected_ && contents.fieldErrors.empty()){
        QJsonObject fields;
        const auto object=json.object();
        for(auto it=object.begin();it!=object.end();++it){
            QString key;
            bool upper=false;
            for(auto c:it.key()){
                if(c=='_'){upper=true;continue;}
                key+=upper?c.toUpper():c;
                upper=false;
            }
            fields[key]=it.value();
        }
        state_.apply(name,fields,boundId,clock_.elapsed());
    }
    auto text = QDateTime::currentDateTime().toString("hh:mm:ss.zzz") + "\n" + QString::fromUtf8(json.toJson());
    if (name == "RadarInfoToClient")
        text += "雷达外层格式待核验，原始 HEX\n" + QByteArray(
            reinterpret_cast<const char*>(contents.rawPayload.data()), contents.rawPayload.size()).toHex(' ');
    latest_[name] = text;
    emit received(name);
}

QString MessagePanel::latest(QString name) const {
    return latest_.value(name, QStringLiteral("尚未收到"));
}

void MessagePanel::updateDelivery(const MqttDeliveryUpdate& update) {
    if (update.requestId.value != lastRequest_.value || update.sessionGeneration != generation_) return;
    delivery_ = lastCommand_ + (update.stage == MqttDeliveryStage::BrokerAcknowledged
        ? " · Broker 已确认，执行结果另见下行" : update.stage == MqttDeliveryStage::Submitted
        ? " · 已提交 MQTT" : " · 连接中断，结果未知");
    emit deliveryChanged();
}

void MessagePanel::refreshSnapshot() {
    // QML 遍历字段期间，同一批键和值不能因为跨过过期时刻而变化。
    const auto now = clock_.elapsed();
    statusSnapshot_ = state_.snapshot(now);
    healthSnapshot_ = state_.healthRows(boundId, now);
    historySnapshot_ = state_.events;
    emit stateChanged();
}

MessagePanel::MessagePanel() {
    clock_.start();
    refreshSnapshot();
    auto timer=new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] { if (connected_) refreshSnapshot(); });
    timer->start(250);
    streamTimer_.setSingleShot(true);
    streamTimer_.setTimerType(Qt::PreciseTimer);
    streamTimer_.setInterval(std::chrono::nanoseconds(13333334));
    connect(&streamTimer_, &QChronoTimer::timeout, this, [this] {
        const auto name = streamName_;
        if (name.isEmpty()) return;
        if (send(name, streamFields_)) streamTimer_.start();
        else stopStream();
    });
}

bool MessagePanel::startStream(QString name, QString fields) {
    if (name != "KeyboardMouseControl" && name != "CustomControl") return false;
    if (!streamName_.isEmpty() || !send(name, fields)) return false;
    streamName_ = name;
    streamFields_ = fields;
    streamTimer_.start();
    return true;
}

void MessagePanel::stopStream() {
    streamTimer_.stop();
    const bool keyboard = streamName_ == "KeyboardMouseControl";
    streamName_.clear();
    // 在本次会话、下一合法发送时刻释放按键，新输入优先。
    if (keyboard && connected_) {
        const auto generation = generation_;
        const auto previous = lastRequest_.value;
        QTimer::singleShot(15, Qt::PreciseTimer, this, [this, generation, previous] {
            if (connected_ && generation == generation_ && previous == lastRequest_.value)
                send("KeyboardMouseControl", sample("KeyboardMouseControl"));
        });
    }
}

bool MessagePanel::send(QString name, QString fields) {
    CommandIntent command;
    lastRequest_ = command.requestId = {QUuid::createUuid().toString().toStdString()};
    lastCommand_ = name;
    command.sourceInfo.sessionGeneration = generation_;
    command.createdAt = std::chrono::steady_clock::now();
    command.deadline = command.createdAt + Milliseconds(250);
    if (!connected_ || !submit) delivery_ = "未连接";
    else if (!parseCommand(name, QJsonDocument::fromJson(fields.toUtf8()).object(), command.payload))
        delivery_ = "请检查 JSON 字段名、数量和类型";
    else {
        if(auto common=std::get_if<CommonCommandIntent>(&command.payload);
           common && (common->commandType==3 || common->commandType==4)
           && !state_.canRevive(common->commandType==4,clock_.elapsed())){
            delivery_="复活资格未知、过期或不允许";
            emit deliveryChanged();
            return false;
        }
        const auto result = submit(command);
        if (result.ok()) return true;
        delivery_ = QString::fromStdString(result.error().message);
    }
    emit deliveryChanged();
    return false;
}
}
