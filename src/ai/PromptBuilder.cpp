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
    stream << "Learner profile: expert TypeScript developer training for fast, idiomatic C++ DSA interviews.\n";
    stream << "Problem: " << problem.title << " (" << problem.difficulty << ")\n";
    stream << "Tags: " << problem.tags.join(", ") << "\n";
    stream << "Pattern: " << problem.primaryPattern << "\n";
    stream << "Expected complexity: " << problem.expectedTimeComplexity << " time, "
           << problem.expectedSpaceComplexity << " space\n";
    stream << "Current hint level unlocked: " << hintLevel << "\n\n";
    stream << "Statement:\n" << problem.statement << "\n\n";
    if (!problem.examples.isEmpty()) {
        stream << "Visible examples:\n- " << problem.examples.join("\n- ") << "\n\n";
    }
    if (!problem.sampleTests.isEmpty()) {
        stream << "Visible sample stdin/stdout tests:\n";
        for (const TestCase& test : problem.sampleTests) {
            stream << "- " << (test.name.isEmpty() ? QStringLiteral("sample") : test.name) << "\n";
            stream << "  stdin:\n" << test.input << "\n";
            stream << "  expected stdout:\n" << test.expectedOutput << "\n";
        }
        stream << "\n";
    }
    stream << "Constraints:\n- " << problem.constraints.join("\n- ") << "\n\n";
    stream << "Tutor response contract:\n";
    stream << "- Respond in 5 concise bullets or fewer unless the user asks for a deeper explanation.\n";
    stream << "- If the user asks a concrete why/how/debugging question about their code, answer it directly first with the exact reason, then ask at most one follow-up.\n";
    stream << "- Do not provide a full solution unless explicitly unlocked or after a serious attempt.\n";
    stream << "- Use Socratic questions for early problem-solving, but do not withhold real answers for specific code, syntax, or runtime questions.\n";
    stream << "- Include concrete C++ syntax when it removes friction.\n";
    stream << "- Include one C++ craft note when useful: STL API, type choice, reference/const, iterator validity, comparator syntax, or idiomatic container choice.\n";
    stream << "- When helpful, compare the C++ idea to the user's TypeScript mental model.\n";
    stream << "- Do not use LaTeX/math delimiters like $...$ or slash-parentheses; use plain text O(n) and Markdown backticks for code tokens.";
    return context;
}

QString PromptBuilder::feedbackContext(const Problem& problem,
                                       const QString& code,
                                       const QString& language,
                                       const QString& runSummary,
                                       const QString& userTimeComplexity,
                                       const QString& userSpaceComplexity)
{
    QString context;
    QTextStream stream(&context);
    const QString submittedTime = userTimeComplexity.trimmed().isEmpty() ? QStringLiteral("<missing>") : userTimeComplexity.trimmed();
    const QString submittedSpace = userSpaceComplexity.trimmed().isEmpty() ? QStringLiteral("<missing>") : userSpaceComplexity.trimmed();

    stream << "Review this " << language << " attempt for " << problem.title << ".\n";
    stream << "Learner profile: expert TypeScript developer training for fast, idiomatic C++ DSA interviews.\n";
    stream << "Important: Structure runs local stdin/stdout practice problems. The problem statement and examples below are authoritative, even when they differ from the standard LeetCode function signature. Do not criticize the user for following this input format.\n\n";
    stream << "Statement:\n" << problem.statement << "\n\n";
    if (!problem.examples.isEmpty()) {
        stream << "Examples:\n- " << problem.examples.join("\n- ") << "\n\n";
    }
    if (!problem.constraints.isEmpty()) {
        stream << "Constraints:\n- " << problem.constraints.join("\n- ") << "\n\n";
    }
    if (!problem.sampleTests.isEmpty()) {
        stream << "Visible sample stdin/stdout tests:\n";
        for (const TestCase& test : problem.sampleTests) {
            stream << "- " << (test.name.isEmpty() ? QStringLiteral("sample") : test.name) << "\n";
            stream << "  stdin:\n" << test.input << "\n";
            stream << "  expected stdout:\n" << test.expectedOutput << "\n";
        }
        stream << "\n";
    }
    stream << "Expected complexity: " << problem.expectedTimeComplexity << " time, "
           << problem.expectedSpaceComplexity << " space.\n";
    stream << "Submitted complexity: " << submittedTime << " time, " << submittedSpace << " space.\n";
    stream << "Complexity verdict format: Always include one short bullet that echoes both submitted values and clearly says whether each is correct.\n";
    stream << "Use this exact shape, replacing the verdict words: Complexity: You submitted time <submitted time> and space <submitted space>. Time: correct or not correct. Space: correct or not correct. Expected: "
           << problem.expectedTimeComplexity << " time, " << problem.expectedSpaceComplexity << " space.\n";
    stream << "Run summary:\n" << runSummary << "\n\n";
    stream << "User code:\n```" << language.toLower() << "\n" << code << "\n```\n";
    stream << "Feedback rules:\n";
    stream << "- Be terse. Do not restate the user's algorithm, containers, or loop mechanics when they are already correct.\n";
    stream << "- Give real explanations: name the exact line/pattern causing the issue, explain why it happens, and include a minimal corrective snippet when useful.\n";
    stream << "- If the run passed and the logic is correct, say exactly: Correctness: All logic is correct.\n";
    stream << "- Ground every correctness claim in the run summary. Name the failed test and compare expected vs actual output.\n";
    stream << "- If an early return is valid for the stated condition, do not call it a bug.\n";
    stream << "- Do not speculate about input stream endings, interrupted flow, or hidden constraints unless stderr or expected/actual output proves it.\n";
    stream << "- If all tests passed, do not invent a correctness bug.\n";
    stream << "- Infer the submitted code's actual asymptotic time and space from its loops, sorts, recursion, and containers.\n";
    stream << "- Always echo the submitted time and submitted space back to the user before judging them.\n";
    stream << "- Always state plainly whether submitted time is correct and whether submitted space is correct.\n";
    stream << "- When the submitted Big O is missing or wrong, say what the code actually does and name the concrete operation that changes the bound.\n";
    stream << "- Do not use generic Big O checklist language.\n";
    stream << "- Always consider whether there is a useful C++ craft note: STL API choice, type width, const reference, copying, iterator invalidation, comparator syntax, structured bindings, or idiomatic container use.\n";
    stream << "- If the user used C++ non-idiomatically, give the exact idiomatic syntax and why it matters.\n";
    stream << "- If a TypeScript mental model could mislead them, name the translation briefly.\n";
    stream << "- Do not use LaTeX/math delimiters like $...$ or slash-parentheses; use plain text O(n) and Markdown backticks for code tokens.\n";
    stream << "- Keep each bullet short. Skip categories with nothing useful to say.\n";
    stream << "- Give at most 5 bullets on correctness, failed cases, Big O, C++ syntax/types/idioms, and next practice focus. Avoid rewriting the full solution unless it is already solved.";
    return context;
}
