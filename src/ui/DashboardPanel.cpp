#include "ui/DashboardPanel.h"

#include <QFormLayout>
#include <QLabel>
#include <QtGlobal>
#include <QVBoxLayout>

DashboardPanel::DashboardPanel(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(12);

    auto* title = new QLabel("Progress");
    title->setObjectName("PanelTitle");
    layout->addWidget(title);

    auto* form = new QFormLayout();
    solved_ = new QLabel("0");
    attempts_ = new QLabel("0");
    avgTime_ = new QLabel("0:00");
    hints_ = new QLabel("0.0");
    dueCards_ = new QLabel("0");
    readiness_ = new QLabel("0");
    form->addRow("Solved", solved_);
    form->addRow("Attempts", attempts_);
    form->addRow("Avg solve", avgTime_);
    form->addRow("Avg hint level", hints_);
    form->addRow("Due cards", dueCards_);
    form->addRow("Readiness", readiness_);
    layout->addLayout(form);

    auto* privacy = new QLabel("Structure is local-first. Your code, attempts, review cards, and interview practice history are stored locally on your machine. The app is designed to work with local LLMs and does not require cloud inference.");
    privacy->setWordWrap(true);
    privacy->setStyleSheet("color: #aeb7c2;");
    layout->addWidget(privacy);
    layout->addStretch(1);
}

void DashboardPanel::setStats(int solvedCount, int totalAttempts, double averageSolveSeconds, double averageHintLevel, int dueCards)
{
    solved_->setText(QString::number(solvedCount));
    attempts_->setText(QString::number(totalAttempts));
    const int seconds = int(averageSolveSeconds);
    avgTime_->setText(QString("%1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QChar('0')));
    hints_->setText(QString::number(averageHintLevel, 'f', 1));
    dueCards_->setText(QString::number(dueCards));

    int score = 0;
    if (totalAttempts > 0) {
        score = qBound(0, solvedCount * 8 + int(qMax(0.0, 6.0 - averageHintLevel) * 6.0), 100);
    }
    readiness_->setText(QString::number(score) + " / 100");
}
