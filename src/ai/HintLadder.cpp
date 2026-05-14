#include "ai/HintLadder.h"

QString HintLadder::initialPromptForMode(const Problem& problem, const QString& mode)
{
    if (mode == "Review") {
        return "Recall check: before opening your old solution, what pattern and Big O target do you remember for " + problem.title + "?";
    }
    if (mode == "Debug") {
        return "Debug pass: run your code, then tell me the smallest failing input and what you expected each variable to hold.";
    }
    if (mode == "Speedrun") {
        return "Timer is live. State the pattern, Big O target, and first implementation plan in one minute or less.";
    }
    if (mode == "Learn") {
        return "Let us build this carefully. What are the inputs, outputs, and the brute force idea for " + problem.title + "?";
    }
    return "Interview start. Please ask clarifying questions, then explain brute force before you code.";
}

QString HintLadder::hintFor(const Problem& problem, const QString& mode, int level)
{
    const QString pattern = problem.primaryPattern.isEmpty() ? "the core DSA pattern" : problem.primaryPattern;
    const QString note = problem.teachingNotes.isEmpty() ? QString() : "\nTeaching note: " + problem.teachingNotes.first();

    switch (level) {
    case 0:
        return "Question only: what would the brute force approach be, and why is it too slow?";
    case 1:
        return "Conceptual hint: look for repeated work. Which information from earlier steps could you reuse instead of recomputing?" + note;
    case 2:
        return "Pattern hint: this problem is training " + pattern + ". Name the invariant before writing more code.";
    case 3:
        return "Data structure hint: pick the structure that gives the operation you need at interview speed. For C++, be ready to justify vector, unordered_map, stack, queue, heap, or two indices.";
    case 4:
        return "Pseudocode level: write the loop bounds, update rule, and answer update in plain English first. Keep the invariant visible next to the code.";
    case 5:
        return "Syntax help: focus on the smallest C++ construct you need. If hashing is involved, reach for unordered_map/unordered_set; if ordering is involved, consider sort or a heap.";
    case 6:
        return mode == "Interview"
            ? "Full solution is unlocked, but this counts as high dependency. First say your Big O and the exact line where your current attempt breaks."
            : "Full solution is unlocked. Compare it to your attempt and write down the pattern card afterward.";
    default:
        return "You have reached the configured hint limit. Try a fresh dry run on the smallest failing test.";
    }
}
