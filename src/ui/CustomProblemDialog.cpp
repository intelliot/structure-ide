#include "ui/CustomProblemDialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <QStringList>
#include <QTabWidget>
#include <QUuid>
#include <QVBoxLayout>

namespace {
QString defaultCppStarter()
{
    return R"CPP(#include <iostream>
#include <string>
#include <vector>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    // TODO: read stdin and print stdout.
    return 0;
}
)CPP";
}

QString defaultPythonStarter()
{
    return "import sys\n\n"
           "def main():\n"
           "    data = sys.stdin.read().split()\n"
           "    # TODO: parse data and print stdout.\n"
           "\n"
           "if __name__ == \"__main__\":\n"
           "    main()\n";
}

QString defaultSampleTest()
{
    return "Sample 1\n"
           "stdin:\n"
           "\n"
           "stdout:\n";
}

QString slugify(QString value)
{
    value = value.toLower();
    value.replace(QRegularExpression(QStringLiteral("[^a-z0-9]+")), QStringLiteral("-"));
    value.replace(QRegularExpression(QStringLiteral("^-+|-+$")), QString());
    if (value.isEmpty()) {
        value = QStringLiteral("problem");
    }
    return value.left(48);
}

QStringList commaList(const QString& value)
{
    QStringList values;
    for (const QString& item : value.split(',', Qt::SkipEmptyParts)) {
        const QString trimmed = item.trimmed();
        if (!trimmed.isEmpty()) {
            values.append(trimmed);
        }
    }
    return values;
}

QStringList nonEmptyLines(const QString& value)
{
    QStringList values;
    for (const QString& line : value.split('\n')) {
        const QString trimmed = line.trimmed();
        if (!trimmed.isEmpty()) {
            values.append(trimmed);
        }
    }
    return values;
}

QStringList paragraphBlocks(const QString& value)
{
    QString normalized = value;
    normalized.replace("\r\n", "\n");
    normalized.replace('\r', '\n');

    QStringList values;
    for (const QString& block : normalized.split(QRegularExpression(QStringLiteral("\\n\\s*\\n")), Qt::SkipEmptyParts)) {
        const QString trimmed = block.trimmed();
        if (!trimmed.isEmpty()) {
            values.append(trimmed);
        }
    }
    return values;
}

QPlainTextEdit* makeTextEdit(const QString& placeholder, int minimumHeight)
{
    auto* edit = new QPlainTextEdit;
    edit->setPlaceholderText(placeholder);
    edit->setMinimumHeight(minimumHeight);
    edit->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    return edit;
}

void trimBlankEdges(QStringList* lines)
{
    while (!lines->isEmpty() && lines->first().trimmed().isEmpty()) {
        lines->removeFirst();
    }
    while (!lines->isEmpty() && lines->last().trimmed().isEmpty()) {
        lines->removeLast();
    }
}

bool isInputMarker(const QString& line)
{
    const QString marker = line.trimmed().toLower();
    return marker == QStringLiteral("stdin:") || marker == QStringLiteral("input:");
}

bool isOutputMarker(const QString& line)
{
    const QString marker = line.trimmed().toLower();
    return marker == QStringLiteral("stdout:")
        || marker == QStringLiteral("output:")
        || marker == QStringLiteral("expected:")
        || marker == QStringLiteral("expected_output:");
}

QString ensureTrailingNewline(QString value)
{
    if (!value.isEmpty() && !value.endsWith('\n')) {
        value += '\n';
    }
    return value;
}
}

