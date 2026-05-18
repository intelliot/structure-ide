#include "ui/MainWindow.h"

#include "ui/CodeEditor.h"
#include "ui/CustomProblemDialog.h"
#include "ui/DashboardPanel.h"
#include "ui/ProblemPanel.h"
#include "ui/SettingsDialog.h"
#include "ui/TestOutputPanel.h"
#include "ui/TutorPanel.h"

#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QShortcut>
#include <QSet>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStatusBar>
#include <QStringList>
#include <QTabWidget>
#include <QToolButton>
#include <QUuid>
#include <QVBoxLayout>

namespace {
QString testResultsToJson(const ExecutionResult& result)
{
    QJsonArray tests;
    for (const TestResult& test : result.testResults) {
        tests.append(QJsonObject {
            {"name", test.name},
            {"input", test.input},
            {"expected_output", test.expectedOutput},
            {"actual_output", test.actualOutput},
            {"runtime_stderr", test.runtimeStderr},
            {"passed", test.passed},
            {"timed_out", test.timedOut},
            {"elapsed_ms", test.elapsedMs},
        });
    }
    return QString::fromUtf8(QJsonDocument(tests).toJson(QJsonDocument::Compact));
}

QString codeMetricsToJson(const QString& code)
{
    const QStringList lines = code.split('\n');
    int nonEmptyLines = 0;
    int commentLines = 0;
    QJsonArray includes;
    static const QRegularExpression includeExpression(QStringLiteral("^\\s*#include\\s*<([^>]+)>"));

    for (const QString& line : lines) {
        const QString trimmed = line.trimmed();
        if (!trimmed.isEmpty()) {
            ++nonEmptyLines;
        }
        if (trimmed.startsWith("//")) {
            ++commentLines;
        }

        const QRegularExpressionMatch match = includeExpression.match(line);
        if (match.hasMatch()) {
            includes.append(match.captured(1));
        }
    }

    const QJsonObject metrics {
        {"characters", code.size()},
        {"lines", lines.size()},
        {"non_empty_lines", nonEmptyLines},
        {"comment_lines", commentLines},
        {"include_count", includes.size()},
        {"includes", includes},
        {"uses_using_namespace_std", code.contains(QStringLiteral("using namespace std"))},
    };
    return QString::fromUtf8(QJsonDocument(metrics).toJson(QJsonDocument::Compact));
}

QString compactProblemTitle(const QString& title)
{
    constexpr int maxLength = 24;
    if (title.size() <= maxLength) {
        return title;
    }
    return title.left(maxLength - 3) + "...";
}

Problem firstUnsolvedProblem(const QVector<Problem>& problems, const QSet<QString>& solvedIds)
{
    for (const Problem& problem : problems) {
        if (!solvedIds.contains(problem.id)) {
            return problem;
        }
    }
    return problems.isEmpty() ? Problem {} : problems.first();
}

void setShortcutKeys(QShortcut* shortcut, const QStringList& keys)
{
    QList<QKeySequence> sequences;
    for (const QString& key : keys) {
        sequences.append(QKeySequence(key));
    }
    shortcut->setKeys(sequences);
}
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    if (!database_.open()) {
        QMessageBox::critical(this, "Structure", "Could not open Structure database:\n" + database_.lastError());
    }

    problemRepository_ = std::make_unique<ProblemRepository>(database_);
    attemptRepository_ = std::make_unique<AttemptRepository>(database_);
    reviewRepository_ = std::make_unique<ReviewRepository>(database_);
    solutionRepository_ = std::make_unique<SolutionRepository>(database_);

    buildUi();
    loadSettings();
    refreshProblems();
    updateDashboard();

    connect(&timer_, &QTimer::timeout, this, [this] {
        ++elapsedSeconds_;
        updateTimerLabel();
    });
    timer_.start(1000);
}

