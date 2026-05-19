#include "ai/TutorEngine.h"

#include "ai/ComplexityAnalyzer.h"
#include "ai/HintLadder.h"
#include "ai/PromptBuilder.h"
#include "execution/Sandbox.h"

#include <QTextStream>
#include <QtGlobal>

namespace {
QString responseTextWithNotes(const ChatResponse& response)
{
    QString text = response.content;
    if (response.truncated) {
        text += "\n\nLocal LLM note: response stopped early because it hit the max-token limit. I raised Structure's default budget; you can also increase Max tokens in Settings if this happens again.";
    }
    return text;
}

QString codeForPrompt(const QString& code)
{
    constexpr int promptCodeContextLimit = 8000;

    if (code.size() <= promptCodeContextLimit) {
        return code;
    }

    constexpr int promptCodeHeadLimit = promptCodeContextLimit / 2;
    constexpr int promptCodeTailLimit = promptCodeContextLimit - promptCodeHeadLimit;
    return code.left(promptCodeHeadLimit)
        + "\n\n// ... Structure omitted the middle of this long file so both the setup and final implementation stay visible ...\n\n"
        + code.right(promptCodeTailLimit);
}

QString complexityVerdict(const Problem& problem,
                          const QString& userTimeComplexity,
                          const QString& userSpaceComplexity)
{
    const QString submittedTime = userTimeComplexity.trimmed().isEmpty() ? QStringLiteral("<missing>") : userTimeComplexity.trimmed();
    const QString submittedSpace = userSpaceComplexity.trimmed().isEmpty() ? QStringLiteral("<missing>") : userSpaceComplexity.trimmed();
    const ComplexityReport report = ComplexityAnalyzer::analyze(problem, userTimeComplexity, userSpaceComplexity);
    const QString timeVerdict = report.isTimeCorrect ? QStringLiteral("correct") : QStringLiteral("not correct");
    const QString spaceVerdict = report.isSpaceCorrect ? QStringLiteral("correct") : QStringLiteral("not correct");
    return QStringLiteral("Complexity: You submitted time ") + submittedTime + " and space " + submittedSpace
        + ". Time: " + timeVerdict + ". Space: " + spaceVerdict
        + ". Expected: " + problem.expectedTimeComplexity + " time, "
        + problem.expectedSpaceComplexity + " space.";
}
}

TutorEngine::TutorEngine(QObject* parent)
    : QObject(parent)
{
}

void TutorEngine::setLLMSettings(const LLMSettings& settings)
{
    client_.setSettings(settings);
}

void TutorEngine::warmup()
{
    client_.warmup();
}

QString TutorEngine::initialMessage(const Problem& problem, const QString& mode) const
{
    return HintLadder::initialPromptForMode(problem, mode);
}

QString TutorEngine::requestHint(const Problem& problem, const QString& mode, int hintLevel)
{
    if (hintLevel < 6) {
        return HintLadder::hintFor(problem, mode, hintLevel);
    }

    return HintLadder::hintFor(problem, mode, 6);
}

QString TutorEngine::chat(const Problem& problem,
                          const QString& mode,
                          int hintLevel,
                          const QString& code,
                          const QString& userMessage)
{
    QVector<ChatMessage> messages = {
        {"user", PromptBuilder::problemContext(problem, mode, hintLevel)},
        {"user", "Current editor code, as the source of truth for this question:\n```cpp\n" + codeForPrompt(code) + "\n```\n\nUser says: " + userMessage},
    };

    const ChatResponse response = client_.sendChat(PromptBuilder::systemPromptForMode(mode), messages);
    if (response.ok) {
        return responseTextWithNotes(response);
    }

    return fallbackChat(problem, mode, hintLevel, userMessage) + "\n\nLocal LLM note: " + response.error;
}

void TutorEngine::chatStream(const Problem& problem,
                             const QString& mode,
                             int hintLevel,
                             const QString& code,
                             const QString& userMessage,
                             const std::function<void(const QString&)>& onPartial,
                             const std::function<void(const QString&)>& onFinished)
{
    QVector<ChatMessage> messages = {
        {"user", PromptBuilder::problemContext(problem, mode, hintLevel)},
        {"user", "Current editor code, as the source of truth for this question:\n```cpp\n" + codeForPrompt(code) + "\n```\n\nUser says: " + userMessage},
    };

    client_.sendChatStream(PromptBuilder::systemPromptForMode(mode),
                           messages,
                           onPartial,
                           [this, problem, mode, hintLevel, userMessage, onPartial, onFinished](const ChatResponse& response) {
                               QString finalText = responseTextWithNotes(response);
                               if (!response.ok) {
                                   finalText = fallbackChat(problem, mode, hintLevel, userMessage)
                                       + "\n\nLocal LLM note: " + response.error;
                                   if (onPartial) {
                                       onPartial(finalText);
                                   }
                               }
                               if (onFinished) {
                                   onFinished(finalText);
                               }
                           });
}

