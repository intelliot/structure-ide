#pragma once

#include "core/Problem.h"
#include "core/TestCase.h"

#include <QString>
#include <QVector>

struct ExecutionConfig {
    QString compilerPath = "clang++";
    QString pythonPath = "python3";
    QString cppStandard = "c++17";
    int compileTimeoutMs = 10000;
    int runTimeoutMs = 3000;
};

struct ExecutionResult {
    bool compiled = false;
    bool ran = false;
    bool timedOut = false;
    bool passed = false;
    QString compilerStdout;
    QString compilerStderr;
    QString runtimeStdout;
    QString runtimeStderr;
    QVector<TestResult> testResults;
    int elapsedMs = 0;
};

class CodeRunner {
public:
    virtual ~CodeRunner() = default;
    virtual ExecutionResult run(const QString& code,
                                const Problem& problem,
                                const ExecutionConfig& config,
                                bool includeHiddenTests) = 0;
};
