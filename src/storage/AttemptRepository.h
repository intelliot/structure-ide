#pragma once

#include "core/Attempt.h"
#include "storage/Database.h"

class AttemptRepository {
public:
    explicit AttemptRepository(Database& database);

    bool save(const Attempt& attempt);
    int solvedCount() const;
    int totalAttempts() const;
    double averageSolveSeconds() const;
    double averageHintLevel() const;

private:
    Database& database_;
};
