#pragma once

#include "core/Problem.h"

#include <QString>

struct ComplexityReport {
    bool isTimeCorrect = false;
    bool isSpaceCorrect = false;
    QString expectedTime;
    QString expectedSpace;
    QString feedback;
};

class ComplexityAnalyzer {
public:
    static ComplexityReport analyze(const Problem& problem,
                                    const QString& userTimeComplexity,
                                    const QString& userSpaceComplexity);
};
