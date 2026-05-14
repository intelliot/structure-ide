#pragma once

#include "core/Problem.h"
#include "storage/Database.h"

#include <QVector>

class ProblemRepository {
public:
    explicit ProblemRepository(Database& database);

    bool seedIfEmpty();
    QVector<Problem> allProblems() const;
    Problem problemById(const QString& id) const;

private:
    bool saveProblem(const Problem& problem);

    Database& database_;
};
