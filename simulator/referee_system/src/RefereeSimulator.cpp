// 用途：独立裁判模拟器窗口，限定本机 MQTT 模拟主题。
// 开发说明：测试模式不接触正式端点，只有显式点击才启用发送。
#include "RefereeScenario.h"
#include "terminal/protocol/MqttTopicRegistry.h"
#include <QtWidgets>
#include <cmath>
#include <QMqttClient>
#include <QMqttSubscription>
#include <QTcpSocket>
#include <QTcpServer>

using namespace simulation;
using Registry = terminal::protocol::MqttTopicRegistry;

int selfTest() {
    RefereeScenario model;
    if (model.packets.size() != 23 || model.decoders.size() != 9) return 1;
    for (const auto& item : Registry::incoming()) {
        auto name = QString::fromStdString(item);
        if (!model.valid(name, model.packets.value(name))) {
            qWarning() << name << model.packets.value(name);
            return 2;
        }
    }
    for (int i=0;i<36;++i) {
        if (!model.valid("RobotPosition",toFields(movingPosition(i,3))) ||
            !model.valid("RadarInfoToClient",toFields(radarFrame(i,i%2))) ||
            !model.valid("RobotPathPlanInfo",toFields(sentryPath(i%2)))) return 7;
    }
    const auto original = model.save();
    model.packets["GameStatus"]["isPaused"] = false;
    model.advance(10);
    if (model.packets["GameStatus"]["stageCountdownSec"].toInt() != 410) return 3;
    const auto request = model.decoders["CommonCommand"](QByteArray::fromHex("0801100a"));
    if (model.respond("CommonCommand", request) != "RobotDynamicStatus"
        || model.packets["RobotDynamicStatus"]["remainingAmmo"].toInt() != 130) return 4;
    if (!model.load(original) || model.save() != original) return 5;
    auto invalid = original;
    invalid["GameStatus"] = Fields{{"invalid", 1}};
    if (model.load(invalid) || model.save() != original) return 6;
    return 0;
}

class SimulatorWindow final : public QWidget {
    RefereeScenario model_;
    QMqttClient mqtt_;
    QProcess broker_;
    QTimer pulse_;
    QElapsedTimer clock_;
    QMap<QString, qint64> due_;
    qint64 tick_ = 0;
    int sent_ = 0, received_ = 0;
    QLabel status_, counters_, scoreboard_;
    QSpinBox port_;
    QPushButton link_{"连接本机"}, play_{"开始发包"}, pause_{"启动倒计时"};
    QCheckBox feedback_{"模拟指令反馈"}, moving_{"自动移动"}, buff_{"持续增益"};
    QCheckBox mapDemo_{"地图联调"};
    QComboBox topic_;
    QPlainTextEdit editor_, log_;
    QMap<QString, QDoubleSpinBox*> controls_;
    const QString dynamic_ = "RobotDynamicStatus";

    void log(const QString& text) {
        log_.appendPlainText(QTime::currentTime().toString("hh:mm:ss.zzz  ") + text);
    }

    void showPacket() {
        editor_.setPlainText(QString::fromUtf8(QJsonDocument(model_.packets.value(topic_.currentText())).toJson()));
    }

    void refresh() {
        const auto& game = model_.packets["GameStatus"];
        const auto& robot = model_.packets[dynamic_];
        scoreboard_.setText(QString("阶段 %1    剩余 %2 秒     红 %3  ·  %4 蓝     血量 %5    弹量 %6")
            .arg(game["currentStage"].toInt()).arg(game["stageCountdownSec"].toInt())
            .arg(game["redScore"].toInt()).arg(game["blueScore"].toInt())
            .arg(robot["currentHealth"].toInteger()).arg(robot["remainingAmmo"].toInteger()));
        pause_.setText(game["isPaused"].toBool() ? "启动倒计时" : "暂停倒计时");
        counters_.setText(QString("下行提交 %1    上行接收 %2").arg(sent_).arg(received_));
    }

    void syncControls() {
        for (auto it = controls_.begin(); it != controls_.end(); ++it) {
            const QSignalBlocker block(it.value());
            it.value()->setValue(model_.packets[it.key().section('/',0,0)].value(it.key().section('/',1)).toDouble());
        }
        refresh();
    }

