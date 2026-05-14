#include "execution/CppRunner.h"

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

ExecutionResult CppRunner::run(const QString& code,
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

    const QString sourcePath = tempDir.filePath("main.cpp");
    const QString binaryPath = tempDir.filePath("main");
    QString writeError;
    if (!writeFile(sourcePath, code, &writeError)) {
        result.compilerStderr = "Could not write main.cpp: " + writeError;
        return result;
    }

    QProcess compiler;
    compiler.setProgram(config.compilerPath.isEmpty() ? "clang++" : config.compilerPath);
    compiler.setArguments({
        "-std=" + (config.cppStandard.isEmpty() ? QStringLiteral("c++17") : config.cppStandard),
        "-O2",
        "-Wall",
        "-Wextra",
        sourcePath,
        "-o",
        binaryPath,
    });
    compiler.setWorkingDirectory(tempDir.path());
    compiler.start();

    if (!compiler.waitForStarted(1000)) {
        result.compilerStderr = "Compiler failed to start: " + compiler.errorString();
        result.elapsedMs = int(totalTimer.elapsed());
        return result;
    }

    if (!compiler.waitForFinished(config.compileTimeoutMs)) {
        compiler.kill();
        compiler.waitForFinished();
        result.timedOut = true;
        result.compilerStderr = "Compilation timed out.";
        result.elapsedMs = int(totalTimer.elapsed());
        return result;
    }

    result.compilerStdout = QString::fromUtf8(compiler.readAllStandardOutput());
    result.compilerStderr = QString::fromUtf8(compiler.readAllStandardError());
    result.compiled = compiler.exitStatus() == QProcess::NormalExit && compiler.exitCode() == 0;

    if (!result.compiled) {
        result.elapsedMs = int(totalTimer.elapsed());
        return result;
    }

    const QVector<TestCase> tests = selectedTests(problem, includeHiddenTests);
    result.ran = true;
    result.passed = true;

    for (const TestCase& test : tests) {
        QElapsedTimer testTimer;
        testTimer.start();

        QProcess process;
        process.setProgram(binaryPath);
        process.setWorkingDirectory(tempDir.path());
        process.start();

        if (!process.waitForStarted(1000)) {
            TestResult testResult;
            testResult.name = test.name;
            testResult.input = test.input;
            testResult.expectedOutput = test.expectedOutput;
            testResult.runtimeStderr = "Executable failed to start: " + process.errorString();
            testResult.elapsedMs = int(testTimer.elapsed());
            result.testResults.append(testResult);
            result.ran = false;
            result.passed = false;
            continue;
        }

        process.write(test.input.toUtf8());
        process.closeWriteChannel();

        TestResult testResult;
        testResult.name = test.name;
        testResult.input = test.input;
        testResult.expectedOutput = test.expectedOutput;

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

        testResult.elapsedMs = int(testTimer.elapsed());
        result.runtimeStdout += testResult.actualOutput;
        result.runtimeStderr += testResult.runtimeStderr;
        result.testResults.append(testResult);
    }

    result.elapsedMs = int(totalTimer.elapsed());
    return result;
}
