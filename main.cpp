#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QCoreApplication>
#include <QObject>
#include <QDebug>

#include "AppBackend.h"

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
    AppBackend backend;

    qInfo().noquote() << backend.runAllTests();

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("backend", &backend);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, []() { QCoreApplication::exit(-1); },
                     Qt::QueuedConnection);
    engine.loadFromModule("laba2", "Main");
    return app.exec();
}
/*
 * 1) переход к avl дереву
 * 2)сделать бенчмарки для алфавитного указателя, гистограммы, avl дерево, hash map
 * 3)добавить хэш таблицу
 * 4)гистограмма на функциях
 */