void MainWindow::buildUi()
{
    setWindowTitle("Structure");

    auto* fileMenu = menuBar()->addMenu("Structure");
    auto* newProblemAction = fileMenu->addAction("New Problem...");
    newProblemAction->setShortcut(QKeySequence::New);
    connect(newProblemAction, &QAction::triggered, this, &MainWindow::createCustomProblem);
    auto* settingsAction = fileMenu->addAction("Settings...");
    connect(settingsAction, &QAction::triggered, this, &MainWindow::openSettings);

    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(8);

    buildTopBar(root);

    auto* mainSplitter = new QSplitter(Qt::Horizontal, central);
    mainSplitter->setHandleWidth(5);
    problemPanel_ = new ProblemPanel(mainSplitter);

    auto* centerSplitter = new QSplitter(Qt::Vertical, mainSplitter);
    centerSplitter->setHandleWidth(5);

    auto* codePanel = new QWidget(centerSplitter);
    codePanel->setObjectName("WorkspacePanel");
    auto* codeLayout = new QVBoxLayout(codePanel);
    codeLayout->setContentsMargins(0, 0, 0, 0);
    codeLayout->setSpacing(0);

    auto* codeHeader = new QWidget(codePanel);
    codeHeader->setObjectName("PanelHeader");
    auto* codeHeaderLayout = new QHBoxLayout(codeHeader);
    codeHeaderLayout->setContentsMargins(12, 8, 12, 8);
    codeHeaderLayout->setSpacing(8);
    auto* codeTitle = new QLabel("Code", codeHeader);
    codeTitle->setObjectName("PanelTitle");
    auto* codeSubtitle = new QLabel("C++20 · stdin/stdout", codeHeader);
    codeSubtitle->setObjectName("PanelSubtitle");
    codeHeaderLayout->addWidget(codeTitle);
    codeHeaderLayout->addStretch(1);
    codeHeaderLayout->addWidget(codeSubtitle);
    codeLayout->addWidget(codeHeader);

    codeEditor_ = new CodeEditor(codePanel);
    codeLayout->addWidget(codeEditor_, 1);

    outputPanel_ = new TestOutputPanel(centerSplitter);
    centerSplitter->addWidget(codePanel);
    centerSplitter->addWidget(outputPanel_);
    centerSplitter->setStretchFactor(0, 3);
    centerSplitter->setStretchFactor(1, 1);

    auto* rightTabs = new QTabWidget(mainSplitter);
    tutorPanel_ = new TutorPanel(rightTabs);
    dashboardPanel_ = new DashboardPanel(rightTabs);
    rightTabs->addTab(tutorPanel_, "Tutor");
    rightTabs->addTab(dashboardPanel_, "Progress");

    mainSplitter->addWidget(problemPanel_);
    mainSplitter->addWidget(centerSplitter);
    mainSplitter->addWidget(rightTabs);
    mainSplitter->setStretchFactor(0, 2);
    mainSplitter->setStretchFactor(1, 4);
    mainSplitter->setStretchFactor(2, 2);
    mainSplitter->setSizes({360, 760, 360});
    root->addWidget(mainSplitter, 1);

    setCentralWidget(central);
    buildShortcutStatusBar();

    connect(problemPanel_, &ProblemPanel::problemSelected, this, &MainWindow::selectProblem);
    connect(languageCombo_, &QComboBox::currentTextChanged, this, &MainWindow::onLanguageChanged);
    connect(modeCombo_, &QComboBox::currentTextChanged, this, [this] {
        autosaveCurrentSolution("mode_change");
        ++tutorRequestId_;
        tutorBusy_ = false;
        tutorPanel_->setBusy(false);
        hintLevel_ = 0;
        tutorPanel_->setHintLevel(hintLevel_);
        tutorPanel_->resetTranscript(tutorEngine_.initialMessage(currentProblem_, modeCombo_->currentText()));
    });
    connect(runButton_, &QPushButton::clicked, this, [this] { runCurrentCode(false); });
    connect(submitButton_, &QPushButton::clicked, this, &MainWindow::submitAttempt);
    connect(nextProblemButton_, &QPushButton::clicked, this, &MainWindow::openNextRecommendedProblem);

    auto* runShortcut = new QShortcut(this);
    setShortcutKeys(runShortcut, {"Ctrl+Return", "Meta+Return"});
    connect(runShortcut, &QShortcut::activated, this, [this] {
        if (runButton_->isEnabled()) {
            runCurrentCode(false);
        }
    });

    auto* submitShortcut = new QShortcut(this);
    setShortcutKeys(submitShortcut, {"Ctrl+Shift+Return", "Meta+Shift+Return"});
    connect(submitShortcut, &QShortcut::activated, this, [this] {
        if (submitButton_->isEnabled()) {
            submitAttempt();
        }
    });

    auto* nextShortcut = new QShortcut(this);
    setShortcutKeys(nextShortcut, {"Ctrl+Shift+N", "Meta+Shift+N"});
    connect(nextShortcut, &QShortcut::activated, this, [this] {
        if (nextProblemButton_->isEnabled()) {
            openNextRecommendedProblem();
        }
    });

    autosaveTimer_.setSingleShot(true);
    autosaveTimer_.setInterval(1500);
    connect(&autosaveTimer_, &QTimer::timeout, this, [this] {
        autosaveCurrentSolution("autosave");
    });
    connect(codeEditor_, &QPlainTextEdit::textChanged, this, &MainWindow::scheduleAutosave);
    connect(tutorPanel_, &TutorPanel::hintRequested, this, [this] {
        const int maxHint = database_.setting("max_hint_level", "6").toInt();
        const int requested = qMin(hintLevel_, maxHint);
        tutorPanel_->appendAssistant(tutorEngine_.requestHint(currentProblem_, modeCombo_->currentText(), requested));
        hintLevel_ = qMin(hintLevel_ + 1, maxHint);
        tutorPanel_->setHintLevel(hintLevel_);
    });
    connect(tutorPanel_, &TutorPanel::messageSubmitted, this, [this](const QString& message) {
        if (tutorBusy_) {
            return;
        }

        tutorBusy_ = true;
        const int requestId = ++tutorRequestId_;
        const Problem problem = currentProblem_;
        const QString mode = modeCombo_->currentText();
        const int hintLevel = hintLevel_;
        const QString code = codeEditor_->toPlainText();

        tutorPanel_->appendUser(message);
        tutorPanel_->beginAssistantStream();
        tutorPanel_->setBusy(true);

        tutorEngine_.chatStream(problem,
                                mode,
                                hintLevel,
                                code,
                                message,
                                [this, requestId](const QString& partial) {
                                    if (requestId != tutorRequestId_) {
                                        return;
                                    }
                                    tutorPanel_->updateAssistantStream(partial);
                                },
                                [this, requestId](const QString& finalText) {
                                    if (requestId != tutorRequestId_) {
                                        return;
                                    }
                                    tutorPanel_->finishAssistantStream(finalText);
                                    tutorPanel_->setBusy(false);
                                    tutorBusy_ = false;
                                });
    });
}

