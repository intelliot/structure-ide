#pragma once

#include "execution/CodeRunner.h"

class PythonRunner final : public CodeRunner {
public:
    ExecutionResult run(const QString& code,
                        const Problem& problem,
                        const ExecutionConfig& config,
                        bool includeHiddenTests) override;
};
