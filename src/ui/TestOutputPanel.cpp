#include "ui/TestOutputPanel.h"

#include "execution/Sandbox.h"

#include <QFrame>
#include <QLabel>
#include <QTextStream>
#include <QVBoxLayout>

TestOutputPanel::TestOutputPanel(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    auto* title = new QLabel("Test Output");
    title->setObjectName("PanelTitle");
    layout->addWidget(title);

    tabs_ = new QTabWidget(this);
    tabs_->setDocumentMode(true);

    output_ = new QPlainTextEdit(this);
    output_->setObjectName("test-output-text");
    output_->setReadOnly(true);
    output_->setFrameShape(QFrame::NoFrame);
    output_->setLineWrapMode(QPlainTextEdit::NoWrap);
    output_->setStyleSheet("QPlainTextEdit { background: #0a0f14; border: 1px solid #2a3039; border-radius: 8px; color: #e8ecf1; font-family: 'SF Mono', Menlo, monospace; padding: 10px; selection-background-color: #005f3b; }");

    tests_ = new QPlainTextEdit(this);
    tests_->setObjectName("sample-tests-text");
    tests_->setReadOnly(true);
    tests_->setFrameShape(QFrame::NoFrame);
    tests_->setLineWrapMode(QPlainTextEdit::NoWrap);
    tests_->setStyleSheet("QPlainTextEdit { background: #0a0f14; border: 1px solid #2a3039; border-radius: 8px; color: #e8ecf1; font-family: 'SF Mono', Menlo, monospace; padding: 10px; selection-background-color: #005f3b; }");

    tabs_->addTab(output_, "Output");
    tabs_->addTab(tests_, "Sample Tests");
    layout->addWidget(tabs_, 1);
}

void TestOutputPanel::showMessage(const QString& message)
{
    output_->setPlainText(message);
    tabs_->setCurrentWidget(output_);
}

void TestOutputPanel::showProblemTests(const Problem& problem)
{
    QString text;
    QTextStream stream(&text);

    if (problem.sampleTests.isEmpty()) {
        stream << "No visible sample tests for this problem yet.\n";
    } else {
        for (int i = 0; i < problem.sampleTests.size(); ++i) {
            const TestCase& test = problem.sampleTests.at(i);
            stream << "Sample Testcase " << i + 1;
            if (!test.name.trimmed().isEmpty()) {
                stream << " - " << test.name;
            }
            stream << "\n";
            stream << "Input (stdin):\n" << test.input.trimmed() << "\n\n";
            stream << "Expected Output:\n" << test.expectedOutput.trimmed() << "\n\n";
        }
    }

    stream << "Hidden tests: " << problem.hiddenTests.size()
           << " local case" << (problem.hiddenTests.size() == 1 ? "" : "s")
           << " reserved for Submit Code.\n";
    tests_->setPlainText(text);
    tabs_->setCurrentWidget(tests_);
}

void TestOutputPanel::showExecutionResult(const ExecutionResult& result)
{
    QString text;
    QTextStream stream(&text);
    stream << (result.passed ? "PASS" : "FAIL") << " · elapsed " << result.elapsedMs << " ms\n";
    stream << "Compiled: " << (result.compiled ? "yes" : "no")
           << " · Ran: " << (result.ran ? "yes" : "no")
           << " · Timed out: " << (result.timedOut ? "yes" : "no") << "\n\n";

    if (!result.compilerStdout.trimmed().isEmpty()) {
        stream << "Compiler stdout:\n" << result.compilerStdout << "\n";
    }
    if (!result.compilerStderr.trimmed().isEmpty()) {
        stream << "Compiler stderr:\n" << result.compilerStderr << "\n";
    }

    for (const TestResult& test : result.testResults) {
        stream << "[" << (test.passed ? "PASS" : "FAIL") << "] " << test.name
               << " (" << test.elapsedMs << " ms)\n";
        if (!test.passed) {
            stream << "Input:\n" << test.input << "\n";
            stream << "Expected:\n" << test.expectedOutput << "\n";
            stream << "Actual:\n" << (test.actualOutput.isEmpty() ? QStringLiteral("<empty output>") : test.actualOutput) << "\n";
            if (!test.runtimeStderr.trimmed().isEmpty()) {
                stream << "Runtime stderr:\n" << Sandbox::preview(test.runtimeStderr) << "\n";
            }
        }
        stream << "\n";
    }

    output_->setPlainText(text);
    tabs_->setCurrentWidget(output_);
}
