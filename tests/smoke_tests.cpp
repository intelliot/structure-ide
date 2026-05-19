#include "ai/ComplexityAnalyzer.h"
#include "ai/HintLadder.h"
#include "ai/PromptBuilder.h"
#include "execution/CppRunner.h"
#include "execution/PythonRunner.h"
#include "execution/Sandbox.h"
#include "storage/AttemptRepository.h"
#include "storage/Database.h"
#include "storage/ProblemRepository.h"
#include "storage/ReviewRepository.h"
#include "storage/SolutionRepository.h"
#include "ui/CodeEditor.h"
#include "ui/DashboardPanel.h"
#include "ui/ProblemPanel.h"
#include "ui/TestOutputPanel.h"
#include "ui/TutorPanel.h"

#include <QApplication>
#include <QAbstractItemModel>
#include <QAbstractItemView>
#include <QColor>
#include <QComboBox>
#include <QDate>
#include <QDateTime>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QLineEdit>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPushButton>
#include <QScrollBar>
#include <QSet>
#include <QStandardPaths>
#include <QString>
#include <QTemporaryDir>
#include <QTextBrowser>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextLayout>
#include <QUuid>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool condition, const QString& message)
{
    if (!condition) {
        throw std::runtime_error(message.toStdString());
    }
}

void sendKey(CodeEditor& editor,
             int key,
             const QString& text = QString(),
             Qt::KeyboardModifiers modifiers = Qt::NoModifier)
{
    QKeyEvent event(QEvent::KeyPress, key, modifiers, text);
    QApplication::sendEvent(&editor, &event);
}

void sendWidgetKey(QWidget& widget,
                   int key,
                   const QString& text = QString(),
                   Qt::KeyboardModifiers modifiers = Qt::NoModifier)
{
    QKeyEvent event(QEvent::KeyPress, key, modifiers, text);
    QApplication::sendEvent(&widget, &event);
}

QCompleter* editorCompleter(CodeEditor& editor)
{
    auto* completer = editor.findChild<QCompleter*>();
    require(completer != nullptr, "CodeEditor completer was not available for inspection");
    return completer;
}

void showCompletionPopup(CodeEditor& editor, const QString& prefix)
{
    QCompleter* completer = editorCompleter(editor);
    completer->setCompletionPrefix(prefix);
    completer->popup()->setCurrentIndex(completer->completionModel()->index(0, 0));
    completer->complete(editor.cursorRect());
    QApplication::processEvents();
    require(completer->popup()->isVisible(), "Completion popup did not open for test");
}

QColor explicitColorAt(CodeEditor& editor, int blockNumber, int column)
{
    QApplication::processEvents();
    const QTextBlock block = editor.document()->findBlockByNumber(blockNumber);
    if (!block.isValid() || block.layout() == nullptr) {
        return {};
    }

    for (const QTextLayout::FormatRange& range : block.layout()->formats()) {
        if (column >= range.start && column < range.start + range.length) {
            return range.format.foreground().color();
        }
    }
    return {};
}

QString twoSumCppSolution()
{
    return R"CPP(
#include <iostream>
#include <unordered_map>
#include <vector>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    int target;
    if (!(cin >> n >> target)) {
        return 0;
    }

    vector<int> nums(n);
    for (int& value : nums) {
        cin >> value;
    }

    unordered_map<int, int> seen;
    for (int i = 0; i < n; ++i) {
        const int need = target - nums[i];
        if (seen.count(need)) {
            cout << seen[need] << ' ' << i << '\n';
            return 0;
        }
        seen[nums[i]] = i;
    }

    cout << -1 << ' ' << -1 << '\n';
}
)CPP";
}

QString twoSumPythonSolution()
{
    return R"PY(
import sys

data = sys.stdin.read().split()
if not data:
    raise SystemExit

n = int(data[0])
target = int(data[1])
nums = list(map(int, data[2:2 + n]))

seen = {}
for i, value in enumerate(nums):
    need = target - value
    if need in seen:
        print(seen[need], i)
        break
    seen[value] = i
else:
    print(-1, -1)
)PY";
}

void testProblemJsonDecoding()
{
    QJsonObject object;
    object["id"] = "decode-check";
    object["title"] = "Decode Check";
    object["difficulty"] = "Easy";
    object["tags"] = QJsonArray {"Array"};
    object["statement"] = "Line one\\nLine two";
    object["examples"] = QJsonArray {"Input: 1\\nOutput: 1"};
    object["constraints"] = QJsonArray {"1 <= n <= 10\\titems"};
    object["cpp_starter_code"] = "int main() {\\n    return 0;\\n}";
    object["python_starter_code"] = "print(1)\\n";
    object["sample_tests"] = QJsonArray {QJsonObject {
        {"name", "sample\\tone"},
        {"input", "1\\n"},
        {"expected_output", "1\\n"},
    }};
    object["hidden_tests"] = QJsonArray {};
    object["expected_time_complexity"] = "O(n)";
    object["expected_space_complexity"] = "O(1)";
    object["primary_pattern"] = "Parsing";

    const Problem problem = Problem::fromJson(object);
    require(problem.statement.contains('\n'), "Problem statement did not decode escaped newline");
    require(!problem.statement.contains(QStringLiteral("\\n")), "Problem statement still contains literal backslash-n");
    require(problem.examples.first().contains('\n'), "Example did not decode escaped newline");
    require(problem.constraints.first().contains('\t'), "Constraint did not decode escaped tab");
    require(problem.cppStarterCode.contains('\n'), "C++ starter did not decode escaped newline");
    require(problem.sampleTests.first().input.contains('\n'), "Sample test input did not decode escaped newline");
}

QVector<Problem> loadProblems(Database& database)
{
    ProblemRepository repository(database);
    require(repository.seedIfEmpty(), "Could not seed built-in problems");

    const QVector<Problem> problems = repository.allProblems();
    require(problems.size() >= 40, "Expected at least 40 built-in problems");
    return problems;
}

Problem findProblem(const QVector<Problem>& problems, const QString& id)
{
    for (const Problem& problem : problems) {
        if (problem.id == id) {
            return problem;
        }
    }
    return {};
}

void testSeededProblemFormatting(const Problem& twoSum)
{
    require(twoSum.examples.first().contains('\n'), "Seeded example did not contain a real newline");
    require(!twoSum.examples.first().contains(QStringLiteral("\\n")), "Seeded example contains literal backslash-n");
    require(twoSum.cppStarterCode.contains('\n'), "Seeded C++ starter did not contain a real newline");
    require(!twoSum.cppStarterCode.contains(QStringLiteral("\\n")), "Seeded C++ starter contains literal backslash-n");
    require(twoSum.sampleTests.first().input.contains('\n'), "Seeded sample input did not contain a real newline");
    require(!twoSum.sampleTests.first().input.contains(QStringLiteral("\\n")), "Seeded sample input contains literal backslash-n");
}

