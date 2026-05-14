#pragma once

#include "execution/CodeRunner.h"

#include <QPlainTextEdit>
#include <QWidget>

class TestOutputPanel final : public QWidget {
    Q_OBJECT

public:
    explicit TestOutputPanel(QWidget* parent = nullptr);

    void showMessage(const QString& message);
    void showExecutionResult(const ExecutionResult& result);

private:
    QPlainTextEdit* output_ = nullptr;
};
