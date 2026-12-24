#pragma once
#include <QtTest>
#include <QSqlDatabase>

// Isolate settings and SQLite files from other runs and the installed application.
struct TestContext {
    QTemporaryDir dir;
    TestContext() {
        if (!dir.isValid()) qFatal("Cannot create temporary settings directory");
        QCoreApplication::setOrganizationName("ScannerTests");
        QCoreApplication::setApplicationName(QUuid::createUuid().toString(QUuid::Id128));
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir.path());
        QStandardPaths::setTestModeEnabled(true);
    }
    ~TestContext() {
        if (QSqlDatabase::contains()) {
            const QString path = QSqlDatabase::database().databaseName();
            QSqlDatabase::removeDatabase(QSqlDatabase::defaultConnection);
            QFile::remove(path);
            QFileInfo(path).dir().rmdir(".");
        }
    }
};