void MainWindow::buildTopBar(QVBoxLayout* root)
{
    auto* topBar = new QWidget(this);
    topBar->setObjectName("TopBar");
    auto* top = new QHBoxLayout(topBar);
    top->setContentsMargins(12, 10, 12, 10);
    top->setSpacing(10);

    auto* name = new QLabel("Structure", this);
    name->setObjectName("AppTitle");
    QFont titleFont = name->font();
    titleFont.setPointSize(19);
    titleFont.setBold(true);
    name->setFont(titleFont);

    modeCombo_ = new QComboBox(this);
    modeCombo_->addItems({"Learn", "Interview", "Debug", "Speedrun", "Review"});
    modeCombo_->setMinimumWidth(132);

    languageCombo_ = new QComboBox(this);
    languageCombo_->addItems({"C++", "Python"});
    languageCombo_->setMinimumWidth(98);

    runButton_ = new QPushButton("Run Code", this);
    submitButton_ = new QPushButton("Submit Code", this);
    nextProblemButton_ = new QPushButton("Next Problem", this);
    newProblemButton_ = new QPushButton("New Problem", this);
    runButton_->setObjectName("SecondaryAction");
    submitButton_->setObjectName("PrimaryAction");
    nextProblemButton_->setObjectName("SecondaryAction");
    newProblemButton_->setObjectName("SecondaryAction");
    nextProblemButton_->setEnabled(false);
    runButton_->setToolTip("Compile and run sample tests. Shortcut: Cmd+Return.");
    submitButton_->setToolTip("Run sample and hidden local tests, then save the attempt. Shortcut: Cmd+Shift+Return.");
    nextProblemButton_->setToolTip("Complete this problem to unlock the next recommended problem.");
    newProblemButton_->setToolTip("Create a new local stdin/stdout problem. Shortcut: Cmd+N.");
    connect(newProblemButton_, &QPushButton::clicked, this, &MainWindow::createCustomProblem);
    timerLabel_ = new QLabel("00:00", this);
    timerLabel_->setMinimumWidth(78);
    timerLabel_->setAlignment(Qt::AlignCenter);
    timerLabel_->setStyleSheet("font-family: 'SF Mono', Menlo, monospace; color: #d5dee8; font-weight: 700; background: #0e1319; border: 1px solid #2a3039; border-radius: 7px; padding: 7px 10px;");

    auto* settingsButton = new QToolButton(this);
    settingsButton->setText("Settings");
    settingsButton->setObjectName("SettingsAction");
    connect(settingsButton, &QToolButton::clicked, this, &MainWindow::openSettings);

    top->addWidget(name);
    top->addSpacing(8);
    top->addWidget(modeCombo_);
    top->addWidget(languageCombo_);
    top->addSpacing(4);
    top->addWidget(runButton_);
    top->addWidget(submitButton_);
    top->addWidget(nextProblemButton_);
    top->addWidget(newProblemButton_);
    top->addStretch(1);
    top->addWidget(timerLabel_);
    top->addWidget(settingsButton);
    root->addWidget(topBar);
}

