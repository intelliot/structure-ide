#include "ai/ComplexityAnalyzer.h"

namespace {
QString normalize(QString value)
{
    value = value.toLower().remove(' ').remove('\t');
    value.replace("theta", "o");
    return value;
}
}

ComplexityReport ComplexityAnalyzer::analyze(const Problem& problem,
                                             const QString& userTimeComplexity,
                                             const QString& userSpaceComplexity)
{
    ComplexityReport report;
    report.expectedTime = problem.expectedTimeComplexity;
    report.expectedSpace = problem.expectedSpaceComplexity;
    report.isTimeCorrect = normalize(userTimeComplexity) == normalize(problem.expectedTimeComplexity);
    report.isSpaceCorrect = normalize(userSpaceComplexity) == normalize(problem.expectedSpaceComplexity);

    if (userTimeComplexity.trimmed().isEmpty() || userSpaceComplexity.trimmed().isEmpty()) {
        report.feedback = "Big O answer missing. In interview mode, state both time and space before submitting.";
    } else if (report.isTimeCorrect && report.isSpaceCorrect) {
        report.feedback = "Your Big O matches the target. Be ready to justify which operations dominate the runtime.";
    } else {
        report.feedback = "Target is " + report.expectedTime + " time and " + report.expectedSpace
            + " space. Re-check whether any nested loop, sort, recursion stack, or auxiliary container changes your answer.";
    }

    return report;
}
