// 仅向本机发送图传分片。
#pragma once
#include <QUdpSocket>
bool sendVideoFrame(QUdpSocket& socket, quint16 id, const char* data, int size);