void MainWindow::buildShortcutStatusBar()
{
    auto* bar = statusBar();
    bar->setObjectName("ShortcutStatusBar");
    bar->setSizeGripEnabled(false);
    bar->setStyleSheet(
        "QStatusBar#ShortcutStatusBar {"
        " background: #0f141a;"
        " border-top: 1px solid #2a3039;"
        " color: #8f9aaa;"
        " min-height: 48px;"
        " padding: 4px 10px;"
        "}"
        "QLabel#ShortcutReference {"
        " color: #9aa6b6;"
        " font-family: 'SF Mono', Menlo, monospace;"
        " font-size: 12px;"
        " padding: 2px;"
        "}");

    bar->setMinimumHeight(52);
    shortcutStatusLabel_ = new QLabel(
            "Run Cmd+Return  |  Submit Cmd+Shift+Return  |  New Problem Cmd+N  |  Next Cmd+Shift+N  |  Comment Cmd+/  |  Indent Tab  |  Outdent Shift+Tab\n"
            "Move Line Opt+Up/Down  |  Copy Line Shift+Opt+Up/Down  |  Delete Line Cmd+Shift+K  |  Select Line Cmd+L  |  Suggest Cmd+I",
            this);
    shortcutStatusLabel_->setObjectName("ShortcutReference");
    shortcutStatusLabel_->setMinimumHeight(42);
    shortcutStatusLabel_->setTextInteractionFlags(Qt::NoTextInteraction);
    bar->addWidget(shortcutStatusLabel_, 1);
}

void MainWindow::loadSettings()
{
    modeCombo_->setCurrentText(database_.setting("default_mode", "Interview"));
    languageCombo_->setCurrentText(database_.setting("default_language", "C++"));
    const LLMSettings settings = llmSettings();
    tutorEngine_.setLLMSettings(settings);

    if (settings.warmupOnStart) {
        tutorEngine_.warmup();
    }
}