CustomProblemDialog::CustomProblemDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("New Custom Problem");
    resize(760, 760);

    auto* root = new QVBoxLayout(this);
    auto* intro = new QLabel("Create a local stdin/stdout practice problem. Visible tests are shown while practicing; hidden tests run on submit.");
    intro->setWordWrap(true);
    root->addWidget(intro);

    auto* tabs = new QTabWidget(this);
    root->addWidget(tabs, 1);

    auto* problemPage = new QWidget(tabs);
    auto* problemLayout = new QVBoxLayout(problemPage);
    auto* form = new QFormLayout;

    titleInput_ = new QLineEdit(problemPage);
    titleInput_->setPlaceholderText("e.g. Pair Sum With Difference");
    difficultyInput_ = new QComboBox(problemPage);
    difficultyInput_->addItems({"Easy", "Medium", "Hard"});
    difficultyInput_->setCurrentText("Medium");
    tagsInput_ = new QLineEdit(problemPage);
    tagsInput_->setPlaceholderText("Array, Hash Map, Two Pointers");
    patternInput_ = new QLineEdit(problemPage);
    patternInput_->setPlaceholderText("e.g. Hash map complement");
    timeInput_ = new QLineEdit(problemPage);
    timeInput_->setPlaceholderText("e.g. O(n)");
    spaceInput_ = new QLineEdit(problemPage);
    spaceInput_->setPlaceholderText("e.g. O(n)");

    form->addRow("Title:", titleInput_);
    form->addRow("Difficulty:", difficultyInput_);
    form->addRow("Tags:", tagsInput_);
    form->addRow("Pattern:", patternInput_);
    form->addRow("Target time:", timeInput_);
    form->addRow("Target space:", spaceInput_);
    problemLayout->addLayout(form);

    statementInput_ = makeTextEdit("Problem statement. Describe the stdin format, required stdout, and any ordering rules.", 170);
    examplesInput_ = makeTextEdit("Example blocks shown in the problem panel, one per paragraph.", 110);
    constraintsInput_ = makeTextEdit("One constraint per line.", 90);
    problemLayout->addWidget(new QLabel("Statement"));
    problemLayout->addWidget(statementInput_);
    problemLayout->addWidget(new QLabel("Examples"));
    problemLayout->addWidget(examplesInput_);
    problemLayout->addWidget(new QLabel("Constraints"));
    problemLayout->addWidget(constraintsInput_);
    tabs->addTab(problemPage, "Problem");

    auto* codePage = new QWidget(tabs);
    auto* codeLayout = new QVBoxLayout(codePage);
    cppStarterInput_ = makeTextEdit({}, 250);
    cppStarterInput_->setPlainText(defaultCppStarter());
    pythonStarterInput_ = makeTextEdit({}, 190);
    pythonStarterInput_->setPlainText(defaultPythonStarter());
    codeLayout->addWidget(new QLabel("C++ starter"));
    codeLayout->addWidget(cppStarterInput_, 1);
    codeLayout->addWidget(new QLabel("Python starter"));
    codeLayout->addWidget(pythonStarterInput_, 1);
    tabs->addTab(codePage, "Starter Code");

    auto* testsPage = new QWidget(tabs);
    auto* testsLayout = new QVBoxLayout(testsPage);
    auto* testHelp = new QLabel("Test format: optional test name, then stdin:, then stdout:. Separate multiple tests with a line containing only ---.");
    testHelp->setWordWrap(true);
    testsLayout->addWidget(testHelp);
    sampleTestsInput_ = makeTextEdit("Sample 1\nstdin:\n3 9\n2 7 11\nstdout:\n0 1", 210);
    sampleTestsInput_->setPlainText(defaultSampleTest());
    hiddenTestsInput_ = makeTextEdit("Edge case\nstdin:\n...\nstdout:\n...\n---\nAnother case\nstdin:\n...\nstdout:\n...", 210);
    testsLayout->addWidget(new QLabel("Visible tests"));
    testsLayout->addWidget(sampleTestsInput_, 1);
    testsLayout->addWidget(new QLabel("Hidden tests"));
    testsLayout->addWidget(hiddenTestsInput_, 1);
    tabs->addTab(testsPage, "Tests");

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    root->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &CustomProblemDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &CustomProblemDialog::reject);
}

Problem CustomProblemDialog::problem() const
{
    return problem_;
}

void CustomProblemDialog::accept()
{
    const QString title = titleInput_->text().trimmed();
    if (title.isEmpty()) {
        QMessageBox::warning(this, "New Custom Problem", "Add a title first.");
        titleInput_->setFocus();
        return;
    }

    if (statementInput_->toPlainText().trimmed().isEmpty()) {
        QMessageBox::warning(this, "New Custom Problem", "Add a problem statement first.");
        statementInput_->setFocus();
        return;
    }

    QString sampleError;
    const QVector<TestCase> sampleTests = parseTests(sampleTestsInput_->toPlainText(), false, &sampleError);
    if (!sampleError.isEmpty()) {
        QMessageBox::warning(this, "New Custom Problem", "Visible tests need attention:\n" + sampleError);
        sampleTestsInput_->setFocus();
        return;
    }
    if (sampleTests.isEmpty()) {
        QMessageBox::warning(this, "New Custom Problem", "Add at least one visible test.");
        sampleTestsInput_->setFocus();
        return;
    }

    QString hiddenError;
    parseTests(hiddenTestsInput_->toPlainText(), true, &hiddenError);
    if (!hiddenError.isEmpty()) {
        QMessageBox::warning(this, "New Custom Problem", "Hidden tests need attention:\n" + hiddenError);
        hiddenTestsInput_->setFocus();
        return;
    }

    problem_ = buildProblem();
    QDialog::accept();
}