void testSeededProblemHiddenCoverage(const QVector<Problem>& problems)
{
    for (const Problem& problem : problems) {
        require(problem.hiddenTests.size() >= 12,
                "Expected at least twelve hidden judge tests for " + problem.title);
        for (const TestCase& test : problem.hiddenTests) {
            require(test.hidden, "Hidden test flag was not set for " + problem.title + " / " + test.name);
            require(!test.name.trimmed().isEmpty(), "Hidden test name was empty for " + problem.title);
            require(!test.expectedOutput.contains(QStringLiteral("\\n")),
                    "Hidden expected output contains literal backslash-n for " + problem.title);
        }
    }

    const Problem palindrome = findProblem(problems, "valid-palindrome");
    require(!palindrome.id.isEmpty(), "Could not load valid-palindrome problem");
    bool catchesTokenOnlyTrue = false;
    bool catchesTokenOnlyFalse = false;
    for (const TestCase& test : palindrome.hiddenTests) {
        if (test.input == "ab a\n" && Sandbox::normalizeOutput(test.expectedOutput) == "true") {
            catchesTokenOnlyTrue = true;
        }
        if (test.input == "a b\n" && Sandbox::normalizeOutput(test.expectedOutput) == "false") {
            catchesTokenOnlyFalse = true;
        }
    }
    require(catchesTokenOnlyTrue, "Valid Palindrome hidden tests should catch token-only reads that return false");
    require(catchesTokenOnlyFalse, "Valid Palindrome hidden tests should catch token-only reads that return true");

    const Problem subsets = findProblem(problems, "subsets");
    require(!subsets.id.isEmpty(), "Could not load subsets problem");
    bool hasLeadingEmptySubsetCase = false;
    for (const TestCase& test : subsets.hiddenTests) {
        if (test.expectedOutput.startsWith('\n')) {
            hasLeadingEmptySubsetCase = true;
            break;
        }
    }
    require(hasLeadingEmptySubsetCase, "Subsets hidden tests should require the empty subset output line");
}

void testStarterCodeSyntax(const QVector<Problem>& problems)
{
    ExecutionConfig cppConfig;
    cppConfig.compilerPath = qEnvironmentVariable("CXX", "clang++");
    cppConfig.compileTimeoutMs = 10000;
    cppConfig.runTimeoutMs = 1000;

    ExecutionConfig pythonConfig;
    pythonConfig.pythonPath = qEnvironmentVariable("PYTHON", "python3");
    pythonConfig.runTimeoutMs = 1000;

    CppRunner cppRunner;
    PythonRunner pythonRunner;

    for (const Problem& problem : problems) {
        if (!problem.cppStarterCode.trimmed().isEmpty()) {
            const ExecutionResult cpp = cppRunner.run(problem.cppStarterCode, problem, cppConfig, false);
            require(cpp.compiled, "C++ starter did not compile for " + problem.title + ":\n" + cpp.compilerStderr);
            require(cpp.ran, "C++ starter executable did not run for " + problem.title);
        }

        if (!problem.pythonStarterCode.trimmed().isEmpty()) {
            const ExecutionResult python = pythonRunner.run(problem.pythonStarterCode, problem, pythonConfig, false);
            require(python.ran, "Python starter did not run for " + problem.title);
            require(python.runtimeStderr.trimmed().isEmpty(),
                    "Python starter produced stderr for " + problem.title + ":\n" + python.runtimeStderr);
        }
    }
}

void testPromptAndHintLoading(const Problem& problem)
{
    require(PromptBuilder::systemPromptForMode("Interview").contains("strict technical interviewer"),
            "Interview system prompt did not load from resources");
    require(PromptBuilder::systemPromptForMode("Interview").contains("expert TypeScript developer"),
            "Interview system prompt did not include the TypeScript-to-C++ learner profile");
    require(PromptBuilder::systemPromptForMode("Interview").contains("answer directly first"),
            "Interview system prompt should answer concrete code questions directly");
    require(PromptBuilder::systemPromptForMode("Learn").contains("STL syntax, types, and language features"),
            "Learn system prompt did not emphasize concrete C++ syntax and types");
    require(PromptBuilder::systemPromptForMode("Learn").contains("DSA tutor"),
            "Learn system prompt did not load from resources");
    const QString problemContext = PromptBuilder::problemContext(problem, "Interview", 2);
    require(problemContext.contains(problem.title),
            "Problem context omitted problem title");
    require(problemContext.contains("expert TypeScript developer"),
            "Problem context omitted learner profile");
    require(problemContext.contains("Visible sample stdin/stdout tests"),
            "Problem context omitted visible sample tests");
    require(problemContext.contains("C++ craft note"),
            "Problem context omitted C++ craft guidance");
    require(problemContext.contains("answer it directly first"),
            "Problem context did not require direct answers for concrete code questions");
    require(problemContext.contains("Do not use LaTeX"),
            "Problem context did not discourage LaTeX delimiters");
    const QString feedbackContext = PromptBuilder::feedbackContext(problem,
                                                                   "int main() {}",
                                                                   "C++",
                                                                   "Failed hidden test",
                                                                   "O(n)",
                                                                   "O(1)");
    require(feedbackContext.contains(problem.statement), "Feedback context omitted problem statement");
    require(feedbackContext.contains("stdin/stdout"), "Feedback context did not clarify local input format");
    require(feedbackContext.contains("Do not criticize"), "Feedback context did not guard against LeetCode format confusion");
    require(feedbackContext.contains("Ground every correctness claim"), "Feedback context did not require grounded correctness feedback");
    require(feedbackContext.contains("Give real explanations"), "Feedback context did not request concrete explanations");
    require(feedbackContext.contains("early return"), "Feedback context did not protect valid early-exit logic");
    require(feedbackContext.contains("All logic is correct"), "Feedback context did not force concise passing correctness feedback");
    require(feedbackContext.contains("Do not restate"), "Feedback context did not discourage repetitive algorithm restatement");
    require(feedbackContext.contains("Submitted complexity"), "Feedback context omitted submitted complexity");
    require(feedbackContext.contains("Complexity verdict format"), "Feedback context omitted required complexity verdict format");
    require(feedbackContext.contains("Time: correct or not correct. Space: correct or not correct"),
            "Feedback context did not require clear time/space correctness wording");
    require(feedbackContext.contains("Always echo the submitted time and submitted space"),
            "Feedback context did not require echoing submitted complexity");
    require(feedbackContext.contains("Always state plainly whether submitted time is correct"),
            "Feedback context did not require plain time/space verdicts");
    require(feedbackContext.contains("actual asymptotic"), "Feedback context did not request code-aware complexity feedback");
    require(feedbackContext.contains("Do not use generic Big O checklist"), "Feedback context did not ban generic complexity checklist feedback");
    require(feedbackContext.contains("STL API choice"), "Feedback context omitted STL/API guidance");
    require(feedbackContext.contains("TypeScript mental model"), "Feedback context omitted TypeScript comparison guidance");
    require(feedbackContext.contains("Do not use LaTeX"), "Feedback context did not discourage LaTeX delimiters");
    require(HintLadder::hintFor(problem, "Interview", 6).contains("high dependency"),
            "Interview full-solution hint did not warn about dependency");
}

void testComplexityAndSandbox(const Problem& problem)
{
    const ComplexityReport correct = ComplexityAnalyzer::analyze(problem, "O(n)", "O(n)");
    require(correct.isTimeCorrect, "Expected O(n) time answer to be accepted for Two Sum");
    require(correct.isSpaceCorrect, "Expected O(n) space answer to be accepted for Two Sum");

    const ComplexityReport missing = ComplexityAnalyzer::analyze(problem, "", "");
    require(missing.feedback.contains("missing", Qt::CaseInsensitive), "Missing Big O answer did not produce guidance");

    require(Sandbox::normalizeOutput(" 1 2 \r\n\n") == "1 2", "Output normalization failed");
    require(Sandbox::normalizeOutput("\n1\n") == "\n1", "Output normalization should preserve meaningful leading blank lines");
    require(Sandbox::preview(QString(300, 'x'), 20).endsWith("\n..."), "Sandbox preview did not truncate");
}

