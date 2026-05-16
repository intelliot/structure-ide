#include "ui/ProblemPanel.h"

#include <QFrame>
#include <QLabel>
#include <QTextDocument>
#include <QVBoxLayout>

namespace {
QString paragraphHtml(const QString& text)
{
    QString html;
    const QStringList paragraphs = text.split("\n\n", Qt::SkipEmptyParts);
    for (const QString& paragraph : paragraphs) {
        html += "<p>" + paragraph.toHtmlEscaped().replace("\n", "<br>") + "</p>";
    }
    return html;
}

QString preText(const QString& text)
{
    return text.toHtmlEscaped();
}

QString selectorLabel(const Problem& problem, const QSet<QString>& solvedProblemIds)
{
    const QString solvedPrefix = solvedProblemIds.contains(problem.id) ? QStringLiteral("✓ ") : QString();
    return solvedPrefix + problem.title + "  ·  " + problem.difficulty;
}
}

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
    problemSelector_->setMinimumHeight(38);
    layout->addWidget(problemSelector_);

    details_ = new QTextBrowser(this);
    details_->setOpenExternalLinks(true);
    details_->setFrameShape(QFrame::NoFrame);
    details_->setStyleSheet("QTextBrowser { background: #0f141a; border: 1px solid #25303b; border-radius: 6px; padding: 14px; }");
    details_->document()->setDefaultStyleSheet(R"CSS(
        body { color: #e8ecf1; font-family: -apple-system, BlinkMacSystemFont, sans-serif; font-size: 13px; }
        h2 { margin: 0 0 8px 0; font-size: 21px; color: #ffffff; font-weight: 800; }
        h3 { margin: 18px 0 7px 0; font-size: 12px; color: #8bf0bd; text-transform: uppercase; letter-spacing: 0.08em; }
        p { margin: 7px 0; line-height: 1.48; }
        ul, ol { margin-top: 6px; margin-bottom: 10px; padding-left: 22px; }
        li { margin-bottom: 4px; }
        pre { background: #0a0f14; border: 1px solid #29313b; border-radius: 6px; padding: 11px; margin: 8px 0 12px 0; color: #dbe7f3; font-family: "SF Mono", Menlo, monospace; font-size: 12px; white-space: pre-wrap; }
        .meta { color: #8c98a8; font-size: 12px; }
        .difficulty { color: #00c853; font-weight: 800; text-transform: uppercase; }
        .tag { color: #aeb9c7; font-weight: 700; }
        .target { color: #dbe7f3; background: #101821; border: 1px solid #29313b; border-radius: 6px; padding: 8px 10px; }
    )CSS");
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
        problemSelector_->addItem(selectorLabel(problem, solvedProblemIds_), problem.id);
    }
    problemSelector_->blockSignals(false);

    if (!problems_.isEmpty()) {
        currentProblem_ = problems_.first();
        problemSelector_->setCurrentIndex(0);
        renderProblem();
    }
}

void ProblemPanel::setSolvedProblemIds(const QSet<QString>& solvedProblemIds)
{
    solvedProblemIds_ = solvedProblemIds;
    refreshProblemSelectorLabels();
}

void ProblemPanel::setCurrentProblem(const Problem& problem)
{
    currentProblem_ = problem;
    const int index = problemSelector_->findData(problem.id);
    if (index >= 0) {
        problemSelector_->blockSignals(true);
        problemSelector_->setCurrentIndex(index);
        problemSelector_->blockSignals(false);
    }
    renderProblem();
}

Problem ProblemPanel::currentProblem() const
{
    return currentProblem_;
}

void ProblemPanel::refreshProblemSelectorLabels()
{
    problemSelector_->blockSignals(true);
    for (int i = 0; i < problems_.size(); ++i) {
        problemSelector_->setItemText(i, selectorLabel(problems_.at(i), solvedProblemIds_));
    }
    problemSelector_->blockSignals(false);
}

void ProblemPanel::renderProblem()
{
    QString html;
    html += "<h2>" + currentProblem_.title.toHtmlEscaped() + "</h2>";
    html += "<p class='meta'><span class='difficulty'>" + currentProblem_.difficulty.toHtmlEscaped() + "</span>";
    for (int i = 0; i < currentProblem_.tags.size(); ++i) {
        html += " · <span class='tag'>" + currentProblem_.tags.at(i).toHtmlEscaped() + "</span>";
    }
    html += "</p>";
    html += paragraphHtml(currentProblem_.statement);

    if (!currentProblem_.examples.isEmpty()) {
        html += "<h3>Sample Cases</h3>";
        for (const QString& example : currentProblem_.examples) {
            html += "<pre>" + preText(example) + "</pre>";
        }
    }

    if (!currentProblem_.constraints.isEmpty()) {
        html += "<h3>Constraints</h3><ul>";
        for (const QString& constraint : currentProblem_.constraints) {
            html += "<li>" + constraint.toHtmlEscaped() + "</li>";
        }
        html += "</ul>";
    }

    html += "<h3>Before You Code</h3><ol>"
            "<li>What are the inputs and outputs?</li>"
            "<li>What edge cases matter?</li>"
            "<li>What is brute force?</li>"
            "<li>What is brute force complexity?</li>"
            "<li>What pattern might apply?</li>"
            "<li>What data structure helps?</li>"
            "</ol>";

    html += "<h3>Target</h3><p class='target'><b>" + currentProblem_.expectedTimeComplexity.toHtmlEscaped()
        + "</b> time · <b>" + currentProblem_.expectedSpaceComplexity.toHtmlEscaped() + "</b> space</p>";

    details_->setHtml(html);
}
