#include "ui/DashboardPanel.h"

#include <QFormLayout>
#include <QFrame>
#include <QLabel>
#include <QTextBrowser>
#include <QtGlobal>
#include <QVBoxLayout>

namespace {
QString solvedProblemsHtml(const QVector<Problem>& solvedProblems)
{
    QString html = "<html><body>";
    if (solvedProblems.isEmpty()) {
        html += "<p class='empty'>No solved problems yet.</p>";
    } else {
        html += "<ol>";
        for (const Problem& problem : solvedProblems) {
            html += "<li><b>" + problem.title.toHtmlEscaped() + "</b>"
                + "<span class='meta'> · " + problem.difficulty.toHtmlEscaped() + "</span></li>";
        }
        html += "</ol>";
    }
    html += "</body></html>";
    return html;
}
}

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

    auto* solvedTitle = new QLabel("Solved Problems");
    solvedTitle->setObjectName("PanelTitle");
    layout->addWidget(solvedTitle);

    solvedProblems_ = new QTextBrowser(this);
    solvedProblems_->setOpenExternalLinks(false);
    solvedProblems_->setFrameShape(QFrame::NoFrame);
    solvedProblems_->setMinimumHeight(120);
    solvedProblems_->setStyleSheet("QTextBrowser { background: #0f141a; border: 1px solid #2a3039; border-radius: 8px; padding: 10px; }");
    solvedProblems_->document()->setDefaultStyleSheet(R"CSS(
        body { color: #e8ecf1; font-family: -apple-system, BlinkMacSystemFont, sans-serif; font-size: 13px; }
        ol { margin: 0; padding-left: 22px; }
        li { margin-bottom: 6px; }
        .meta, .empty { color: #aeb9c7; }
    )CSS");
    solvedProblems_->setHtml(solvedProblemsHtml({}));
    layout->addWidget(solvedProblems_, 1);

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

void DashboardPanel::setSolvedProblems(const QVector<Problem>& solvedProblems)
{
    solvedProblems_->setHtml(solvedProblemsHtml(solvedProblems));
}