void testStorage(Database& database, const Problem& problem)
{
    ProblemRepository problemRepository(database);
    AttemptRepository attempts(database);
    ReviewRepository reviews(database);
    SolutionRepository solutions(database);

    Problem custom;
    custom.id = "custom-smoke-problem";
    custom.title = "Custom Smoke Problem";
    custom.difficulty = "Medium";
    custom.tags = {"Custom", "Array"};
    custom.statement = "Read n and print n.";
    custom.examples = {"Input:\n7\nOutput:\n7"};
    custom.constraints = {"0 <= n <= 100"};
    custom.cppStarterCode = "int main() {\n    return 0;\n}\n";
    custom.pythonStarterCode = "print(0)\n";
    custom.sampleTests = {TestCase {"sample", "7\n", "7\n", false}};
    custom.hiddenTests = {TestCase {"hidden", "0\n", "0\n", true}};
    custom.expectedTimeComplexity = "O(1)";
    custom.expectedSpaceComplexity = "O(1)";
    custom.primaryPattern = "Custom parsing";
    custom.teachingNotes = {"Custom local problem"};
    require(problemRepository.saveProblem(custom), "Could not save custom problem");
    const Problem loadedCustom = problemRepository.problemById(custom.id);
    require(loadedCustom.id == custom.id, "Custom problem was not returned by id");
    require(loadedCustom.sampleTests.size() == 1, "Custom problem sample tests were not preserved");
    require(loadedCustom.hiddenTests.size() == 1 && loadedCustom.hiddenTests.first().hidden,
            "Custom problem hidden tests were not preserved");
    require(loadedCustom.cppStarterCode.contains('\n'), "Custom problem starter code newlines were not preserved");

    Attempt attempt;
    attempt.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    attempt.problemId = problem.id;
    attempt.language = "C++";
    attempt.code = twoSumCppSolution();
    attempt.mode = "Interview";
    attempt.elapsedSeconds = 120;
    attempt.runCount = 2;
    attempt.hintLevelUsed = 1;
    attempt.passedSampleTests = true;
    attempt.passedHiddenTests = true;
    attempt.compiled = true;
    attempt.ran = true;
    attempt.timedOut = false;
    attempt.executionElapsedMs = 42;
    attempt.userTimeComplexity = "O(n)";
    attempt.userSpaceComplexity = "O(n)";
    attempt.compilerStdout = "";
    attempt.compilerStderr = "";
    attempt.runtimeStdout = "0 1\n";
    attempt.runtimeStderr = "";
    attempt.testResultsJson = R"JSON([{"name":"sample","passed":true,"elapsed_ms":3}])JSON";
    attempt.codeMetricsJson = R"JSON({"lines":24,"non_empty_lines":20,"include_count":3})JSON";
    attempt.aiFeedback = "Smoke test feedback";
    attempt.createdAt = QDateTime::currentDateTimeUtc();
    require(attempts.save(attempt), "Could not save attempt");
    require(attempts.totalAttempts() == 1, "Attempt total did not update");
    require(attempts.solvedCount() == 1, "Solved count did not update");
    require(attempts.solvedProblemIds().contains(problem.id), "Solved problem id was not returned");
    require(int(attempts.averageSolveSeconds()) == 120, "Average solve time did not update");
    const QVector<Attempt> recentAttempts = attempts.recentForProblem(problem.id);
    require(recentAttempts.size() == 1, "Recent attempts query did not return saved attempt");
    require(recentAttempts.first().code == attempt.code, "Saved attempt code was not preserved");
    require(recentAttempts.first().executionElapsedMs == 42, "Execution elapsed time was not preserved");
    require(recentAttempts.first().testResultsJson.contains("elapsed_ms"), "Test timing JSON was not preserved");
    require(recentAttempts.first().codeMetricsJson.contains("include_count"), "Code metrics JSON was not preserved");

    SolutionSnapshot draft;
    draft.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    draft.problemId = problem.id;
    draft.language = "C++";
    draft.mode = "Interview";
    draft.code = twoSumCppSolution();
    draft.source = "autosave";
    draft.elapsedSeconds = 10;
    draft.runCount = 0;
    draft.hintLevelUsed = 0;
    draft.codeMetricsJson = R"JSON({"lines":24})JSON";
    draft.createdAt = QDateTime::currentDateTimeUtc().addSecs(-2);
    draft.updatedAt = draft.createdAt;
    require(solutions.save(draft), "Could not autosave solution draft");

    SolutionSnapshot sameCodeRun = draft;
    sameCodeRun.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    sameCodeRun.source = "run";
    sameCodeRun.runCount = 1;
    sameCodeRun.updatedAt = QDateTime::currentDateTimeUtc().addSecs(-1);
    require(solutions.save(sameCodeRun), "Could not update existing solution snapshot");
    require(solutions.recentForProblem(problem.id).size() == 1, "Duplicate code snapshot should have been coalesced");

    SolutionSnapshot variant = draft;
    variant.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    variant.code += "\n// alternate variant\n";
    variant.codeHash = "";
    variant.source = "autosave";
    variant.updatedAt = QDateTime::currentDateTimeUtc();
    require(solutions.save(variant), "Could not save second solution variant");
    require(solutions.recentForProblem(problem.id).size() == 2, "Solution variants were not both preserved");

    const SolutionSnapshot latest = solutions.latestForProblemLanguage(problem.id, "C++");
    require(latest.code.contains("alternate variant"), "Latest solution draft was not returned for resume");

    const QVector<ReviewCard> generated = reviews.generateCards(problem, attempt);
    require(generated.size() >= 3, "Review generation produced too few cards");
    require(generated.first().front.contains(problem.title), "Generated review card omitted problem title");

    ReviewCard due;
    due.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    due.problemId = problem.id;
    due.type = "syntax";
    due.front = "What is unordered_map average lookup?";
    due.back = "O(1) average.";
    due.intervalDays = 1;
    due.easeFactor = 250;
    due.dueDate = QDate::currentDate();
    due.createdAt = QDateTime::currentDateTimeUtc();
    require(reviews.save(due), "Could not save due review card");
    require(!reviews.dueCards().isEmpty(), "Due review card was not returned");
}

void testProblemPanelProgrammaticSelection(const QVector<Problem>& problems)
{
    require(problems.size() >= 2, "Need at least two problems for ProblemPanel selection test");

    ProblemPanel panel;
    panel.setProblems({problems.at(0), problems.at(1)});

    int emittedSelections = 0;
    QObject::connect(&panel, &ProblemPanel::problemSelected, [&emittedSelections](const Problem&) {
        ++emittedSelections;
    });

    panel.setCurrentProblem(problems.at(1));
    require(panel.currentProblem().id == problems.at(1).id, "ProblemPanel current problem did not update programmatically");

    auto* selector = panel.findChild<QComboBox*>();
    require(selector != nullptr, "ProblemPanel selector was not available for inspection");
    require(selector->currentData().toString() == problems.at(1).id, "ProblemPanel selector did not move to programmatic problem");

    auto* details = panel.findChild<QTextBrowser*>();
    require(details != nullptr, "ProblemPanel details were not available for inspection");
    require(details->toPlainText().contains(problems.at(1).title), "ProblemPanel details did not render programmatic problem");
    require(emittedSelections == 0, "Programmatic ProblemPanel selection should not re-emit problemSelected");

    panel.setSolvedProblemIds(QSet<QString> {problems.at(1).id});
    require(selector->itemText(0).startsWith(problems.at(0).title), "Unsolved problem should not be marked solved");
    require(selector->itemText(1).contains(QStringLiteral("✓")), "Solved problem should be marked in selector");
    require(selector->itemText(1).contains(problems.at(1).title), "Solved selector item should keep problem title");
}