void MainWindow::refreshProblems(const QString& preferredProblemId)
{
    if (!problemRepository_->seedIfEmpty()) {
        outputPanel_->showMessage("Could not seed built-in problems. Check the resource bundle.");
    }

    problems_ = problemRepository_->allProblems();
    problemPanel_->setProblems(problems_);
    const QSet<QString> solvedIds = attemptRepository_ ? attemptRepository_->solvedProblemIds() : QSet<QString> {};
    problemPanel_->setSolvedProblemIds(solvedIds);
    Problem initialProblem;
    if (!preferredProblemId.isEmpty()) {
        for (const Problem& problem : problems_) {
            if (problem.id == preferredProblemId) {
                initialProblem = problem;
                break;
            }
        }
    }
    if (initialProblem.id.isEmpty()) {
        initialProblem = firstUnsolvedProblem(problems_, solvedIds);
    }
    if (!initialProblem.id.isEmpty()) {
        selectProblem(initialProblem);
    }
}

void MainWindow::selectProblem(const Problem& problem)
{
    if (problem.id.isEmpty()) {
        return;
    }
    autosaveCurrentSolution("switch_problem");
    ++tutorRequestId_;
    tutorBusy_ = false;
    currentProblem_ = problem;
    problemPanel_->setCurrentProblem(problem);
    loadStarterForLanguage(languageCombo_->currentText());
    hintLevel_ = 0;
    runCount_ = 0;
    tutorPanel_->setHintLevel(hintLevel_);
    tutorPanel_->setBusy(false);
    tutorPanel_->resetTranscript(tutorEngine_.initialMessage(currentProblem_, modeCombo_->currentText()));
    outputPanel_->showMessage("Ready. Run sample tests when you have a serious attempt.");
    outputPanel_->showProblemTests(currentProblem_);
    resetTimer();
    updateNextProblemButton();
    codeEditor_->setFocus();
}

void MainWindow::resetTimer()
{
    elapsedSeconds_ = 0;
    updateTimerLabel();
}

void MainWindow::updateTimerLabel()
{
    timerLabel_->setText(QString("%1:%2")
        .arg(elapsedSeconds_ / 60, 2, 10, QChar('0'))
        .arg(elapsedSeconds_ % 60, 2, 10, QChar('0')));
}

void MainWindow::updateDashboard()
{
    if (!attemptRepository_ || !reviewRepository_) {
        return;
    }
    const QSet<QString> solvedIds = attemptRepository_->solvedProblemIds();
    QVector<Problem> solvedProblems;
    for (const Problem& problem : problems_) {
        if (solvedIds.contains(problem.id)) {
            solvedProblems.append(problem);
        }
    }

    dashboardPanel_->setStats(solvedProblems.size(),
                              attemptRepository_->totalAttempts(),
                              attemptRepository_->averageSolveSeconds(),
                              attemptRepository_->averageHintLevel(),
                              reviewRepository_->dueCards().size());
    dashboardPanel_->setSolvedProblems(solvedProblems);
    problemPanel_->setSolvedProblemIds(solvedIds);
}

void MainWindow::updateNextProblemButton(bool completedCurrentProblem)
{
    if (!nextProblemButton_) {
        return;
    }

    const Problem next = nextRecommendedProblem(completedCurrentProblem);
    nextProblemId_ = next.id;

    const bool currentSolved = completedCurrentProblem
        || (attemptRepository_ && attemptRepository_->solvedProblemIds().contains(currentProblem_.id));
    if (next.id.isEmpty()) {
        nextProblemButton_->setText(currentSolved ? "All Done" : "Next Problem");
        nextProblemButton_->setEnabled(false);
        nextProblemButton_->setToolTip(currentSolved
                ? "Every built-in problem has a passing submitted attempt."
                : "Complete this problem to unlock the next recommended problem.");
        return;
    }

    nextProblemButton_->setText("Next: " + compactProblemTitle(next.title));
    nextProblemButton_->setEnabled(currentSolved);
    nextProblemButton_->setToolTip(currentSolved
            ? "Open the next recommended unsolved problem: " + next.title + ". Shortcut: Cmd+Shift+N."
            : "Complete this problem to unlock the next recommended problem: " + next.title + ".");
}

