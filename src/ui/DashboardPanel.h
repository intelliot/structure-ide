#pragma once

#include "core/Problem.h"

#include <QLabel>
#include <QTextBrowser>
#include <QVector>
#include <QWidget>

class DashboardPanel final : public QWidget {
    Q_OBJECT

public:
    explicit DashboardPanel(QWidget* parent = nullptr);

    void setStats(int solvedCount, int totalAttempts, double averageSolveSeconds, double averageHintLevel, int dueCards);
    void setSolvedProblems(const QVector<Problem>& solvedProblems);

private:
    QLabel* solved_ = nullptr;
    QLabel* attempts_ = nullptr;
    QLabel* avgTime_ = nullptr;
    QLabel* hints_ = nullptr;
    QLabel* dueCards_ = nullptr;
    QLabel* readiness_ = nullptr;
    QTextBrowser* solvedProblems_ = nullptr;
};