void testDashboardSolvedProblemList(const QVector<Problem>& problems)
{
    require(problems.size() >= 2, "Need at least two problems for dashboard solved-list test");

    DashboardPanel panel;
    panel.setStats(2, 3, 90, 1.5, 4);
    panel.setSolvedProblems({problems.at(0), problems.at(1)});

    auto* solvedList = panel.findChild<QTextBrowser*>();
    require(solvedList != nullptr, "Dashboard solved list was not available for inspection");
    const QString text = solvedList->toPlainText();
    require(text.contains(problems.at(0).title), "Dashboard solved list omitted first solved problem");
    require(text.contains(problems.at(1).title), "Dashboard solved list omitted second solved problem");
}

void testCppRunner(const Problem& problem)
{
    ExecutionConfig config;
    config.compilerPath = qEnvironmentVariable("CXX", "clang++");
    config.compileTimeoutMs = 10000;
    config.runTimeoutMs = 1000;

    CppRunner runner;
    const ExecutionResult passing = runner.run(twoSumCppSolution(), problem, config, true);
    require(passing.compiled, "C++ solution did not compile: " + passing.compilerStderr);
    require(passing.ran, "C++ solution did not run");
    require(passing.passed, "C++ solution did not pass sample and hidden tests");
    require(passing.testResults.size() == problem.sampleTests.size() + problem.hiddenTests.size(),
            "C++ runner did not execute all selected tests");

    const ExecutionResult compileError = runner.run("int main() {", problem, config, false);
    require(!compileError.compiled, "Invalid C++ unexpectedly compiled");
    require(!compileError.compilerStderr.trimmed().isEmpty(), "Compile error did not include stderr");

    ExecutionConfig defaultStandardConfig;
    defaultStandardConfig.compilerPath = config.compilerPath;
    defaultStandardConfig.runTimeoutMs = 1000;
    const ExecutionResult cxx20Api = runner.run(R"CPP(
#include <unordered_map>
int main() {
    std::unordered_map<int, int> indexByValue;
    return indexByValue.contains(42) ? 1 : 0;
}
)CPP",
                                               problem,
                                               defaultStandardConfig,
                                               false);
    require(cxx20Api.compiled, "Default C++ standard did not compile unordered_map::contains: " + cxx20Api.compilerStderr);

    ExecutionConfig missingCompiler = config;
    missingCompiler.compilerPath = "/definitely/not/a/compiler";
    const ExecutionResult missing = runner.run(twoSumCppSolution(), problem, missingCompiler, false);
    require(!missing.compiled, "Missing compiler unexpectedly compiled");
    require(missing.compilerStderr.contains("failed to start", Qt::CaseInsensitive),
            "Missing compiler error was not clear");

    ExecutionConfig timeoutConfig = config;
    timeoutConfig.runTimeoutMs = 200;
    const QString looping = R"CPP(
int main() {
    volatile int value = 0;
    while (true) {
        ++value;
    }
}
)CPP";
    const ExecutionResult timedOut = runner.run(looping, problem, timeoutConfig, false);
    require(timedOut.compiled, "Timeout fixture did not compile");
    require(timedOut.timedOut, "Infinite C++ program did not time out");
    require(!timedOut.passed, "Timed-out C++ run unexpectedly passed");
}

void testPythonRunner(const Problem& problem)
{
    ExecutionConfig config;
    config.pythonPath = qEnvironmentVariable("PYTHON", "python3");
    config.runTimeoutMs = 1000;

    PythonRunner runner;
    const ExecutionResult passing = runner.run(twoSumPythonSolution(), problem, config, true);
    require(passing.compiled, "Python runner did not mark syntax path as compiled");
    require(passing.ran, "Python solution did not run");
    require(passing.passed, "Python solution did not pass sample and hidden tests");

    const ExecutionResult syntaxError = runner.run("def broken(:\n    pass\n", problem, config, false);
    require(!syntaxError.passed, "Invalid Python unexpectedly passed");
    require(!syntaxError.runtimeStderr.trimmed().isEmpty(), "Python syntax error did not include stderr");
}

