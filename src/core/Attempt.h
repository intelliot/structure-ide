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
    bool compiled = false;
    bool ran = false;
    bool timedOut = false;
    int executionElapsedMs = 0;
    QString userTimeComplexity;
    QString userSpaceComplexity;
    QString compilerStdout;
    QString compilerStderr;
    QString runtimeStdout;
    QString runtimeStderr;
    QString testResultsJson;
    QString codeMetricsJson;
    QString aiFeedback;
    QDateTime createdAt;
};
