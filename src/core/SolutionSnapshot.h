#pragma once

#include <QDateTime>
#include <QString>

struct SolutionSnapshot {
    QString id;
    QString problemId;
    QString language;
    QString mode;
    QString code;
    QString codeHash;
    QString source;
    int elapsedSeconds = 0;
    int runCount = 0;
    int hintLevelUsed = 0;
    QString codeMetricsJson;
    QDateTime createdAt;
    QDateTime updatedAt;
};