    void send(const QString& name, bool broken = false, const Fields& frame = {}) {
        if (mqtt_.state() != QMqttClient::Connected) { log("请先连接本机 Broker"); return; }
        const auto bytes = broken ? QByteArray::fromHex("80") : model_.encoders.value(name)(frame.isEmpty() ? model_.packets[name] : frame);
        const auto wire = QString::fromStdString(Registry::wireTopic(name.toStdString(), true));
        if (bytes.isEmpty() || mqtt_.publish(QMqttTopicName(wire), bytes, 0, false) < 0)
            log("发送失败 " + name);
        else ++sent_;
    }

    void receive(const QMqttMessage& message) {
        if (message.retain()) return;
        const auto name = message.topic().name().section('/', -1);
        if (!model_.decoders.contains(name)) return;
        const auto fields = model_.decoders.value(name)(message.payload());
        if (fields.isEmpty()) { log("无效上行 " + name); return; }
        ++received_;
        log("↑ " + name + "  " + QString::fromUtf8(QJsonDocument(fields).toJson(QJsonDocument::Compact)));
        if (feedback_.isChecked() && play_.isChecked()) {
            const auto reply = model_.respond(name, fields);
            if (!reply.isEmpty()) {
                send(reply);
                log("↓ 模拟反馈 " + reply);
                syncControls();
            }
        }
        refresh();
    }

    void step() {
        const auto now = clock_.elapsed();
        const int seconds = (now - tick_) / 1000;
        if (seconds > 0) {
            tick_ += seconds * 1000;
            model_.advance(seconds);
            if (moving_.isChecked() && !mapDemo_.isChecked()) {
                // 先按 float 序列化到标准 JSON，避免双精度计算误差导致模拟器拒绝发包。
                auto& pos = model_.packets["RobotPosition"];
                RobotPosition moving;
                moving.setX(float(10+5*std::sin(now/3000.0)));
                moving.setY(float(8+5*std::cos(now/3000.0)));
                const auto current=toFields(moving);
                pos["x"]=current.value("x");
                pos["y"]=current.value("y");
            }
            syncControls();
        }
        for (auto it = model_.packets.cbegin(); it != model_.packets.cend(); ++it) {
            const int period = model_.interval(it.key());
            if (!period || (it.key() == "Buff" && !buff_.isChecked())) continue;
            auto& due = due_[it.key()];
            if (now < due) continue;
            due = now - due >= period ? now + period : due + period;
            if (mapDemo_.isChecked() && it.key()=="RobotPosition") {
                const auto id=it.value().value("robotId").toInt(3);
                const double seconds=now/1000.0;
                send("RobotPosition",false,toFields(movingPosition(seconds,id)));
                send("RadarInfoToClient",false,toFields(radarFrame(seconds,id>=100)));
                if (now>=due_["RobotPathPlanInfo"]) {
                    send("RobotPathPlanInfo",false,toFields(sentryPath(id>=100)));
                    due_["RobotPathPlanInfo"]=now+4000;
                }
            } else send(it.key());
        }
    }

