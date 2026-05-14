#pragma once

#include <QDateTime>
#include <QString>

struct Session {
    QString id;
    QString mode;
    QDateTime startedAt;
    QDateTime endedAt;
    int totalAttempts = 0;
    int totalHints = 0;
    int solvedCount = 0;
};
