#pragma once

#include "core/SolutionSnapshot.h"
#include "storage/Database.h"

#include <QVector>

class SolutionRepository {
public:
    explicit SolutionRepository(Database& database);

    bool save(SolutionSnapshot snapshot);
    SolutionSnapshot latestForProblemLanguage(const QString& problemId, const QString& language) const;
    QVector<SolutionSnapshot> recentForProblem(const QString& problemId, int limit = 25) const;

    static QString hashCode(const QString& code);

private:
    Database& database_;
};