void MainWindow::runCurrentCode(bool includeHiddenTests)
{
    if (currentProblem_.id.isEmpty()) {
        return;
    }

    ++runCount_;
    autosaveCurrentSolution(includeHiddenTests ? "hidden_run" : "run");
    runButton_->setEnabled(false);
    submitButton_->setEnabled(false);
    codeEditor_->clearDiagnostics();
    outputPanel_->showMessage(includeHiddenTests ? "Running sample and hidden tests..." : "Running sample tests...");
    QApplication::processEvents();

    const QString language = languageCombo_->currentText();
    const ExecutionConfig config = executionConfig();
    const ExecutionResult result = language == "Python"
        ? pythonRunner_.run(codeEditor_->toPlainText(), currentProblem_, config, includeHiddenTests)
        : cppRunner_.run(codeEditor_->toPlainText(), currentProblem_, config, includeHiddenTests);

    outputPanel_->showExecutionResult(result);
    codeEditor_->setCompilerDiagnostics(result.compilerStderr + "\n" + result.runtimeStderr);
    runButton_->setEnabled(true);
    submitButton_->setEnabled(true);
}

void MainWindow::submitAttempt()
{
    if (currentProblem_.id.isEmpty()) {
        return;
    }

    ++runCount_;
    autosaveCurrentSolution("submit");
    runButton_->setEnabled(false);
    submitButton_->setEnabled(false);
    codeEditor_->clearDiagnostics();
    outputPanel_->showMessage("Submitting attempt against local hidden tests...");
    QApplication::processEvents();

    const QString language = languageCombo_->currentText();
    const ExecutionConfig config = executionConfig();
    const ExecutionResult result = language == "Python"
        ? pythonRunner_.run(codeEditor_->toPlainText(), currentProblem_, config, true)
        : cppRunner_.run(codeEditor_->toPlainText(), currentProblem_, config, true);
    outputPanel_->showExecutionResult(result);
    codeEditor_->setCompilerDiagnostics(result.compilerStderr + "\n" + result.runtimeStderr);

    bool acceptedComplexity = false;
    const QPair<QString, QString> complexities = promptForComplexities(&acceptedComplexity);
    const QString timeGuess = acceptedComplexity ? complexities.first : QString();
    const QString spaceGuess = acceptedComplexity ? complexities.second : QString();

    bool samplePassed = true;
    for (int i = 0; i < currentProblem_.sampleTests.size() && i < result.testResults.size(); ++i) {
        samplePassed = samplePassed && result.testResults.at(i).passed;
    }

    Attempt attempt;
    attempt.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    attempt.problemId = currentProblem_.id;
    attempt.language = language;
    attempt.mode = modeCombo_->currentText();
    attempt.code = codeEditor_->toPlainText();
    attempt.elapsedSeconds = elapsedSeconds_;
    attempt.runCount = runCount_;
    attempt.hintLevelUsed = hintLevel_;
    attempt.passedSampleTests = samplePassed;
    attempt.passedHiddenTests = result.passed;
    attempt.compiled = result.compiled;
    attempt.ran = result.ran;
    attempt.timedOut = result.timedOut;
    attempt.executionElapsedMs = result.elapsedMs;
    attempt.userTimeComplexity = timeGuess;
    attempt.userSpaceComplexity = spaceGuess;
    attempt.compilerStdout = result.compilerStdout;
    attempt.compilerStderr = result.compilerStderr;
    attempt.runtimeStdout = result.runtimeStdout;
    attempt.runtimeStderr = result.runtimeStderr;
    attempt.testResultsJson = testResultsToJson(result);
    attempt.codeMetricsJson = codeMetricsToJson(attempt.code);
    attempt.createdAt = QDateTime::currentDateTimeUtc();

    tutorBusy_ = true;
    const int requestId = ++tutorRequestId_;
    tutorPanel_->beginAssistantStream();
    tutorPanel_->setBusy(true);
    QApplication::processEvents();

    const Problem problem = currentProblem_;
    const QString mode = modeCombo_->currentText();
    const QString code = codeEditor_->toPlainText();
    tutorEngine_.feedbackStream(problem,
                                mode,
                                language,
                                code,
                                result,
                                timeGuess,
                                spaceGuess,
                                [this, requestId](const QString& partial) {
                                    if (requestId != tutorRequestId_) {
                                        return;
                                    }
                                    tutorPanel_->updateAssistantStream(partial);
                                },
                                [this, requestId, attempt, problem](const QString& finalText) mutable {
                                    if (requestId != tutorRequestId_) {
                                        return;
                                    }
                                    const QString feedback = finalText;
                                    tutorPanel_->finishAssistantStream(feedback);

                                    attempt.aiFeedback = feedback;
                                    attemptRepository_->save(attempt);
                                    for (const ReviewCard& card : reviewRepository_->generateCards(problem, attempt)) {
                                        reviewRepository_->save(card);
                                    }

                                    updateDashboard();
                                    updateNextProblemButton(attempt.passedHiddenTests);
                                    runButton_->setEnabled(true);
                                    submitButton_->setEnabled(true);
                                    tutorPanel_->setBusy(false);
                                    tutorBusy_ = false;
                                });
}

