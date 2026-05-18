#pragma once

#include "core/Problem.h"

#include <QDialog>

class QComboBox;
class QLineEdit;
class QPlainTextEdit;

class CustomProblemDialog final : public QDialog {
    Q_OBJECT

public:
    explicit CustomProblemDialog(QWidget* parent = nullptr);

    Problem problem() const;

private:
    void accept() override;

    QVector<TestCase> parseTests(const QString& text, bool hidden, QString* error) const;
    Problem buildProblem() const;

    QLineEdit* titleInput_ = nullptr;
    QComboBox* difficultyInput_ = nullptr;
    QLineEdit* tagsInput_ = nullptr;
    QLineEdit* patternInput_ = nullptr;
    QLineEdit* timeInput_ = nullptr;
    QLineEdit* spaceInput_ = nullptr;
    QPlainTextEdit* statementInput_ = nullptr;
    QPlainTextEdit* examplesInput_ = nullptr;
    QPlainTextEdit* constraintsInput_ = nullptr;
    QPlainTextEdit* cppStarterInput_ = nullptr;
    QPlainTextEdit* pythonStarterInput_ = nullptr;
    QPlainTextEdit* sampleTestsInput_ = nullptr;
    QPlainTextEdit* hiddenTestsInput_ = nullptr;
    Problem problem_;
};