void testCodeEditorSmartEditing()
{
    CodeEditor editor;
    editor.setLanguage("C++");
    require(editor.lineWrapMode() == QPlainTextEdit::WidgetWidth, "Code editor should soft-wrap long lines");
    require(editor.horizontalScrollBarPolicy() == Qt::ScrollBarAlwaysOff, "Soft wrap should hide horizontal scrolling");
    auto* gutter = editor.findChild<QWidget*>("line-number-area");
    require(gutter != nullptr, "Code editor line-number gutter was not available for inspection");
    const QFontMetrics gutterMetrics(gutter->font());
    require(gutterMetrics.horizontalAdvance(QLatin1Char('1')) == gutterMetrics.horizontalAdvance(QLatin1Char('8')),
            "Line-number gutter should use a fixed-width font");

    editor.setPlainText("int main() {\n    return missing;\n}\n");
    editor.setCompilerDiagnostics("/tmp/Structure/main.cpp:2:12: error: use of undeclared identifier 'missing'\n");
    require(editor.diagnosticCount() == 1, "Compiler diagnostic was not tracked");
    require(editor.diagnosticMessageForLine(2).contains("missing"), "Compiler diagnostic was not attached to the source line");
    sendKey(editor, Qt::Key_Space, " ");
    require(editor.diagnosticCount() == 0, "Compiler diagnostics should clear after editing");

    editor.setPlainText("");
    sendKey(editor, Qt::Key_ParenLeft, "(");
    require(editor.toPlainText() == "()", "Opening paren did not insert matching closer");
    require(editor.textCursor().position() == 1, "Opening paren did not leave cursor inside pair");
    sendKey(editor, Qt::Key_ParenRight, ")");
    require(editor.toPlainText() == "()", "Closing paren over existing closer changed text");
    require(editor.textCursor().position() == 2, "Closing paren did not skip over existing closer");

    QTextCursor cursor = editor.textCursor();
    editor.setPlainText("");
    sendKey(editor, Qt::Key_BraceLeft, "{");
    require(editor.toPlainText() == "{}", "Fresh opening brace should insert matching closer");
    require(editor.textCursor().position() == 1, "Fresh opening brace should leave cursor inside pair");

    editor.setPlainText("int main()\n}\n");
    cursor = editor.textCursor();
    cursor.setPosition(QStringLiteral("int main()").size());
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_BraceLeft, "{");
    require(editor.toPlainText() == "int main(){\n}\n",
            "Opening brace should not auto-insert a duplicate closer when a matching brace already exists later");
    require(editor.textCursor().position() == QStringLiteral("int main(){").size(),
            "Opening brace before an existing closer should leave cursor after the typed brace");

    editor.setPlainText("int main() {\n    vector<int> xs = \n}\n");
    cursor = editor.textCursor();
    cursor.setPosition(editor.toPlainText().indexOf('\n'));
    cursor.movePosition(QTextCursor::NextBlock);
    cursor.movePosition(QTextCursor::EndOfBlock);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_BraceLeft, "{");
    require(editor.toPlainText() == "int main() {\n    vector<int> xs = {}\n}\n",
            "Opening brace should still auto-pair when the later brace closes an outer block");
    require(editor.textCursor().position() == editor.toPlainText().indexOf("{}") + 1,
            "Auto-paired inner brace should leave cursor inside the inserted pair");

    editor.setPlainText("outer(inner()");
    cursor = editor.textCursor();
    cursor.setPosition(editor.toPlainText().size() - 1);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_ParenRight, ")");
    require(editor.toPlainText() == "outer(inner())",
            "Closing paren should insert when one existing closer cannot balance earlier open parens");
    require(editor.textCursor().position() == editor.toPlainText().size() - 1,
            "Inserted closing paren should leave cursor before the original closer");

    editor.setPlainText("outer(inner())");
    cursor = editor.textCursor();
    cursor.setPosition(editor.toPlainText().size() - 2);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_ParenRight, ")");
    require(editor.toPlainText() == "outer(inner())",
            "Closing paren should skip when existing closers already balance earlier open parens");
    require(editor.textCursor().position() == editor.toPlainText().size() - 1,
            "Balanced closing paren skip should move cursor over the current closer");

    editor.setPlainText("x + y");
    cursor = editor.textCursor();
    cursor.setPosition(0);
    cursor.setPosition(editor.toPlainText().size(), QTextCursor::KeepAnchor);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_ParenLeft, "(");
    require(editor.toPlainText() == "(x + y)", "Opening paren should wrap selected text");
    require(editor.textCursor().position() == editor.toPlainText().size() - 1,
            "Wrapping selected text should leave cursor before the inserted closer");

    editor.setPlainText("#include ");
    cursor = editor.textCursor();
    cursor.movePosition(QTextCursor::End);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Less, "<");
    require(editor.toPlainText() == "#include <>", "Include angle opener should insert matching closer");
    require(editor.textCursor().position() == editor.toPlainText().size() - 1,
            "Include angle opener should leave cursor inside the pair");
    editor.insertPlainText("vector");
    sendKey(editor, Qt::Key_Greater, ">");
    require(editor.toPlainText() == "#include <vector>", "Include angle closer should skip existing closer");
    require(editor.textCursor().position() == editor.toPlainText().size(),
            "Include angle closer should move cursor after the existing closer");

    editor.setPlainText("if (a ");
    cursor = editor.textCursor();
    cursor.movePosition(QTextCursor::End);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Less, "<");
    require(editor.toPlainText() == "if (a <", "Less-than operator should not auto-pair outside include directives");

    editor.setPlainText("/");
    cursor = editor.textCursor();
    cursor.movePosition(QTextCursor::End);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Asterisk, "*");
    require(editor.toPlainText() == "/*  */", "Typing /* should complete a block comment");
    require(editor.textCursor().position() == 3, "Block comment completion should place cursor inside the comment");

    editor.setPlainText("{}");
    cursor = editor.textCursor();
    cursor.setPosition(1);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Return);
    require(editor.toPlainText() == "{\n    \n}", "Return inside braces did not split and indent pair");
    require(editor.textCursor().position() == 6, "Return inside braces did not place cursor on indented line");

    editor.setPlainText("    if (x) {");
    cursor = editor.textCursor();
    cursor.movePosition(QTextCursor::End);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Return);
    require(editor.toPlainText() == "    if (x) {\n        ", "Return after block opener did not preserve and increase indent");

    editor.setPlainText("    case 1:");
    cursor = editor.textCursor();
    cursor.movePosition(QTextCursor::End);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Return);
    require(editor.toPlainText() == "    case 1:\n        ", "Return after a C++ case label should indent the next line");

    editor.setPlainText("    ");
    cursor = editor.textCursor();
    cursor.movePosition(QTextCursor::End);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_BraceRight, "}");
    require(editor.toPlainText() == "}", "Typing } on a blank indented line should outdent first");
    require(editor.textCursor().position() == 1, "Outdented closing brace should leave cursor after the brace");

    editor.setPlainText("()");
    cursor = editor.textCursor();
    cursor.setPosition(1);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Backspace);
    require(editor.toPlainText().isEmpty(), "Backspace inside empty pair did not delete both delimiters");

    editor.setPlainText("        value");
    cursor = editor.textCursor();
    cursor.setPosition(8);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Backspace);
    require(editor.toPlainText() == "    value", "Backspace in leading indentation should remove one tab stop");
    require(editor.textCursor().position() == 4, "Smart indentation backspace should keep cursor at the new tab stop");

    editor.setPlainText("value");
    cursor = editor.textCursor();
    cursor.movePosition(QTextCursor::End);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Apostrophe, "'");
    require(editor.toPlainText() == "value'", "Apostrophe after a word should not auto-pair");
}

void testCodeEditorLineShortcuts()
{
    CodeEditor editor;
    editor.setLanguage("C++");

    editor.setPlainText("int a = 1;\nint b = 2;\n");
    QTextCursor cursor = editor.textCursor();
    cursor.setPosition(0);
    cursor.setPosition(editor.toPlainText().indexOf("int b = 2;") + QString("int b = 2;").size(), QTextCursor::KeepAnchor);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Slash, "/", Qt::ControlModifier);
    require(editor.toPlainText() == "// int a = 1;\n// int b = 2;\n", "Command slash did not comment selected C++ lines");
    sendKey(editor, Qt::Key_Slash, "/", Qt::ControlModifier);
    require(editor.toPlainText() == "int a = 1;\nint b = 2;\n", "Command slash did not uncomment selected C++ lines");

    editor.setPlainText("int main();");
    cursor = editor.textCursor();
    cursor.movePosition(QTextCursor::End);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Slash, "/", Qt::MetaModifier);
    require(editor.toPlainText() == "// int main();", "Meta slash did not comment the current C++ line");
    sendKey(editor, Qt::Key_Slash, "/", Qt::MetaModifier);
    require(editor.toPlainText() == "int main();", "Meta slash did not uncomment the current C++ line");

    editor.setLanguage("Python");
    editor.setPlainText("x = 1\nprint(x)\n");
    cursor = editor.textCursor();
    cursor.setPosition(0);
    cursor.setPosition(editor.toPlainText().indexOf("print(x)") + QString("print(x)").size(), QTextCursor::KeepAnchor);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Slash, "/", Qt::ControlModifier);
    require(editor.toPlainText() == "# x = 1\n# print(x)\n", "Command slash did not use Python comment prefix");

    editor.setLanguage("C++");
    editor.setPlainText("if (x) {\nreturn 0;\n}\n");
    cursor = editor.textCursor();
    cursor.setPosition(0);
    cursor.setPosition(editor.toPlainText().indexOf("}"), QTextCursor::KeepAnchor);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Tab);
    require(editor.toPlainText() == "    if (x) {\n    return 0;\n}\n", "Tab did not indent selected lines");
    sendKey(editor, Qt::Key_Backtab, "", Qt::ShiftModifier);
    require(editor.toPlainText() == "if (x) {\nreturn 0;\n}\n", "Shift-Tab did not unindent selected lines");

    editor.setPlainText("value\n");
    cursor = editor.textCursor();
    cursor.setPosition(2);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_BracketRight, "]", Qt::ControlModifier);
    require(editor.toPlainText() == "    value\n", "Command bracket-right did not indent current line");
    sendKey(editor, Qt::Key_BracketLeft, "[", Qt::ControlModifier);
    require(editor.toPlainText() == "value\n", "Command bracket-left did not unindent current line");

    editor.setPlainText("      partial\n        full\n");
    cursor = editor.textCursor();
    cursor.setPosition(6);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Backtab, "", Qt::ShiftModifier);
    require(editor.toPlainText() == "    partial\n        full\n", "Shift-Tab should outdent to the previous 4-space tab stop");
    cursor = editor.textCursor();
    cursor.setPosition(editor.toPlainText().indexOf("full"));
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Backtab, "", Qt::ShiftModifier);
    require(editor.toPlainText() == "    partial\n    full\n", "Shift-Tab should remove one full indentation level");
}