QVector<TestCase> CustomProblemDialog::parseTests(const QString& text, bool hidden, QString* error) const
{
    QVector<TestCase> tests;
    const QString trimmedText = text.trimmed();
    if (trimmedText.isEmpty()) {
        return tests;
    }

    const QStringList blocks = text.split(QRegularExpression(QStringLiteral("^---\\s*$"), QRegularExpression::MultilineOption),
                                          Qt::SkipEmptyParts);
    int blockNumber = 0;
    for (const QString& rawBlock : blocks) {
        ++blockNumber;
        QString normalizedBlock = rawBlock;
        normalizedBlock.replace("\r\n", "\n");
        normalizedBlock.replace('\r', '\n');
        QStringList lines = normalizedBlock.split('\n');
        trimBlankEdges(&lines);
        if (lines.isEmpty()) {
            continue;
        }

        QString name;
        int index = 0;
        if (!isInputMarker(lines.at(index))) {
            name = lines.at(index).trimmed();
            ++index;
        }

        while (index < lines.size() && lines.at(index).trimmed().isEmpty()) {
            ++index;
        }
        if (index >= lines.size() || !isInputMarker(lines.at(index))) {
            if (error) {
                *error = "Test block " + QString::number(blockNumber) + " is missing stdin:.";
            }
            return {};
        }
        ++index;

        QStringList inputLines;
        while (index < lines.size() && !isOutputMarker(lines.at(index))) {
            inputLines.append(lines.at(index));
            ++index;
        }

        if (index >= lines.size() || !isOutputMarker(lines.at(index))) {
            if (error) {
                *error = "Test block " + QString::number(blockNumber) + " is missing stdout:.";
            }
            return {};
        }
        ++index;

        QStringList outputLines;
        while (index < lines.size()) {
            outputLines.append(lines.at(index));
            ++index;
        }
        trimBlankEdges(&inputLines);
        trimBlankEdges(&outputLines);

        if (inputLines.isEmpty()) {
            if (error) {
                *error = "Test block " + QString::number(blockNumber) + " has empty stdin.";
            }
            return {};
        }

        TestCase test;
        test.name = name.isEmpty()
            ? (hidden ? QStringLiteral("Hidden ") : QStringLiteral("Sample ")) + QString::number(tests.size() + 1)
            : name;
        test.input = ensureTrailingNewline(inputLines.join('\n'));
        test.expectedOutput = ensureTrailingNewline(outputLines.join('\n'));
        test.hidden = hidden;
        tests.append(test);
    }

    return tests;
}

Problem CustomProblemDialog::buildProblem() const
{
    Problem problem;
    const QString title = titleInput_->text().trimmed();
    const QString uuid = QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
    problem.id = "custom-" + slugify(title) + "-" + uuid;
    problem.title = title;
    problem.difficulty = difficultyInput_->currentText();
    problem.tags = commaList(tagsInput_->text());
    if (!problem.tags.contains("Custom", Qt::CaseInsensitive)) {
        problem.tags.prepend("Custom");
    }
    problem.statement = statementInput_->toPlainText().trimmed();
    problem.examples = paragraphBlocks(examplesInput_->toPlainText());
    problem.constraints = nonEmptyLines(constraintsInput_->toPlainText());
    problem.cppStarterCode = cppStarterInput_->toPlainText();
    problem.pythonStarterCode = pythonStarterInput_->toPlainText();
    problem.sampleTests = parseTests(sampleTestsInput_->toPlainText(), false, nullptr);
    problem.hiddenTests = parseTests(hiddenTestsInput_->toPlainText(), true, nullptr);
    problem.expectedTimeComplexity = timeInput_->text().trimmed().isEmpty() ? QStringLiteral("O(?)") : timeInput_->text().trimmed();
    problem.expectedSpaceComplexity = spaceInput_->text().trimmed().isEmpty() ? QStringLiteral("O(?)") : spaceInput_->text().trimmed();
    problem.primaryPattern = patternInput_->text().trimmed().isEmpty() ? QStringLiteral("Custom practice") : patternInput_->text().trimmed();
    problem.teachingNotes = {
        "This is a custom local problem. Trust the local stdin/stdout statement and tests.",
        "Ask clarifying questions about input format, edge cases, and output ordering before coding.",
    };
    return problem;
}
