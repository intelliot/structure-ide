#pragma once

#include <QDate>
#include <QDateTime>
#include <QString>

struct ReviewCard {
    QString id;
    QString problemId;
    QString type;
    QString front;
    QString back;
    int intervalDays = 1;
    int easeFactor = 250;
    QDate dueDate;
    QDateTime createdAt;
};