QPair<QString, QString> MainWindow::promptForComplexities(bool* accepted)
{
    QDialog dialog(this);
    dialog.setWindowTitle("Big O");

    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout();

    auto* timeInput = new QLineEdit(&dialog);
    timeInput->setPlaceholderText("e.g. O(n)");
    auto* spaceInput = new QLineEdit(&dialog);
    spaceInput->setPlaceholderText("e.g. O(1)");

    form->addRow("Time complexity:", timeInput);
    form->addRow("Space complexity:", spaceInput);
    layout->addLayout(form);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    timeInput->setFocus();

    const bool ok = dialog.exec() == QDialog::Accepted;
    if (accepted) {
        *accepted = ok;
    }
    return {timeInput->text().trimmed(), spaceInput->text().trimmed()};
}

void MainWindow::createCustomProblem()
{
    autosaveCurrentSolution("before_custom_problem");

    CustomProblemDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const Problem problem = dialog.problem();
    if (problem.id.isEmpty()) {
        return;
    }

    if (!problemRepository_->saveProblem(problem)) {
        QMessageBox::critical(this, "New Custom Problem", "Could not save the custom problem.");
        return;
    }

    refreshProblems(problem.id);
    statusBar()->showMessage("Custom problem saved locally.", 4000);
}

void MainWindow::openSettings()
{
    SettingsDialog dialog(database_, this);
    connect(&dialog, &SettingsDialog::settingsSaved, this, [this] {
        loadSettings();
    });
    dialog.exec();
}

void MainWindow::onLanguageChanged()
{
    if (currentProblem_.id.isEmpty()) {
        return;
    }

    const QString language = languageCombo_->currentText();
    if (!codeEditor_->toPlainText().trimmed().isEmpty() && !editorMatchesStarter(language)) {
        QMessageBox dialog(this);
        dialog.setWindowTitle("Replace editor contents?");
        dialog.setText("Switching languages will autosave the current editor contents, then load the saved draft or starter for the selected language.");
        QPushButton* replaceButton = dialog.addButton("Replace", QMessageBox::AcceptRole);
        dialog.addButton(QMessageBox::Cancel);
        dialog.setDefaultButton(QMessageBox::Cancel);
        dialog.exec();

        if (dialog.clickedButton() != replaceButton) {
            QSignalBlocker blocker(languageCombo_);
            languageCombo_->setCurrentText(codeEditor_->language());
            return;
        }
    }

    autosaveCurrentSolution("switch_language");
    loadStarterForLanguage(language);
}

void MainWindow::scheduleAutosave()
{
    if (loadingCode_ || currentProblem_.id.isEmpty()) {
        return;
    }
    autosaveTimer_.start();
}

