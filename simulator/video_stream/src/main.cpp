// 命令行入口，参数为本地 .h265 文件。
#include "VideoStreamSimulator.h"
#include <QCoreApplication>
#include <QDebug>
int main(int argc,char** argv) {
    QCoreApplication app(argc,argv);
    if(argc!=2) { qWarning()<<"VideoStreamSimulator <file.h265>"; return 2; }
    return simulateVideo(app.arguments()[1].toUtf8().constData());
}