    void connectLocal() {
        if (mqtt_.state() != QMqttClient::Disconnected) { mqtt_.disconnectFromHost(); return; }
        const auto port = quint16(port_.value());
        QTcpSocket probe;
        probe.connectToHost("127.0.0.1", port);
        if (!probe.waitForConnected(200)) {
            const auto path = QDir(qEnvironmentVariable("ProgramFiles")).filePath("mosquitto/mosquitto.exe");
            if (broker_.state() == QProcess::NotRunning) {
#ifdef Q_OS_WIN
                broker_.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* args) {
                    args->flags |= 0x08000000; // CREATE_NO_WINDOW
                });
#endif
                broker_.start(path, {"-p", QString::number(port)});
                if (!broker_.waitForStarted(1500)) { log("无法启动 Mosquitto，请手动启动本机 Broker"); return; }
            }
            for (int i = 0; i < 15; ++i) {
                probe.abort();
                QThread::msleep(50);
                probe.connectToHost("127.0.0.1", port);
                if (probe.waitForConnected(100)) break;
            }
        }
        mqtt_.setPort(port);
        mqtt_.connectToHost();
    }

    void file(bool save) {
        const auto path = save ? QFileDialog::getSaveFileName(this, "保存场景", "scenario.json", "JSON (*.json)")
                               : QFileDialog::getOpenFileName(this, "加载场景", {}, "JSON (*.json)");
        if (path.isEmpty()) return;
        if (save) {
            QSaveFile output(path);
            const auto data = QJsonDocument(model_.save()).toJson();
            if (!output.open(QIODevice::WriteOnly) || output.write(data) != data.size() || !output.commit())
                return log("保存失败 " + path);
        } else {
            QFile input(path);
            if (!input.open(QIODevice::ReadOnly) || input.size() > 1024 * 1024 ||
                !model_.load(QJsonDocument::fromJson(input.readAll()).object()))
                return log("场景无效，原数据已保留");
            play_.setChecked(false);
            moving_.setChecked(false);
            mapDemo_.setChecked(false);
            syncControls();
            showPacket();
        }
        log((save ? "已保存 " : "已加载 ") + path);
    }
