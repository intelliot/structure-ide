#include "ai/PromptBuilder.h"

#include <QFile>
#include <QTextStream>

namespace {
QString promptPathForMode(const QString& mode)
{
    const QString normalized = mode.toLower();
    if (normalized == "learn") {
        return ":/prompts/learn_system.txt";
    }
    if (normalized == "debug") {
        return ":/prompts/debug_system.txt";
    }
    if (normalized == "speedrun") {
        return ":/prompts/speedrun_system.txt";
    }
    if (normalized == "review") {
        return ":/prompts/review_system.txt";
    }
    return ":/prompts/interview_system.txt";
}
}

QString PromptBuilder::systemPromptForMode(const QString& mode)
{
    QFile file(promptPathForMode(mode));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return "You are a local C++ interview tutor. Use progressive hints, ask for Big O, and do not give full solutions too early.";
    }
    return QString::fromUtf8(file.readAll()).trimmed();
}

QString PromptBuilder::problemContext(const Problem& problem, const QString& mode, int hintLevel)
{
    QString context;
    QTextStream stream(&context);
    stream << "Mode: " << mode << "\n";
    stream << "Problem: " << problem.title << " (" << problem.difficulty << ")\n";
    stream << "Tags: " << problem.tags.join(", ") << "\n";
    stream << "Pattern: " << problem.primaryPattern << "\n";
    stream << "Expected complexity: " << problem.expectedTimeComplexity << " time, "
           << problem.expectedSpaceComplexity << " space\n";
    stream << "Current hint level unlocked: " << hintLevel << "\n\n";
    stream << "Statement:\n" << problem.statement << "\n\n";
    stream << "Constraints:\n- " << problem.constraints.join("\n- ") << "\n\n";
    stream << "Rules: respond in 4 concise bullets or fewer. Do not provide a full solution unless explicitly unlocked or after a serious attempt. Prefer questions and targeted hints.";
    return context;
}

QString PromptBuilder::feedbackContext(const Problem& problem,
                                       const QString& code,
                                       const QString& language,
                                       const QString& runSummary)
{
    QString context;
    QTextStream stream(&context);
    stream << "Review this " << language << " attempt for " << problem.title << ".\n";
    stream << "Important: Structure runs local stdin/stdout practice problems. The problem statement and examples below are authoritative, even when they differ from the standard LeetCode function signature. Do not criticize the user for following this input format.\n\n";
    stream << "Statement:\n" << problem.statement << "\n\n";
    if (!problem.examples.isEmpty()) {
        stream << "Examples:\n- " << problem.examples.join("\n- ") << "\n\n";
    }
    if (!problem.constraints.isEmpty()) {
        stream << "Constraints:\n- " << problem.constraints.join("\n- ") << "\n\n";
    }
    stream << "Expected complexity: " << problem.expectedTimeComplexity << " time, "
           << problem.expectedSpaceComplexity << " space.\n";
    stream << "Run summary:\n" << runSummary << "\n\n";
    stream << "User code:\n```" << language.toLower() << "\n" << code << "\n```\n";
    stream << "Feedback rules:\n";
    stream << "- Be terse. Do not restate the user's algorithm, containers, or loop mechanics when they are already correct.\n";
    stream << "- If the run passed and the logic is correct, say exactly: Correctness: All logic is correct.\n";
    stream << "- Ground every correctness claim in the run summary. Name the failed test and compare expected vs actual output.\n";
    stream << "- If an early return is valid for the stated condition, do not call it a bug.\n";
    stream << "- Do not speculate about input stream endings, interrupted flow, or hidden constraints unless stderr or expected/actual output proves it.\n";
    stream << "- If all tests passed, do not invent a correctness bug.\n";
    stream << "- Keep each bullet to one short sentence. Skip categories with nothing useful to say.\n";
    stream << "- Give at most 4 bullets on correctness, missed edge cases, Big O, and C++ idioms where relevant. Avoid rewriting the full solution unless it is already solved.";
    return context;
}
