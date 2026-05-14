#pragma once

#include <QJsonObject>
#include <QString>

struct TestCase {
    QString name;
    QString input;
    QString expectedOutput;
    bool hidden = false;

    static TestCase fromJson(const QJsonObject& object);
    QJsonObject toJson() const;
};

struct TestResult {
    QString name;
    QString input;
    QString expectedOutput;
    QString actualOutput;
    QString runtimeStderr;
    bool passed = false;
    bool timedOut = false;
    int elapsedMs = 0;
};