public:
    // 仅供地图窗口回归测试，连接测试进程已经启动的本机临时端口。
    void startMapTest(quint16 port) {
        mapDemo_.setChecked(true);
        feedback_.setChecked(true);
        mqtt_.setPort(port);
        connect(&mqtt_,&QMqttClient::connected,this,[this]{play_.setChecked(true);});
        mqtt_.connectToHost();
    }
    int testLoopback() {
        QTcpServer probe;
        if (!probe.listen(QHostAddress::LocalHost, 0)) return 10;
        const auto port = probe.serverPort();
        probe.close();
        port_.setValue(port);
        link_.click();
        QMqttClient peer;
        peer.setHostname("127.0.0.1");
        peer.setPort(port);
        peer.setClientId("referee-test-client");
        bool submitted = false;
        bool verified = false;
        connect(&peer, &QMqttClient::connected, &peer, [&]{
            auto* sub = peer.subscribe(QMqttTopicFilter("rcs2027/simulation/RobotDynamicStatus"), 0);
            if (!sub) return;
            connect(sub, &QMqttSubscription::messageReceived, &peer, [&](const QMqttMessage& msg){
                const auto ammo = decode<RobotDynamicStatus>(msg.payload()).value("remainingAmmo").toInt();
                if (ammo == 120 && !submitted)
                    submitted = peer.publish(QMqttTopicName("rcs2027/simulation/CommonCommand"),
                                             QByteArray::fromHex("0801100a"), 1, false) >= 0;
                else if (ammo == 130 && submitted) verified = true;
            });
        });
        peer.connectToHost();
        feedback_.setChecked(true);
        QElapsedTimer timer;
        timer.start();
        while (!verified && timer.elapsed() < 6000) {
            QApplication::processEvents();
            if (play_.isEnabled() && !play_.isChecked()) play_.click();
            QThread::msleep(5);
        }
        if (!verified) qWarning() << log_.toPlainText() << mqtt_.state() << peer.state();
        return verified ? 0 : 11;
    }

    ~SimulatorWindow() override {
        pulse_.stop();
        mqtt_.disconnect(this);
        mqtt_.disconnectFromHost();
        if (broker_.state() != QProcess::NotRunning) {
            broker_.kill();
            broker_.waitForFinished(1500);
        }
    }
    explicit SimulatorWindow(int port) {
        setWindowTitle("RCS 2027   /   裁判系统模拟器");
        resize(1060, 740);
        setStyleSheet("QWidget {background:#101b29;color:#e1edf5;font-size:14px;}"
            "QGroupBox {border:1px solid #35495e;margin-top:12px;padding:12px 4px 4px;}"
            "QGroupBox::title {subcontrol-origin:margin;left:12px;color:#60d9cb;}"
            "QPushButton,QComboBox,QAbstractSpinBox {background:#23384d;border:1px solid #405a72;"
            "border-radius:4px;padding:6px;} QPushButton:hover {background:#30516d;}"
            "QPushButton:checked {background:#12655f;} QPushButton:disabled {color:#788898;}"
            "QPlainTextEdit {background:#09131f;border:0;padding:6px;font-family:Consolas;}"
            "QLabel#score {background:#183244;padding:14px;font-size:18px;font-weight:bold;}");
        auto* layout = new QVBoxLayout(this);
        auto* top = new QHBoxLayout;
        layout->addLayout(top);
        port_.setRange(1,65535);
        port_.setValue(port);
        top->addWidget(new QLabel("本机  127.0.0.1"));
        top->addWidget(&port_);
        top->addWidget(&link_);
        top->addWidget(&status_);
        top->addStretch();
        top->addWidget(&counters_);
        top->addWidget(&play_);
        scoreboard_.setObjectName("score");
        layout->addWidget(&scoreboard_);
        auto* row = new QHBoxLayout;
        layout->addLayout(row, 3);
        auto button = [this](QBoxLayout* box, QString text, auto action) {
            auto* b = new QPushButton(text);
            box->addWidget(b);
            connect(b, &QPushButton::clicked, this, action);
        };
        auto* group = new QGroupBox("快速调整 · 即时生效");
        row->addWidget(group, 2);
        auto* left = new QVBoxLayout(group);
        auto* grid = new QGridLayout;
        left->addLayout(grid);
        auto field = [&](QString label, QString name, QString key, int digits = 0) {
            auto* spin = new QDoubleSpinBox;
            spin->setDecimals(digits);
            spin->setRange(name == "RobotPosition" ? -10000 : 0, 1000000);
            spin->setKeyboardTracking(false);
            int i = controls_.size();
            grid->addWidget(new QLabel(label), i/2, (i%2)*2);
            grid->addWidget(spin, i/2, (i%2)*2+1);
            controls_[name+"/"+key] = spin;
            connect(spin, &QDoubleSpinBox::valueChanged, this, [=](double v) {
                model_.packets[name][key] = v;
                refresh();
            });
        };
        field("阶段","GameStatus","currentStage");
        field("秒数","GameStatus","stageCountdownSec");
        field("红分","GameStatus","redScore");
        field("蓝分","GameStatus","blueScore");
        field("血量",dynamic_,"currentHealth");
        field("弹量",dynamic_,"remainingAmmo");
        field("热量",dynamic_,"currentHeat",1);
        field("朝向","RobotPosition","yaw",1);
        field("位置 X","RobotPosition","x",2);
        field("位置 Y","RobotPosition","y",2);
        left->addWidget(&pause_);
        auto* options = new QHBoxLayout;
        left->addLayout(options);
        options->addWidget(&moving_);
        options->addWidget(&mapDemo_);
        mapDemo_.setToolTip("每秒发送移动位置和双方模拟雷达，每 4 秒发送哨兵路线。勾选模拟指令反馈后可测试地图标记。");
        connect(&mapDemo_,&QCheckBox::toggled,this,[this](bool active) {
            moving_.setEnabled(!active);
            due_.remove("RobotPathPlanInfo");
            if (active) log("地图联调已开启，使用 RobotPosition 的编号，勾选模拟指令反馈可回传标记。");
        });
        options->addWidget(&buff_);
        options->addWidget(&feedback_);
        left->addStretch();
        auto* files = new QHBoxLayout;
        left->addLayout(files);
        button(files,"保存场景",[this]{ file(true); });
        button(files,"加载场景",[this]{ file(false); });
        button(files,"恢复样本",[this]{
            play_.setChecked(false);
            moving_.setChecked(false);
            mapDemo_.setChecked(false);
            model_ = RefereeScenario{};
            syncControls();
            showPacket();
        });

        auto* panel = new QGroupBox("下行编辑 · Protobuf JSON 快照，修改后点击应用");
        row->addWidget(panel, 3);
        auto* right = new QVBoxLayout(panel);
        topic_.addItems(model_.packets.keys());
        topic_.setCurrentText(dynamic_);
        right->addWidget(&topic_);
        right->addWidget(&editor_);
        auto* actions = new QHBoxLayout;
        right->addLayout(actions);
        button(actions,"读取当前值",[this]{ showPacket(); });
        button(actions,"应用编辑",[this]{
            const auto name = topic_.currentText();
            const auto fields = QJsonDocument::fromJson(editor_.toPlainText().toUtf8()).object();
            if (!model_.valid(name, fields)) return log("应用失败，请检查字段、类型、长度与 JSON 格式");
            model_.packets[name] = fields;
            syncControls();
            log("已应用 " + name);
        });
        button(actions,"单发当前值",[this]{ send(topic_.currentText()); refresh(); });
        button(actions,"单发损坏包",[this]{ send(topic_.currentText(),true); refresh(); });
        connect(&topic_, &QComboBox::currentTextChanged, this, [this]{ showPacket(); });
        auto* logBar = new QHBoxLayout;
        layout->addLayout(logBar);
        logBar->addWidget(new QLabel("上行与操作日志    /    仅本机模拟，反馈为测试规则"));
        logBar->addStretch();
        button(logBar, "清空日志", [this]{ log_.clear(); });
        log_.setReadOnly(true);
        log_.setMaximumBlockCount(500);
        layout->addWidget(&log_, 1);
        log("请先关闭旧模拟器。连接时优先复用本机 Broker，周期发包与倒计时分别控制。");
        status_.setText("未连接");
        play_.setCheckable(true);
        play_.setEnabled(false);
        mqtt_.setHostname("127.0.0.1");
        mqtt_.setClientId("rcs2027-referee-" + QUuid::createUuid().toString(QUuid::WithoutBraces));
        connect(&link_, &QPushButton::clicked, this, [this]{ connectLocal(); });
        connect(&mqtt_, &QMqttClient::stateChanged, this, [this](QMqttClient::ClientState state){
            const bool connected = state == QMqttClient::Connected;
            status_.setText(connected ? "已连接" : state == QMqttClient::Connecting ? "连接中" : "已断开");
            port_.setEnabled(state == QMqttClient::Disconnected && broker_.state() == QProcess::NotRunning);
            link_.setText(state == QMqttClient::Disconnected ? "连接本机" : "断开连接");
            play_.setEnabled(connected);
            if (!connected) play_.setChecked(false);
        });
        connect(&mqtt_, &QMqttClient::connected, this, [this]{
            for (const auto& name : Registry::outgoing()) {
                const auto wire = QString::fromStdString(Registry::wireTopic(name,true));
                auto* sub = mqtt_.subscribe(QMqttTopicFilter(wire), 1);
                if (!sub) { log("订阅失败 " + wire); continue; }
                connect(sub, &QMqttSubscription::messageReceived, this, &SimulatorWindow::receive);
            }
            log("已连接，仅使用 rcs2027/simulation/ 主题");
        });
        pulse_.setTimerType(Qt::PreciseTimer);
        connect(&pulse_, &QTimer::timeout, this, [this]{ step(); });
        connect(&play_, &QPushButton::toggled, this, [this](bool on){
            play_.setText(on ? "暂停发包" : "开始发包");
            if (on) {
                due_.clear();
                clock_.start();
                tick_ = 0;
                pulse_.start(5);
            } else pulse_.stop();
        });
        connect(&pause_, &QPushButton::clicked, this, [this]{
            auto& game = model_.packets["GameStatus"];
            game["isPaused"] = !game.value("isPaused").toBool();
            if (pulse_.isActive()) tick_ = clock_.elapsed();
            refresh();
        });
        syncControls();
        showPacket();
    }
};

int main(int argc, char** argv) {
    QApplication application(argc,argv);
    const auto args = application.arguments();
    const auto test = args.contains("--self-test");
    SimulatorWindow window(18883);
    if (args.value(1)=="--map-test") {
        auto port=args.value(2).toUShort();
        if (!port) return 12;
        window.startMapTest(port);
        return application.exec();
    }
    window.show();
    if (args.contains("--loopback-test")) return window.testLoopback();
    if (test) {
        application.processEvents();
        return selfTest();
    }
    return application.exec();
}