void MainWindow::autosaveCurrentSolution(const QString& source)
{
    if (source != QStringLiteral("autosave")) {
        autosaveTimer_.stop();
    }

    if (loadingCode_ || currentProblem_.id.isEmpty() || !solutionRepository_) {
        return;
    }

    const QString code = codeEditor_->toPlainText();
    if (code.trimmed().isEmpty()) {
        return;
    }

    const QDateTime now = QDateTime::currentDateTimeUtc();
    SolutionSnapshot snapshot;
    snapshot.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    snapshot.problemId = currentProblem_.id;
    snapshot.language = codeEditor_->language();
    snapshot.mode = modeCombo_->currentText();
    snapshot.code = code;
    snapshot.source = source;
    snapshot.elapsedSeconds = elapsedSeconds_;
    snapshot.runCount = runCount_;
    snapshot.hintLevelUsed = hintLevel_;
    snapshot.codeMetricsJson = codeMetricsToJson(code);
    snapshot.createdAt = now;
    snapshot.updatedAt = now;
    solutionRepository_->save(snapshot);
}

Problem MainWindow::nextRecommendedProblem(bool completedCurrentProblem) const
{
    if (problems_.isEmpty() || currentProblem_.id.isEmpty() || !attemptRepository_) {
        return {};
    }

    QSet<QString> solvedIds = attemptRepository_->solvedProblemIds();
    if (completedCurrentProblem) {
        solvedIds.insert(currentProblem_.id);
    }

    int currentIndex = -1;
    for (int i = 0; i < problems_.size(); ++i) {
        if (problems_.at(i).id == currentProblem_.id) {
            currentIndex = i;
            break;
        }
    }
    if (currentIndex < 0) {
        return {};
    }

    for (int offset = 1; offset < problems_.size(); ++offset) {
        const Problem& candidate = problems_.at((currentIndex + offset) % problems_.size());
        if (!solvedIds.contains(candidate.id)) {
            return candidate;
        }
    }

    return {};
}

void MainWindow::openNextRecommendedProblem()
{
    if (nextProblemId_.isEmpty()) {
        return;
    }

    for (const Problem& problem : problems_) {
        if (problem.id == nextProblemId_) {
            selectProblem(problem);
            return;
        }
    }
}

bool MainWindow::editorMatchesStarter(const QString& language) const
{
    const QString current = codeEditor_->toPlainText().trimmed();
    return current == currentProblem_.cppStarterCode.trimmed()
        || current == currentProblem_.pythonStarterCode.trimmed()
        || current == (language == "Python" ? currentProblem_.pythonStarterCode.trimmed() : currentProblem_.cppStarterCode.trimmed());
}

void MainWindow::loadStarterForLanguage(const QString& language)
{
    loadingCode_ = true;
    codeEditor_->setLanguage(language);
    const SolutionSnapshot saved = solutionRepository_
        ? solutionRepository_->latestForProblemLanguage(currentProblem_.id, language)
        : SolutionSnapshot {};
    codeEditor_->setPlainText(saved.id.isEmpty()
            ? (language == "Python" ? currentProblem_.pythonStarterCode : currentProblem_.cppStarterCode)
            : saved.code);
    loadingCode_ = false;
}

ExecutionConfig MainWindow::executionConfig() const
{
    ExecutionConfig config;
    config.compilerPath = database_.setting("compiler_path", "clang++");
    config.pythonPath = database_.setting("python_path", "python3");
    config.cppStandard = database_.setting("cpp_standard", "c++20");
    return config;
}

LLMSettings MainWindow::llmSettings() const
{
    LLMSettings settings;
    settings.endpointUrl = database_.setting("llm_endpoint", "http://127.0.0.1:11434/v1/chat/completions");
    settings.modelName = database_.setting("llm_model", "gemma4:e2b");
    settings.temperature = database_.setting("llm_temperature", "0.2").toDouble();
    settings.maxTokens = database_.setting("llm_max_tokens", "512").toInt();
    settings.timeoutMs = database_.setting("llm_timeout_ms", "10000").toInt();
    settings.keepAlive = database_.setting("llm_keep_alive", "1h");
    settings.warmupOnStart = database_.setting("llm_warmup_on_start", "true") == "true";
    return settings;
}
