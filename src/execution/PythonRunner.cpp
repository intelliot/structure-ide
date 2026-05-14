#include "execution/PythonRunner.h"

#include "execution/Sandbox.h"

#include <QElapsedTimer>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>

namespace {
bool writeFile(const QString& path, const QString& contents, QString* error)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (error) {
            *error = file.errorString();
        }
        return false;
    }
    file.write(contents.toUtf8());
    return true;
}

QVector<TestCase> selectedTests(const Problem& problem, bool includeHiddenTests)
{
    QVector<TestCase> tests = problem.sampleTests;
    if (includeHiddenTests) {
        tests += problem.hiddenTests;
    }
    return tests;
}
}

ExecutionResult PythonRunner::run(const QString& code,
                                  const Problem& problem,
                                  const ExecutionConfig& config,
                                  bool includeHiddenTests)
{
    ExecutionResult result;
    QElapsedTimer totalTimer;
    totalTimer.start();

    QTemporaryDir tempDir;
    if (!tempDir.isValid()) {
        result.compilerStderr = "Could not create a temporary directory for execution.";
        return result;
    }

    const QString sourcePath = tempDir.filePath("main.py");
    QString writeError;
    if (!writeFile(sourcePath, code, &writeError)) {
        result.compilerStderr = "Could not write main.py: " + writeError;
        return result;
    }

    result.compiled = true;
    result.ran = true;
    result.passed = true;

    const QVector<TestCase> tests = selectedTests(problem, includeHiddenTests);
    for (const TestCase& test : tests) {
        QElapsedTimer testTimer;
        testTimer.start();

        QProcess process;
        process.setProgram(config.pythonPath.isEmpty() ? "python3" : config.pythonPath);
        process.setArguments({sourcePath});
        process.setWorkingDirectory(tempDir.path());
        process.start();

        TestResult testResult;
        testResult.name = test.name;
        testResult.input = test.input;
        testResult.expectedOutput = test.expectedOutput;

        if (!process.waitForStarted(1000)) {
            testResult.runtimeStderr = "Python process failed to start: " + process.errorString();
            result.ran = false;
            result.passed = false;
        } else {
            process.write(test.input.toUtf8());
            process.closeWriteChannel();
            if (!process.waitForFinished(config.runTimeoutMs)) {
                process.kill();
                process.waitForFinished();
                testResult.timedOut = true;
                testResult.runtimeStderr = "Execution timed out.";
                result.timedOut = true;
                result.passed = false;
            } else {
                testResult.actualOutput = QString::fromUtf8(process.readAllStandardOutput());
                testResult.runtimeStderr = QString::fromUtf8(process.readAllStandardError());
                testResult.passed = process.exitStatus() == QProcess::NormalExit
                    && process.exitCode() == 0
                    && Sandbox::normalizeOutput(testResult.actualOutput) == Sandbox::normalizeOutput(test.expectedOutput);
                if (!testResult.passed) {
                    result.passed = false;
                }
            }
        }

        testResult.elapsedMs = int(testTimer.elapsed());
        result.runtimeStdout += testResult.actualOutput;
        result.runtimeStderr += testResult.runtimeStderr;
        result.testResults.append(testResult);
    }

    result.elapsedMs = int(totalTimer.elapsed());
    return result;
}
