#pragma once

#include "core/Problem.h"

#include <QString>

class HintLadder {
public:
    static QString hintFor(const Problem& problem, const QString& mode, int level);
    static QString initialPromptForMode(const Problem& problem, const QString& mode);
};