void testCodeEditorMoveAndCopyLineShortcuts()
{
    CodeEditor editor;
    editor.setLanguage("C++");

    editor.setPlainText("alpha\nbeta\ngamma");
    QTextCursor cursor = editor.textCursor();
    cursor.setPosition(editor.toPlainText().indexOf("beta") + 2);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Down, "", Qt::AltModifier);
    require(editor.toPlainText() == "alpha\ngamma\nbeta", "Option-Down should move the current line down");
    require(editor.textCursor().blockNumber() == 2, "Option-Down should keep the cursor on the moved line");
    sendKey(editor, Qt::Key_Up, "", Qt::AltModifier);
    require(editor.toPlainText() == "alpha\nbeta\ngamma", "Option-Up should move the current line up");
    require(editor.textCursor().blockNumber() == 1, "Option-Up should keep the cursor on the moved line");

    editor.setPlainText("one\ntwo\nthree\nfour");
    cursor = editor.textCursor();
    const int twoStart = editor.toPlainText().indexOf("two");
    const int threeEnd = editor.toPlainText().indexOf("three") + QString("three").size();
    cursor.setPosition(twoStart);
    cursor.setPosition(threeEnd, QTextCursor::KeepAnchor);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Up, "", Qt::AltModifier);
    require(editor.toPlainText() == "two\nthree\none\nfour", "Option-Up should move selected lines up together");
    require(editor.textCursor().selectedText().contains("two"), "Moved multi-line selection should stay selected");
    sendKey(editor, Qt::Key_Down, "", Qt::AltModifier);
    require(editor.toPlainText() == "one\ntwo\nthree\nfour", "Option-Down should move selected lines down together");

    editor.setPlainText("alpha\nbeta\ngamma");
    cursor = editor.textCursor();
    cursor.setPosition(editor.toPlainText().indexOf("beta") + 1);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Down, "", Qt::AltModifier | Qt::ShiftModifier);
    require(editor.toPlainText() == "alpha\nbeta\nbeta\ngamma", "Shift-Option-Down should copy the current line down");
    require(editor.textCursor().blockNumber() == 2, "Shift-Option-Down should move the cursor to the copied line");

    editor.setPlainText("one\ntwo\nthree\nfour");
    cursor = editor.textCursor();
    cursor.setPosition(editor.toPlainText().indexOf("two"));
    cursor.setPosition(editor.toPlainText().indexOf("three") + QString("three").size(), QTextCursor::KeepAnchor);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Up, "", Qt::AltModifier | Qt::ShiftModifier);
    require(editor.toPlainText() == "one\ntwo\nthree\ntwo\nthree\nfour", "Shift-Option-Up should copy selected lines above the selection");
    require(editor.textCursor().selectedText().contains("two"), "Copied multi-line selection should stay selected");

    editor.setPlainText("alpha\nbeta\ngamma");
    cursor = editor.textCursor();
    cursor.setPosition(editor.toPlainText().indexOf("beta") + 1);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_K, "k", Qt::MetaModifier | Qt::ShiftModifier);
    require(editor.toPlainText() == "alpha\ngamma", "Cmd-Shift-K should delete the current line");

    editor.setPlainText("one\ntwo\nthree\nfour");
    cursor = editor.textCursor();
    cursor.setPosition(editor.toPlainText().indexOf("two"));
    cursor.setPosition(editor.toPlainText().indexOf("three") + QString("three").size(), QTextCursor::KeepAnchor);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_K, "k", Qt::MetaModifier | Qt::ShiftModifier);
    require(editor.toPlainText() == "one\nfour", "Cmd-Shift-K should delete selected lines");

    editor.setPlainText("alpha\nbeta\ngamma");
    cursor = editor.textCursor();
    cursor.setPosition(editor.toPlainText().indexOf("beta") + 1);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_L, "l", Qt::MetaModifier);
    require(editor.textCursor().selectedText().contains("beta"), "Cmd-L should select the current line");
}

void testCodeEditorCompletionKeyBehavior()
{
    if (QApplication::screens().isEmpty()) {
        return;
    }

    CodeEditor editor;
    editor.resize(480, 240);
    editor.show();
    editor.setLanguage("C++");

    editor.setPlainText("alpha\nve");
    QTextCursor cursor = editor.textCursor();
    cursor.movePosition(QTextCursor::End);
    editor.setTextCursor(cursor);
    showCompletionPopup(editor, "ve");
    sendKey(editor, Qt::Key_Up);
    require(!editorCompleter(editor)->popup()->isVisible(), "Up arrow should dismiss completion popup");
    require(editor.textCursor().blockNumber() == 0, "Up arrow should move editor cursor to the previous line");

    editor.setPlainText("ve\nomega");
    cursor = editor.textCursor();
    cursor.setPosition(2);
    editor.setTextCursor(cursor);
    showCompletionPopup(editor, "ve");
    sendWidgetKey(*editorCompleter(editor)->popup(), Qt::Key_Down);
    require(!editorCompleter(editor)->popup()->isVisible(), "Down arrow handled by completion popup should dismiss it");
    require(editor.textCursor().blockNumber() == 1, "Down arrow handled by completion popup should move editor cursor to the next line");

    editor.setPlainText("ve");
    cursor = editor.textCursor();
    cursor.movePosition(QTextCursor::End);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_I, "i", Qt::MetaModifier);
    QApplication::processEvents();
    require(editorCompleter(editor)->popup()->isVisible(), "Cmd-I should trigger autocomplete suggestions");
    editorCompleter(editor)->popup()->hide();

    editor.setPlainText("ve");
    cursor = editor.textCursor();
    cursor.movePosition(QTextCursor::End);
    editor.setTextCursor(cursor);
    sendKey(editor, Qt::Key_Space, " ", Qt::ControlModifier);
    QApplication::processEvents();
    require(editorCompleter(editor)->popup()->isVisible(), "Ctrl-Space should still trigger autocomplete suggestions when macOS delivers it");
    editorCompleter(editor)->popup()->hide();

    editor.setPlainText("ve");
    cursor = editor.textCursor();
    cursor.movePosition(QTextCursor::End);
    editor.setTextCursor(cursor);
    showCompletionPopup(editor, "ve");
    sendKey(editor, Qt::Key_Return);
    require(!editorCompleter(editor)->popup()->isVisible(), "Return should dismiss completion popup after accepting");
    require(editor.toPlainText() == "vector<int>", "Return should accept the current completion");

    editor.setPlainText("ve");
    cursor = editor.textCursor();
    cursor.movePosition(QTextCursor::End);
    editor.setTextCursor(cursor);
    showCompletionPopup(editor, "ve");
    sendKey(editor, Qt::Key_Escape);
    require(!editorCompleter(editor)->popup()->isVisible(), "Escape should dismiss completion popup");
    require(editor.toPlainText() == "ve", "Escape should not edit text while dismissing completion");
}

