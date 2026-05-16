#pragma once

#include "core/Problem.h"
#include "execution/CodeRunner.h"

#include <QPlainTextEdit>
#include <QTabWidget>
#include <QWidget>

class TestOutputPanel final : public QWidget {
    Q_OBJECT

public:
    explicit TestOutputPanel(QWidget* parent = nullptr);

    void showMessage(const QString& message);
    void showProblemTests(const Problem& problem);
    void showExecutionResult(const ExecutionResult& result);

private:
    QTabWidget* tabs_ = nullptr;
    QPlainTextEdit* output_ = nullptr;
    QPlainTextEdit* tests_ = nullptr;
};
