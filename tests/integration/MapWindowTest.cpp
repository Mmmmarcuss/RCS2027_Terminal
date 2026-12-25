// 用途：启动本机临时 Broker、图形模拟器和真实终端，验证鼠标点选到模拟回传。
// 开发说明：只使用回环地址和自动分配的端口。设置 RCS_MAP_CAPTURE 可保存界面供人工复核。
#include "AppBootstrap.h"
#include <QFontDatabase>
#include <QGuiApplication>
#include <QProcess>
#include <QQmlContext>
#include <QQuickWindow>
#include <QQuickItem>
#include <QTcpServer>
#include <QTcpSocket>
#include <QtTest/QTest>

namespace {
class LocalProcess final : public QProcess {
public:
    ~LocalProcess() override { stop(); }
    void stop() {
        if (state()!=NotRunning) { kill(); waitForFinished(3000); }
    }
};
template<class F> bool waitFor(F condition) {
    return QTest::qWaitFor(condition,8000);
}
#define CHECK(expr) do { if (!(expr)) { qCritical() << __LINE__ << #expr; return 1; } } while (false)
}
int main(int argc,char** argv) {
    QGuiApplication app(argc,argv);
    const auto args=app.arguments();
    CHECK(args.size()==3);
    const auto capture=qEnvironmentVariable("RCS_MAP_CAPTURE");
#ifdef Q_OS_WIN
    if (!capture.isEmpty()) {
        const auto font=QFontDatabase::addApplicationFont(qEnvironmentVariable("WINDIR")+"/Fonts/msyh.ttc");
        if (font>=0) app.setFont(QFont(QFontDatabase::applicationFontFamilies(font).value(0)));
    }
#endif
    QTcpServer probe;
    CHECK(probe.listen(QHostAddress::LocalHost,0));
    const auto port=probe.serverPort();
    probe.close();
    LocalProcess broker,simulator;
    broker.start(args[1],{"-p",QString::number(port)});
    CHECK(broker.waitForStarted());
    CHECK(waitFor([&]{
        QTcpSocket socket;
        socket.connectToHost(QHostAddress::LocalHost,port);
        return socket.waitForConnected(100) && broker.state()==QProcess::Running;
    }));
    const auto loaded=terminal::app::AppConfigLoader::load(":/config/run_profiles/simulation.example.json");
    CHECK(loaded.ok());
    auto config=loaded.value();
    config.mqttEndpoint.port=port;
    terminal::app::AppBootstrap terminal;
    CHECK(terminal.start(config));
    auto* window=qobject_cast<QQuickWindow*>(app.topLevelWindows().value(0));
    CHECK(window);
    window->resize(1240,790);
    auto item=[&](const char* name) {
        // Repeater 生成的委托只保证在可视树中，不一定是窗口的 QObject 子对象。
        auto search=[&](const auto& self,QQuickItem* node) -> QQuickItem* {
            if (node->objectName()==name) return node;
            for (auto* child:node->childItems()) if (auto* match=self(self,child)) return match;
            return nullptr;
        };
        return search(search,window->contentItem());
    };
    auto* panel=item("mapPanel");
    auto* map=item("largeMap");
    auto* overview=item("miniMap");
    CHECK(panel && map && overview && item("sendMapMark"));
    auto* vm=qobject_cast<terminal::view_models::MapViewModel*>(
        QQmlEngine::contextForObject(map)->contextProperty("mapViewModel").value<QObject*>());
    CHECK(vm);
    auto click=[&](QQuickItem* target,QPointF local=QPointF(-1,-1)){
        if (!target || !target->isVisible() || !target->isEnabled()) return false;
        if (local.x()<0) local=target->boundingRect().center();
        QTest::mouseClick(window,Qt::LeftButton,{},target->mapToScene(local).toPoint());
        QTest::qWait(40);
        return true;
    };
    auto save=[&](QString name) {
        if (capture.isEmpty()) return true;
        QTest::qWait(100);
        return window->grabWindow().save(capture+"/"+name+".png");
    };
    auto& messages=terminal.messagePanel();
    CHECK(waitFor([&]{return messages.connected() && overview->property("loaded").toBool();}));
    simulator.start(args[2],{"--map-test",QString::number(port)});
    CHECK(simulator.waitForStarted());
    CHECK(waitFor([&]{return vm->robots().size()==8 && vm->paths().size()==1 && vm->health().size()==8;}));
    CHECK(vm->structures().size()==4);
    CHECK(waitFor([&]{return vm->mechanisms().size()==2 && vm->mechanisms().last().contains("敌方推进");}));
    CHECK(vm->structures()[2].toMap().value("hp").toString()=="860");
    auto selfPosition=[&] {
        for (const auto& row : vm->robots()) {
            const auto fields=row.toMap();
            if (fields.value("self").toBool() && !fields.value("radar").toBool() && fields.contains("heading"))
                return fields.value("point").toPointF();
        }
        return QPointF(-1,-1);
    };
    const auto previousPosition=selfPosition();
    CHECK(previousPosition.x()>=0 && waitFor([&]{return selfPosition().x()>=0 && selfPosition()!=previousPosition;}));
    CHECK(save("overview"));
    CHECK(click(overview));
    CHECK(map->isVisible() && map->property("loaded").toBool());
    CHECK(!item("sendMapMark")->isEnabled());
    CHECK(save("map"));
    const auto rect=map->property("field").toRectF();
    CHECK(rect.width()>0 && qAbs(rect.width()/rect.height()-28./15.)<1e-6);
    const auto location=rect.topLeft()+QPointF(rect.width()*0.25,rect.height()*0.35);
    CHECK(click(map,location));
    auto point=panel->property("selection").toPointF();
    CHECK(QLineF(point,QPointF(7,9.75)).length()<0.08);
    CHECK(vm->marks().empty());
    CHECK(click(item("recipient3")) && !item("sendMapMark")->isEnabled());
    CHECK(click(item("recipient3")) && click(item("recipient7")));
    CHECK(click(item("sendMapMark")));
    CHECK(waitFor([&]{return vm->marks().size()==1;}));
    const auto first=terminal.states().snapshot().map.marks.front().value;
    CHECK(first.robotIds[0]==3 && first.robotIds[1]==7 && first.robotIds[2]==0 && first.sendScope==0 && first.mode==1);
    const auto mark=vm->marks().front().toMap();
    CHECK(QLineF(point,mark["point"].toPointF()).length()<0.0001);
    CHECK(panel->property("selection").toPointF().x()<0);
    CHECK(save("echo"));
    CHECK(click(item("flipMap")) && vm->flipped());
    CHECK(click(map,location));
    point=panel->property("selection").toPointF();
    CHECK(QLineF(point,QPointF(21,5.25)).length()<0.08);
    CHECK(save("blue"));
    CHECK(click(item("zoomMap")) && map->property("zoom").toDouble()>1.2);
    CHECK(save("zoom"));
    const auto initialRect=map->property("field").toRectF();
    const auto center=map->boundingRect().center();
    const auto origin=map->mapToScene(center).toPoint();
    const auto moved=origin+QPoint(74,19);
    QTest::mousePress(window,Qt::RightButton,{},origin);
    QTest::mouseMove(window,moved);
    QTest::mouseRelease(window,Qt::RightButton,{},moved);
    QTest::qWait(50);
    const auto dragged=map->property("field").toRectF();
    CHECK(qAbs(dragged.x()-initialRect.x()-74)<1);
    CHECK(qAbs(dragged.y()-initialRect.y()-19)<1);
    CHECK(click(map,center+QPointF(74,19)));
    point=panel->property("selection").toPointF();
    CHECK(QLineF(point,QPointF(14,7.5)).length()<0.08);
    CHECK(click(item("resetMap")) && map->property("zoom").toDouble()==1);
    // 目标 105 无定位，标记应保留编号，不能在原点补一个虚假坐标。
    QTest::qWait(520);
    CHECK(item("mapTargetMode")->setProperty("currentIndex",1));
    CHECK(item("mapEnemy")->setProperty("currentIndex",3));
    CHECK(item("mapAction")->setProperty("currentIndex",3));
    CHECK(item("mapLetter")->setProperty("currentIndex",2));
    CHECK(item("mapScope")->setProperty("currentIndex",2));
    CHECK(click(item("sendMapMark")));
    CHECK(waitFor([&]{return !vm->marks().empty() && vm->marks().back().toMap().value("targetId").toUInt()==105;}));
    const auto enemyMark=terminal.states().snapshot().map.marks.back().value;
    CHECK(enemyMark.markType==2 && enemyMark.mode==4 && enemyMark.ascii=='E' && enemyMark.sendScope==2);
    CHECK(enemyMark.mapX==0 && enemyMark.mapY==0 && !vm->marks().back().toMap().contains("point"));
    CHECK(item("incomingMapMark")->property("text").toString().contains("未知位置"));
    CHECK(item("mapAction")->setProperty("currentIndex",0));
    CHECK(item("mapScope")->setProperty("currentIndex",0));
    CHECK(click(map,location));
    point=panel->property("selection").toPointF();
    window->resize(680,550);
    QTest::qWait(100);
    CHECK(save("narrow"));
    CHECK(map->height()>0 && map->width()>0);
    const auto smallRect=map->property("field").toRectF();
    if (smallRect.y()>2 || smallRect.x()>2) {
        CHECK(click(map,QPointF(1,1)));
        CHECK(panel->property("selection").toPointF()==point);
    }
    QTest::keyClick(window,Qt::Key_M);
    CHECK(waitFor([&]{return !map->isVisible();}));
    CHECK(panel->property("selection").toPointF().x()<0);
    QTest::keyClick(window,Qt::Key_M);
    CHECK(waitFor([&]{return map->isVisible();}));
    CHECK(click(map,smallRect.center()));
    // 用独立的模拟会话检查调试面板也受同一角色和发送间隔限制。
    {
        auto secondary=config;
        secondary.mqttEndpoint.clientId="rcs-map-semi-test";
        secondary.mapRole=terminal::MapRole::SemiAutomatic;
        terminal::app::AppBootstrap semi;
        CHECK(semi.start(secondary));
        auto& manual=semi.messagePanel();
        CHECK(waitFor([&]{return manual.connected();}));
        CHECK(!manual.send("MapClickCmd",manual.sample("MapClickCmd")));
        const QString self=R"({"is_send_all":0,"robot_id":[3,0,0,0,0,0,0],"type":1,"mode":2,"enemy_id":0,"ascii":0,"map_x":7,"map_y":5})";
        CHECK(manual.send("MapClickCmd",self));
        QTest::qWait(600);
        CHECK(!manual.send("MapClickCmd",self) && manual.delivery().contains("发送过快"));
        QTest::qWait(2500);
        CHECK(manual.send("MapClickCmd",self));
    }
    {
        auto secondary=config;
        secondary.mqttEndpoint.clientId="rcs-map-observer-test";
        secondary.mapRole=terminal::MapRole::Observer;
        terminal::app::AppBootstrap observer;
        CHECK(observer.start(secondary));
        auto& manual=observer.messagePanel();
        CHECK(waitFor([&]{return manual.connected();}));
        CHECK(!manual.send("MapClickCmd",manual.sample("MapClickCmd")));
    }
    broker.stop();
    CHECK(waitFor([&]{return !messages.connected() && vm->robots().isEmpty() &&
        vm->paths().isEmpty() && vm->marks().isEmpty() && vm->health().isEmpty();}));
    CHECK(panel->property("selection").toPointF().x()<0);
    CHECK(!item("sendMapMark")->isEnabled());
    CHECK(save("disconnected"));
    return 0;
}
