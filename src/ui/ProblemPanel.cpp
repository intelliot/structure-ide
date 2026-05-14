#include "ui/ProblemPanel.h"

#include <QFrame>
#include <QLabel>
#include <QVBoxLayout>

ProblemPanel::ProblemPanel(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    auto* title = new QLabel("Problem");
    title->setObjectName("PanelTitle");
    layout->addWidget(title);

    problemSelector_ = new QComboBox(this);
    problemSelector_->setMinimumHeight(32);
    layout->addWidget(problemSelector_);

    details_ = new QTextBrowser(this);
    details_->setOpenExternalLinks(true);
    details_->setFrameShape(QFrame::NoFrame);
    details_->setStyleSheet("QTextBrowser { background: #10141a; border: 1px solid #2a3039; padding: 10px; }");
    layout->addWidget(details_, 1);

    connect(problemSelector_, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (index < 0 || index >= problems_.size()) {
            return;
        }
        currentProblem_ = problems_.at(index);
        renderProblem();
        emit problemSelected(currentProblem_);
    });
}

void ProblemPanel::setProblems(const QVector<Problem>& problems)
{
    problems_ = problems;
    problemSelector_->blockSignals(true);
    problemSelector_->clear();
    for (const Problem& problem : problems_) {
        problemSelector_->addItem(problem.title + "  ·  " + problem.difficulty, problem.id);
    }
    problemSelector_->blockSignals(false);

    if (!problems_.isEmpty()) {
        currentProblem_ = problems_.first();
        problemSelector_->setCurrentIndex(0);
        renderProblem();
    }
}

void ProblemPanel::setCurrentProblem(const Problem& problem)
{
    currentProblem_ = problem;
    const int index = problemSelector_->findData(problem.id);
    if (index >= 0) {
        problemSelector_->setCurrentIndex(index);
    }
    renderProblem();
}

Problem ProblemPanel::currentProblem() const
{
    return currentProblem_;
}

void ProblemPanel::renderProblem()
{
    QString html;
    html += "<h2 style='margin-top:0;'>" + currentProblem_.title.toHtmlEscaped() + "</h2>";
    html += "<p><b>" + currentProblem_.difficulty.toHtmlEscaped() + "</b> · "
        + currentProblem_.tags.join(", ").toHtmlEscaped() + "</p>";
    html += "<p>" + currentProblem_.statement.toHtmlEscaped().replace("\n", "<br>") + "</p>";

    if (!currentProblem_.examples.isEmpty()) {
        html += "<h3>Examples</h3><ul>";
        for (const QString& example : currentProblem_.examples) {
            html += "<li><pre>" + example.toHtmlEscaped() + "</pre></li>";
        }
        html += "</ul>";
    }

    if (!currentProblem_.constraints.isEmpty()) {
        html += "<h3>Constraints</h3><ul>";
        for (const QString& constraint : currentProblem_.constraints) {
            html += "<li>" + constraint.toHtmlEscaped() + "</li>";
        }
        html += "</ul>";
    }

    html += "<h3>Clarifying Checklist</h3><ol>"
            "<li>What are the inputs and outputs?</li>"
            "<li>What edge cases matter?</li>"
            "<li>What is brute force?</li>"
            "<li>What is brute force complexity?</li>"
            "<li>What pattern might apply?</li>"
            "<li>What data structure helps?</li>"
            "</ol>";

    html += "<p><b>Target:</b> " + currentProblem_.expectedTimeComplexity.toHtmlEscaped()
        + " time, " + currentProblem_.expectedSpaceComplexity.toHtmlEscaped() + " space</p>";

    details_->setHtml(html);
}