void testCodeEditorSyntaxHighlighting()
{
    CodeEditor editor;
    editor.setLanguage("C++");

    const QString code = "#include <algorithm>\n"
                         "#include <deque>\n"
                         "if (seen.count(need)) {\n"
                         "    deque<int> window;\n"
                         "}\n";
    editor.setPlainText(code);

    const QString algorithmLine = "#include <algorithm>";
    const QString dequeIncludeLine = "#include <deque>";
    const QColor algorithmHeader = explicitColorAt(editor, 0, algorithmLine.indexOf("algorithm"));
    const QColor dequeHeader = explicitColorAt(editor, 1, dequeIncludeLine.indexOf("deque"));
    require(algorithmHeader.isValid(), "Include header was not highlighted");
    require(algorithmHeader == dequeHeader, "Different include headers should share the same header color");

    const QString typeLine = "    deque<int> window;";
    const QColor dequeType = explicitColorAt(editor, 3, typeLine.indexOf("deque"));
    require(dequeType.isValid(), "STL type was not highlighted in code");
    require(dequeType != dequeHeader, "STL type color should be distinct from include header color");

    const QString controlLine = "if (seen.count(need)) {";
    const QColor ifKeyword = explicitColorAt(editor, 2, controlLine.indexOf("if"));
    const QColor countFunction = explicitColorAt(editor, 2, controlLine.indexOf("count"));
    require(ifKeyword.isValid() && countFunction.isValid(), "Control flow/function tokens were not highlighted");
    require(ifKeyword != countFunction, "Control-flow keywords should not be colored as function calls");

    const QString blockCommentCode = "int value = 1; /* start\n"
                                     "vector<int> ignored = {1};\n"
                                     "end */\n"
                                     "int after = 2;\n";
    editor.setPlainText(blockCommentCode);

    const QString blockCommentStartLine = "int value = 1; /* start";
    const QString commentedVectorLine = "vector<int> ignored = {1};";
    const QString afterCommentLine = "int after = 2;";
    const QColor blockCommentStart = explicitColorAt(editor, 0, blockCommentStartLine.indexOf("start"));
    const QColor commentedVector = explicitColorAt(editor, 1, commentedVectorLine.indexOf("vector"));
    const QColor afterCommentType = explicitColorAt(editor, 3, afterCommentLine.indexOf("int"));
    require(blockCommentStart.isValid() && commentedVector.isValid(), "Multiline C++ block comments were not highlighted");
    require(commentedVector == blockCommentStart, "C++ block comment formatting should carry across lines");
    require(afterCommentType.isValid() && afterCommentType != blockCommentStart, "C++ highlighting should resume after a block comment closes");

    const QString urlLine = "string url = \"https://example.com\"; // real comment";
    editor.setPlainText(urlLine);
    const QColor urlString = explicitColorAt(editor, 0, urlLine.indexOf("https"));
    const QColor lineComment = explicitColorAt(editor, 0, urlLine.indexOf("// real"));
    require(urlString.isValid() && lineComment.isValid(), "C++ strings and line comments were not highlighted");
    require(urlString != lineComment, "Double slashes inside a C++ string should not start a comment");

    editor.setLanguage("Python");
    const QString pythonCode = "value = \"# not a comment\"\n"
                               "doc = \"\"\"first line\n"
                               "# still a string\n"
                               "done\"\"\"\n"
                               "# real comment\n"
                               "if value:\n"
                               "    print(value)\n";
    editor.setPlainText(pythonCode);

    const QString pythonStringLine = "value = \"# not a comment\"";
    const QString pythonTripleLine = "# still a string";
    const QColor pythonStringHash = explicitColorAt(editor, 0, pythonStringLine.indexOf("# not"));
    const QColor pythonTripleHash = explicitColorAt(editor, 2, pythonTripleLine.indexOf("# still"));
    const QColor pythonCommentHash = explicitColorAt(editor, 4, 0);
    const QColor pythonIfKeyword = explicitColorAt(editor, 5, 0);
    require(pythonStringHash.isValid() && pythonTripleHash.isValid() && pythonCommentHash.isValid(),
            "Python strings and comments were not highlighted");
    require(pythonStringHash == pythonTripleHash, "Python triple-quoted strings should keep string coloring across lines");
    require(pythonStringHash != pythonCommentHash, "Hash marks inside Python strings should not start comments");
    require(pythonIfKeyword.isValid() && pythonIfKeyword != pythonCommentHash, "Python highlighting should resume after a triple-quoted string closes");
}

void testTutorPanelMarkdownRendering()
{
    TutorPanel panel;
    bool hasSendButton = false;
    bool hasHintButton = false;
    for (const QPushButton* button : panel.findChildren<QPushButton*>()) {
        hasSendButton = hasSendButton || (button->objectName() == "SendAction"
            && button->accessibleName() == "Send message"
            && button->text() == QStringLiteral("↑"));
        hasHintButton = hasHintButton || button->text().startsWith("Hint ");
    }
    require(hasSendButton, "Tutor composer should use an icon-only send button");
    require(hasHintButton, "Tutor hint button was not available");
    auto* input = panel.findChild<QLineEdit*>();
    require(input != nullptr, "Tutor input was not available for inspection");
    require(input->minimumHeight() >= 40, "Tutor feedback input should be easy to click");

    panel.appendAssistant("**Bold Text**\n\n- First point\n- Second point\n\n```cpp\nint x = 1;\n```");

    auto* transcript = panel.findChild<QTextBrowser*>();
    require(transcript != nullptr, "Tutor transcript was not available for inspection");

    const QString html = transcript->toHtml();
    require(html.contains("Bold Text"), "Rendered tutor transcript omitted bold text");
    require(!html.contains("**Bold Text**"), "Tutor transcript displayed raw markdown bold markers");
    require(!html.contains("```cpp"), "Tutor transcript displayed raw markdown code-fence markers");
    require(html.contains("First point"), "Rendered tutor transcript omitted markdown list text");

    panel.appendAssistant("Time is $O(n)$ and space is \\(O(1)\\).");
    QApplication::processEvents();
    require(transcript->toPlainText().contains("O(n)"), "Tutor transcript omitted normalized dollar-delimited Big O");
    require(transcript->toPlainText().contains("O(1)"), "Tutor transcript omitted normalized slash-delimited Big O");
    require(!transcript->toPlainText().contains("$O(n)$"), "Tutor transcript displayed raw dollar math delimiters");
    require(!transcript->toPlainText().contains("\\(O(1)\\)"), "Tutor transcript displayed raw slash math delimiters");

    panel.appendAssistant("Tuple $(a, b, c)$, variable $n$, index $nums[i]$, but cash $5$ stays literal.");
    QApplication::processEvents();
    const QString normalizedMathText = transcript->toPlainText();
    require(normalizedMathText.contains("(a, b, c)"), "Tutor transcript omitted normalized tuple-like inline notation");
    require(normalizedMathText.contains(" n,"), "Tutor transcript omitted normalized variable inline notation");
    require(normalizedMathText.contains("nums[i]"), "Tutor transcript omitted normalized indexed variable notation");
    require(!normalizedMathText.contains("$(a, b, c)$"), "Tutor transcript displayed raw dollar delimiters around tuple-like notation");
    require(!normalizedMathText.contains("$n$"), "Tutor transcript displayed raw dollar delimiters around variable notation");
    require(!normalizedMathText.contains("$nums[i]$"), "Tutor transcript displayed raw dollar delimiters around indexed notation");
    require(normalizedMathText.contains("$5$"), "Tutor transcript should not strip dollar delimiters around plain numbers");

    panel.beginAssistantStream();
    QApplication::processEvents();
    require(transcript->toPlainText().contains("thinking", Qt::CaseInsensitive), "Tutor stream did not show a loading state");
    require(!transcript->toHtml().contains("<u>"), "Tutor loading state should not be underlined");
    require(!transcript->toHtml().contains("text-decoration: underline"), "Tutor loading state should not use underline styling");
    panel.updateAssistantStream("Partial **streamed** response");
    QApplication::processEvents();
    require(transcript->toHtml().contains("Partial"), "Tutor stream did not render partial text");
    require(!transcript->toHtml().contains("**streamed**"), "Tutor stream displayed raw markdown during partial update");
    panel.finishAssistantStream("Final **streamed** response");
    QApplication::processEvents();
    require(transcript->toHtml().contains("Final"), "Tutor stream did not render final text");
    require(!transcript->toHtml().contains("**streamed**"), "Tutor stream displayed raw markdown after final update");
}

