#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QFile>
#include <QDebug>
#include <QDirIterator>
#include "edoyunvideo.h"
#include "enetwork.h"
//入口函数

int main(int argc, char *argv[])
{

    QGuiApplication app(argc, argv);
    qmlRegisterType<EdoyunVideo>("Edoyun", 1, 0, "EdoyunVideo");
    qmlRegisterType<ENetwork>("Edoyun", 1, 0, "ENetwork");

    // 2. 在创建 engine 之前，强制设置风格为 Basic
    QQuickStyle::setStyle("Basic");

    QQmlApplicationEngine engine;
    //添加qml
    const QUrl url(QStringLiteral("qrc:/ENetClassClient/Main.qml"));
    //链接qml的信号和c++的槽
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [url](QObject *obj, const QUrl &objUrl) {
            if (!obj && url == objUrl)
                QCoreApplication::exit(-1);
        },
        Qt::QueuedConnection);
    //设置数据库的路径
    engine.setOfflineStoragePath(".");
    //指定启动qml
    engine.load(url);
    //链接qml的信号和c++的槽，从此行开始

    return app.exec();
}
