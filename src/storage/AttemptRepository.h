#pragma once

#include "core/Attempt.h"
#include "storage/Database.h"

#include <QVector>

class AttemptRepository {
public:
    explicit AttemptRepository(Database& database);

    bool save(const Attempt& attempt);
    QVector<Attempt> recentForProblem(const QString& problemId, int limit = 25) const;
    int solvedCount() const;
    int totalAttempts() const;
    double averageSolveSeconds() const;
    double averageHintLevel() const;

private:
    Database& database_;
};
