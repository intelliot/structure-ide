#pragma once

#include "core/Problem.h"

#include <QComboBox>
#include <QTextBrowser>
#include <QVector>
#include <QWidget>

class ProblemPanel final : public QWidget {
    Q_OBJECT

public:
    explicit ProblemPanel(QWidget* parent = nullptr);

    void setProblems(const QVector<Problem>& problems);
    void setCurrentProblem(const Problem& problem);
    Problem currentProblem() const;

signals:
    void problemSelected(const Problem& problem);

private:
    void renderProblem();

    QVector<Problem> problems_;
    Problem currentProblem_;
    QComboBox* problemSelector_ = nullptr;
    QTextBrowser* details_ = nullptr;
};