QString TutorEngine::feedback(const Problem& problem,
                              const QString& mode,
                              const QString& language,
                              const QString& code,
                              const ExecutionResult& result,
                              const QString& userTimeComplexity,
                              const QString& userSpaceComplexity)
{
    const QString runSummary = summarizeResult(result);
    QVector<ChatMessage> messages = {
        {"user", PromptBuilder::feedbackContext(problem,
                                                codeForPrompt(code),
                                                language,
                                                runSummary,
                                                userTimeComplexity,
                                                userSpaceComplexity)},
    };

    const ChatResponse response = client_.sendChat(PromptBuilder::systemPromptForMode(mode), messages);
    if (response.ok) {
        return responseTextWithNotes(response);
    }

    return fallbackFeedback(problem, result, userTimeComplexity, userSpaceComplexity);
}

void TutorEngine::feedbackStream(const Problem& problem,
                                 const QString& mode,
                                 const QString& language,
                                 const QString& code,
                                 const ExecutionResult& result,
                                 const QString& userTimeComplexity,
                                 const QString& userSpaceComplexity,
                                 const std::function<void(const QString&)>& onPartial,
                                 const std::function<void(const QString&)>& onFinished)
{
    const QString runSummary = summarizeResult(result);
    QVector<ChatMessage> messages = {
        {"user", PromptBuilder::feedbackContext(problem,
                                                codeForPrompt(code),
                                                language,
                                                runSummary,
                                                userTimeComplexity,
                                                userSpaceComplexity)},
    };

    client_.sendChatStream(PromptBuilder::systemPromptForMode(mode),
                           messages,
                           onPartial,
                           [problem, result, userTimeComplexity, userSpaceComplexity, onPartial, onFinished](const ChatResponse& response) {
                               QString finalText = responseTextWithNotes(response);
                               if (!response.ok) {
                                   finalText = fallbackFeedback(problem, result, userTimeComplexity, userSpaceComplexity)
                                       + "\n\nLocal LLM note: " + response.error;
                                   if (onPartial) {
                                       onPartial(finalText);
                                   }
                               }
                               if (onFinished) {
                                   onFinished(finalText);
                               }
                           });
}

QString TutorEngine::fallbackFeedback(const Problem& problem,
                                      const ExecutionResult& result,
                                      const QString& userTimeComplexity,
                                      const QString& userSpaceComplexity)
{
    if (!result.compiled) {
        return QStringLiteral("Compiler focus: read the first compiler error first, then fix that one before chasing follow-on errors.\n")
            + complexityVerdict(problem, userTimeComplexity, userSpaceComplexity)
            + "\n\n" + Sandbox::preview(result.compilerStderr);
    }
    if (!result.passed) {
        return QStringLiteral("Debug focus: at least one test failed. Start with the smallest failing case, dry-run the invariant, and identify whether this is an edge case, bounds, data structure, or update-order bug.\n")
            + complexityVerdict(problem, userTimeComplexity, userSpaceComplexity);
    }
    return QStringLiteral("Correctness: All logic is correct.\n")
        + complexityVerdict(problem, userTimeComplexity, userSpaceComplexity);
}

QString TutorEngine::fallbackChat(const Problem& problem, const QString& mode, int hintLevel, const QString& userMessage) const
{
    Q_UNUSED(userMessage);
    if (mode == "Review") {
        return "Quiz mode: say the pattern, Big O, and one common C++ mistake for this problem before asking for an explanation.";
    }
    if (mode == "Debug") {
        return "Name the first input where your code diverges. Then inspect the variable that represents the invariant for " + problem.primaryPattern + ".";
    }
    return HintLadder::hintFor(problem, mode, qBound(0, hintLevel, 6));
}

QString TutorEngine::summarizeResult(const ExecutionResult& result)
{
    QString summary;
    QTextStream stream(&summary);
    stream << "Compiled: " << (result.compiled ? "yes" : "no") << "\n";
    stream << "Ran: " << (result.ran ? "yes" : "no") << "\n";
    stream << "Timed out: " << (result.timedOut ? "yes" : "no") << "\n";
    stream << "Passed: " << (result.passed ? "yes" : "no") << "\n";
    stream << "Elapsed ms: " << result.elapsedMs << "\n";
    if (!result.compilerStderr.isEmpty()) {
        stream << "Compiler stderr:\n" << Sandbox::preview(result.compilerStderr) << "\n";
    }
    for (const TestResult& test : result.testResults) {
        stream << "\nTest " << test.name << ": " << (test.passed ? "passed" : "failed") << "\n";
        if (!test.passed) {
            stream << "Input:\n" << test.input << "\n";
            stream << "Expected:\n" << test.expectedOutput << "\n";
            stream << "Actual:\n" << (test.actualOutput.isEmpty() ? QStringLiteral("<empty output>") : test.actualOutput) << "\n";
            stream << "Runtime stderr:\n"
                   << (test.runtimeStderr.isEmpty() ? QStringLiteral("<empty stderr>") : Sandbox::preview(test.runtimeStderr))
                   << "\n";
            break;
        }
    }
    return summary;
}
