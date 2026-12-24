#pragma once
#include "TestContext.h"
#include "BeaconScanner.h"
#include "HaReceiver.h"
#include "LocationHistory.h"
#include "MqttReceiver.h"
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>

// Runs before QTEST_MAIN creates the application.
static const bool offscreenPlatform = qputenv("QT_QPA_PLATFORM", "offscreen");

// Loads the real Main.qml with the same context properties as main.cpp.
struct QmlContext {
    TestContext context;
    BeaconScanner scanner;
    MqttReceiver mqtt;
    HaReceiver ha;
    LocationHistory history;
    QQmlApplicationEngine engine;
    QQuickWindow *window = nullptr;

    explicit QmlContext(int tab, int height = 800) {
        QQuickStyle::setStyle("Basic");
        auto *root = engine.rootContext();
        root->setContextProperty("scanner", &scanner);
        root->setContextProperty("beaconModel", scanner.model());
        root->setContextProperty("logModel", scanner.logModel());
        root->setContextProperty("mqtt", &mqtt);
        root->setContextProperty("ha", &ha);
        root->setContextProperty("history", &history);
        root->setContextProperty("historyResults", history.results());
        engine.load(QUrl::fromLocalFile(QML_DIR "/Main.qml"));
        window = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
        if (!window) qFatal("Cannot load Main.qml");
        window->setHeight(height);
        find("TabBar")->setProperty("currentIndex", tab);
        QTest::qWait(100);
    }

    // First visible item whose type name contains the given text.
    QQuickItem *find(const char *type) const {
        return search(window->contentItem(), [type](QQuickItem *item) {
            return QByteArray(item->metaObject()->className()).contains(type);
        });
    }

    // TabBar and ComboBox contain list views too, so identify the view by its model.
    QQuickItem *findView(const QAbstractItemModel *model) const {
        return search(window->contentItem(), [model](QQuickItem *item) {
            return QByteArray(item->metaObject()->className()).contains("ListView")
                && item->property("model").value<QObject *>() == model;
        });
    }

    QQuickItem *findText(const QString &text, QQuickItem *after = nullptr) const {
        bool passed = !after;
        return search(window->contentItem(), [&](QQuickItem *item) {
            if (item == after) { passed = true; return false; }
            return passed && item->property("text").toString() == text;
        });
    }

    void click(QQuickItem *item) const {
        QTest::mouseClick(window, Qt::LeftButton, {},
                          item->mapToScene(item->boundingRect().center()).toPoint());
        QTest::qWait(20);
    }

private:
    template <typename Match>
    static QQuickItem *search(QQuickItem *item, const Match &match) {
        if (!item->isVisible()) return nullptr;
        if (match(item)) return item;
        for (auto *child : item->childItems())
            if (auto *found = search(child, match)) return found;
        return nullptr;
    }
};