void testTutorPanelStreamingScrollBehavior()
{
    if (QApplication::screens().isEmpty()) {
        return;
    }

    TutorPanel panel;
    panel.resize(360, 220);
    panel.show();

    auto* transcript = panel.findChild<QTextBrowser*>();
    require(transcript != nullptr, "Tutor transcript was not available for scroll inspection");
    QScrollBar* scrollBar = transcript->verticalScrollBar();

    for (int i = 0; i < 40; ++i) {
        panel.appendAssistant(QStringLiteral("Earlier feedback paragraph %1 with enough text to make the transcript scroll.").arg(i));
    }
    QApplication::processEvents();
    require(scrollBar->maximum() > 0, "Tutor transcript did not become scrollable for scroll behavior test");
    require(scrollBar->value() == scrollBar->maximum(), "Tutor transcript should auto-scroll while pinned to bottom");

    panel.beginAssistantStream();
    panel.updateAssistantStream("Streaming line one");
    QApplication::processEvents();
    require(scrollBar->value() == scrollBar->maximum(), "Tutor stream should follow new text when already at bottom");

    const int readerPosition = qMax(0, scrollBar->maximum() / 3);
    scrollBar->setValue(readerPosition);
    QApplication::processEvents();
    panel.updateAssistantStream("Streaming line one\n\nStreaming line two\n\nStreaming line three");
    QApplication::processEvents();
    require(scrollBar->value() == readerPosition, "Tutor stream should not pull the user back to bottom after scrolling up");

    panel.finishAssistantStream("Final streamed response\n\nWith more text below the reader's viewport.");
    QApplication::processEvents();
    require(scrollBar->value() == readerPosition, "Tutor stream finish should preserve manual scroll position");

    scrollBar->setValue(scrollBar->maximum());
    QApplication::processEvents();
    panel.appendAssistant("A later assistant message");
    QApplication::processEvents();
    require(scrollBar->value() == scrollBar->maximum(), "Tutor transcript should resume auto-scroll after user returns to bottom");
}

void testTestOutputPanelFailureDetails()
{
    TestOutputPanel panel;
    ExecutionResult result;
    result.compiled = true;
    result.ran = true;
    result.passed = false;
    result.elapsedMs = 5;

    TestResult unique;
    unique.name = "unique";
    unique.input = "5\n1 2 3 4 5\n";
    unique.expectedOutput = "false\n";
    unique.actualOutput = "";
    unique.passed = false;
    unique.elapsedMs = 1;
    result.testResults.append(unique);

    panel.showExecutionResult(result);
    auto* output = panel.findChild<QPlainTextEdit*>("test-output-text");
    require(output != nullptr, "Test output text area was not available for inspection");
    const QString text = output->toPlainText();
    require(text.contains("[FAIL] unique"), "Failed test name was not shown");
    require(text.contains("5\n1 2 3 4 5"), "Failed test input was not shown");
    require(text.contains("false"), "Failed test expected output was not shown");
    require(text.contains("<empty output>"), "Empty actual output was not made explicit");

    Problem problem;
    problem.title = "Visible Tests";
    TestCase sample;
    sample.name = "sample";
    sample.input = "3 9\n2 7 11\n";
    sample.expectedOutput = "0 1\n";
    problem.sampleTests.append(sample);
    TestCase hidden;
    hidden.name = "hidden";
    hidden.input = "2 3\n1 2\n";
    hidden.expectedOutput = "0 1\n";
    problem.hiddenTests.append(hidden);

    panel.showProblemTests(problem);
    auto* tests = panel.findChild<QPlainTextEdit*>("sample-tests-text");
    require(tests != nullptr, "Sample tests text area was not available for inspection");
    const QString cases = tests->toPlainText();
    require(cases.contains("Sample Testcase 1"), "Visible sample test heading was not shown");
    require(cases.contains("Input (stdin):\n3 9\n2 7 11"), "Visible sample input was not shown");
    require(cases.contains("Expected Output:\n0 1"), "Visible expected output was not shown");
    require(cases.contains("Hidden tests: 1 local case"), "Hidden test count was not summarized");
    require(!cases.contains("2 3\n1 2"), "Hidden test input should not be displayed");
}
}

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName("StructureSmokeTests");
    QApplication::setApplicationName("structure-smoke-" + QString::number(QApplication::applicationPid()));
    QStandardPaths::setTestModeEnabled(true);

    try {
        testProblemJsonDecoding();

        QTemporaryDir databaseDir;
        require(databaseDir.isValid(), "Could not create temporary database directory");
        qputenv("STRUCTURE_DB_PATH", databaseDir.filePath("structure.sqlite").toUtf8());

        Database database;
        require(database.open(), "Could not open test database: " + database.lastError());
        require(database.setting("llm_model") == "gemma4:e2b", "Default local LLM model was not initialized");
        require(database.setting("llm_temperature") == "0.2", "Default local LLM temperature was not initialized");
        require(database.setting("llm_max_tokens") == "512", "Default local LLM max tokens was not initialized");
        require(database.setting("llm_timeout_ms") == "10000", "Default local LLM timeout was not initialized");
        require(database.setting("llm_keep_alive") == "1h", "Default local LLM keep alive was not initialized");
        require(database.setting("llm_warmup_on_start") == "true", "Default local LLM warmup was not initialized");
        require(database.setting("cpp_standard") == "c++20", "Default C++ standard was not initialized to C++20");
        const QVector<Problem> problems = loadProblems(database);
        const Problem twoSum = findProblem(problems, "two-sum");
        require(!twoSum.id.isEmpty(), "Could not load two-sum problem");

        testSeededProblemFormatting(twoSum);
        testSeededProblemHiddenCoverage(problems);
        testStarterCodeSyntax(problems);
        testPromptAndHintLoading(twoSum);
        testComplexityAndSandbox(twoSum);
        testStorage(database, twoSum);
        testProblemPanelProgrammaticSelection(problems);
        testDashboardSolvedProblemList(problems);
        testCppRunner(twoSum);
        testPythonRunner(twoSum);
        testCodeEditorSmartEditing();
        testCodeEditorLineShortcuts();
        testCodeEditorMoveAndCopyLineShortcuts();
        testCodeEditorCompletionKeyBehavior();
        testCodeEditorSyntaxHighlighting();
        testTutorPanelMarkdownRendering();
        testTutorPanelStreamingScrollBehavior();
        testTestOutputPanelFailureDetails();
    } catch (const std::exception& error) {
        std::cerr << "Smoke test failed: " << error.what() << '\n';
        return 1;
    }

    std::cout << "Structure smoke tests passed\n";
    return 0;
}
