#pragma once

#include "ai/TutorEngine.h"
#include "core/Problem.h"
#include "execution/CppRunner.h"
#include "execution/PythonRunner.h"
#include "storage/AttemptRepository.h"
#include "storage/Database.h"
#include "storage/ProblemRepository.h"
#include "storage/ReviewRepository.h"
#include "storage/SolutionRepository.h"

#include <QComboBox>
#include <QLabel>
#include <QMainWindow>
#include <QPair>
#include <QPushButton>
#include <QTimer>
#include <memory>

class CodeEditor;
class DashboardPanel;
class ProblemPanel;
class QVBoxLayout;
class TestOutputPanel;
class TutorPanel;

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    void buildUi();
    void buildTopBar(QVBoxLayout* root);
    void buildShortcutStatusBar();
    void loadSettings();
    void refreshProblems(const QString& preferredProblemId = {});
    void selectProblem(const Problem& problem);
    void resetTimer();
    void updateTimerLabel();
    void updateDashboard();
    void updateNextProblemButton(bool completedCurrentProblem = false);
    void runCurrentCode(bool includeHiddenTests);
    void submitAttempt();
    QPair<QString, QString> promptForComplexities(bool* accepted);
    void createCustomProblem();
    void openSettings();
    void onLanguageChanged();
    void scheduleAutosave();
    void autosaveCurrentSolution(const QString& source);
    Problem nextRecommendedProblem(bool completedCurrentProblem = false) const;
    void openNextRecommendedProblem();
    bool editorMatchesStarter(const QString& language) const;
    void loadStarterForLanguage(const QString& language);
    ExecutionConfig executionConfig() const;
    LLMSettings llmSettings() const;

    Database database_;
    std::unique_ptr<ProblemRepository> problemRepository_;
    std::unique_ptr<AttemptRepository> attemptRepository_;
    std::unique_ptr<ReviewRepository> reviewRepository_;
    std::unique_ptr<SolutionRepository> solutionRepository_;

    QVector<Problem> problems_;
    Problem currentProblem_;

    CppRunner cppRunner_;
    PythonRunner pythonRunner_;
    TutorEngine tutorEngine_;

    ProblemPanel* problemPanel_ = nullptr;
    CodeEditor* codeEditor_ = nullptr;
    TestOutputPanel* outputPanel_ = nullptr;
    TutorPanel* tutorPanel_ = nullptr;
    DashboardPanel* dashboardPanel_ = nullptr;

    QComboBox* modeCombo_ = nullptr;
    QComboBox* languageCombo_ = nullptr;
    QLabel* timerLabel_ = nullptr;
    QPushButton* runButton_ = nullptr;
    QPushButton* submitButton_ = nullptr;
    QPushButton* nextProblemButton_ = nullptr;
    QPushButton* newProblemButton_ = nullptr;
    QLabel* shortcutStatusLabel_ = nullptr;

    QTimer timer_;
    QTimer autosaveTimer_;
    int elapsedSeconds_ = 0;
    int runCount_ = 0;
    int hintLevel_ = 0;
    int tutorRequestId_ = 0;
    QString nextProblemId_;
    bool tutorBusy_ = false;
    bool loadingCode_ = false;
};
