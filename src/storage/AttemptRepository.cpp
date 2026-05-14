#include "storage/AttemptRepository.h"

#include <QSqlQuery>
#include <QVariant>

AttemptRepository::AttemptRepository(Database& database)
    : database_(database)
{
}

bool AttemptRepository::save(const Attempt& attempt)
{
    QSqlQuery query(database_.connection());
    query.prepare("INSERT INTO attempts(id, problem_id, language, mode, code, elapsed_seconds, run_count, "
                  "hint_level_used, passed_sample_tests, passed_hidden_tests, user_time_complexity, "
                  "user_space_complexity, ai_feedback, created_at) "
                  "VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");
    query.addBindValue(attempt.id);
    query.addBindValue(attempt.problemId);
    query.addBindValue(attempt.language);
    query.addBindValue(attempt.mode);
    query.addBindValue(attempt.code);
    query.addBindValue(attempt.elapsedSeconds);
    query.addBindValue(attempt.runCount);
    query.addBindValue(attempt.hintLevelUsed);
    query.addBindValue(attempt.passedSampleTests ? 1 : 0);
    query.addBindValue(attempt.passedHiddenTests ? 1 : 0);
    query.addBindValue(attempt.userTimeComplexity);
    query.addBindValue(attempt.userSpaceComplexity);
    query.addBindValue(attempt.aiFeedback);
    query.addBindValue(attempt.createdAt.toString(Qt::ISODate));
    return query.exec();
}

int AttemptRepository::solvedCount() const
{
    QSqlQuery query(database_.connection());
    query.exec("SELECT COUNT(DISTINCT problem_id) FROM attempts WHERE passed_hidden_tests = 1");
    return query.next() ? query.value(0).toInt() : 0;
}

int AttemptRepository::totalAttempts() const
{
    QSqlQuery query(database_.connection());
    query.exec("SELECT COUNT(*) FROM attempts");
    return query.next() ? query.value(0).toInt() : 0;
}

double AttemptRepository::averageSolveSeconds() const
{
    QSqlQuery query(database_.connection());
    query.exec("SELECT AVG(elapsed_seconds) FROM attempts WHERE passed_hidden_tests = 1");
    return query.next() ? query.value(0).toDouble() : 0.0;
}

double AttemptRepository::averageHintLevel() const
{
    QSqlQuery query(database_.connection());
    query.exec("SELECT AVG(hint_level_used) FROM attempts");
    return query.next() ? query.value(0).toDouble() : 0.0;
}
