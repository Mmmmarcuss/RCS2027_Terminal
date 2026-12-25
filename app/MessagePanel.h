// 用途：给 QML 提供每个 Topic 最近一包和手动发送入口。
// 开发说明：所有上行都先转换为 CommandIntent，界面不直接发布字节。
#pragma once
#include "terminal/state_management/SessionState.h"
#include <QElapsedTimer>
#include "terminal/CommandTypes.h"
#include "terminal/ProtocolMessageTypes.h"
#include <QObject>
#include <QChronoTimer>
#include <QMap>
#include <QStringList>
#include <functional>

namespace terminal::app {
class MessagePanel final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList teamHealth READ teamHealth NOTIFY stateChanged)
    Q_PROPERTY(QVariantMap status READ status NOTIFY stateChanged)
    Q_PROPERTY(QVariantList history READ history NOTIFY stateChanged)
    state_management::SessionState state_;
    QElapsedTimer clock_;
public:
    int boundId=0;
    QVariantList teamHealth() const { return healthSnapshot_; }
    QVariantMap status() const { return statusSnapshot_; }
    QVariantList history() const { return historySnapshot_; }
    Q_INVOKABLE QVariantMap attributes(int number,int level,int chassis,int shooter,int assembly) const {
        return state_management::ruleAttributes(number,level,chassis,shooter,assembly);
    }
    Q_SIGNAL void stateChanged();
    Q_PROPERTY(QStringList incoming READ incoming CONSTANT)
    Q_PROPERTY(QStringList outgoing READ outgoing CONSTANT)
    Q_PROPERTY(QString delivery READ delivery NOTIFY deliveryChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY linkChanged)
public:
    QStringList incoming() const;
    QStringList outgoing() const;
    QString delivery() const { return delivery_; }
    bool connected() const { return connected_; }
    void updateLink(const MqttLinkStatus& link);
    void updateDelivery(const MqttDeliveryUpdate& update);
    void receive(const DecodedMessageContents& contents);
    std::function<OperationStatus(const CommandIntent&)> submit;
    Q_INVOKABLE QString sample(QString name) const;
    Q_INVOKABLE QString latest(QString name) const;
    MessagePanel();
    Q_INVOKABLE bool startStream(QString name, QString fields);
    Q_INVOKABLE void stopStream();
    Q_INVOKABLE bool send(QString name, QString fields);
signals:
    void received(QString name);
    void deliveryChanged();
    void linkChanged();
private:
    void refreshSnapshot();
    QVariantMap statusSnapshot_;
    QVariantList healthSnapshot_;
    QVariantList historySnapshot_;
    QChronoTimer streamTimer_;
    QString streamName_;
    QString streamFields_;
    QMap<QString, QString> latest_;
    QString delivery_;
    QString lastCommand_;
    RequestId lastRequest_;
    SessionGeneration generation_ = 0;
    bool connected_ = false;
};
}
