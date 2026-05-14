#pragma once

#include <QDateTime>
#include <QString>

struct Attempt {
    QString id;
    QString problemId;
    QString language;
    QString code;
    QString mode;
    int elapsedSeconds = 0;
    int runCount = 0;
    int hintLevelUsed = 0;
    bool passedSampleTests = false;
    bool passedHiddenTests = false;
    QString userTimeComplexity;
    QString userSpaceComplexity;
    QString aiFeedback;
    QDateTime createdAt;
};
