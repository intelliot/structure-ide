#pragma once

#include "core/Problem.h"

#include <QString>

class PromptBuilder {
public:
    static QString systemPromptForMode(const QString& mode);
    static QString problemContext(const Problem& problem, const QString& mode, int hintLevel);
    static QString feedbackContext(const Problem& problem,
                                   const QString& code,
                                   const QString& language,
                                   const QString& runSummary,
                                   const QString& userTimeComplexity,
                                   const QString& userSpaceComplexity);
};
