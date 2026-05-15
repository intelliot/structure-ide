#include "storage/AttemptRepository.h"

#include <QDateTime>
#include <QSqlQuery>
#include <QVariant>
#include <QtGlobal>

namespace {
Attempt attemptFromQuery(const QSqlQuery& query)
{
    Attempt attempt;
    int column = 0;
    attempt.id = query.value(column++).toString();
    attempt.problemId = query.value(column++).toString();
    attempt.language = query.value(column++).toString();
    attempt.mode = query.value(column++).toString();
    attempt.code = query.value(column++).toString();
    attempt.elapsedSeconds = query.value(column++).toInt();
    attempt.runCount = query.value(column++).toInt();
    attempt.hintLevelUsed = query.value(column++).toInt();
    attempt.passedSampleTests = query.value(column++).toInt() != 0;
    attempt.passedHiddenTests = query.value(column++).toInt() != 0;
    attempt.compiled = query.value(column++).toInt() != 0;
    attempt.ran = query.value(column++).toInt() != 0;
    attempt.timedOut = query.value(column++).toInt() != 0;
    attempt.executionElapsedMs = query.value(column++).toInt();
    attempt.userTimeComplexity = query.value(column++).toString();
    attempt.userSpaceComplexity = query.value(column++).toString();
    attempt.compilerStdout = query.value(column++).toString();
    attempt.compilerStderr = query.value(column++).toString();
    attempt.runtimeStdout = query.value(column++).toString();
    attempt.runtimeStderr = query.value(column++).toString();
    attempt.testResultsJson = query.value(column++).toString();
    attempt.codeMetricsJson = query.value(column++).toString();
    attempt.aiFeedback = query.value(column++).toString();
    attempt.createdAt = QDateTime::fromString(query.value(column++).toString(), Qt::ISODate);
    return attempt;
}

QString attemptSelectColumns()
{
    return QStringLiteral("id, problem_id, language, mode, code, elapsed_seconds, run_count, "
                          "hint_level_used, passed_sample_tests, passed_hidden_tests, compiled, ran, "
                          "timed_out, execution_elapsed_ms, user_time_complexity, user_space_complexity, "
                          "compiler_stdout, compiler_stderr, runtime_stdout, runtime_stderr, "
                          "test_results_json, code_metrics_json, ai_feedback, created_at");
}
}

AttemptRepository::AttemptRepository(Database& database)
    : database_(database)
{
}

bool AttemptRepository::save(const Attempt& attempt)
{
    QSqlQuery query(database_.connection());
    query.prepare("INSERT INTO attempts(id, problem_id, language, mode, code, elapsed_seconds, run_count, "
                  "hint_level_used, passed_sample_tests, passed_hidden_tests, compiled, ran, timed_out, "
                  "execution_elapsed_ms, user_time_complexity, user_space_complexity, compiler_stdout, "
                  "compiler_stderr, runtime_stdout, runtime_stderr, test_results_json, code_metrics_json, "
                  "ai_feedback, created_at) "
                  "VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");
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
    query.addBindValue(attempt.compiled ? 1 : 0);
    query.addBindValue(attempt.ran ? 1 : 0);
    query.addBindValue(attempt.timedOut ? 1 : 0);
    query.addBindValue(attempt.executionElapsedMs);
    query.addBindValue(attempt.userTimeComplexity);
    query.addBindValue(attempt.userSpaceComplexity);
    query.addBindValue(attempt.compilerStdout);
    query.addBindValue(attempt.compilerStderr);
    query.addBindValue(attempt.runtimeStdout);
    query.addBindValue(attempt.runtimeStderr);
    query.addBindValue(attempt.testResultsJson);
    query.addBindValue(attempt.codeMetricsJson);
    query.addBindValue(attempt.aiFeedback);
    query.addBindValue(attempt.createdAt.toString(Qt::ISODate));
    return query.exec();
}

QVector<Attempt> AttemptRepository::recentForProblem(const QString& problemId, int limit) const
{
    QVector<Attempt> attempts;
    QSqlQuery query(database_.connection());
    query.prepare(QStringLiteral("SELECT %1 FROM attempts WHERE problem_id = ? "
                                 "ORDER BY created_at DESC LIMIT ?")
                      .arg(attemptSelectColumns()));
    query.addBindValue(problemId);
    query.addBindValue(qMax(1, limit));
    if (!query.exec()) {
        return attempts;
    }

    while (query.next()) {
        attempts.append(attemptFromQuery(query));
    }
    return attempts;
}

QSet<QString> AttemptRepository::solvedProblemIds() const
{
    QSet<QString> ids;
    QSqlQuery query(database_.connection());
    if (!query.exec("SELECT DISTINCT problem_id FROM attempts WHERE passed_hidden_tests = 1")) {
        return ids;
    }

    while (query.next()) {
        ids.insert(query.value(0).toString());
    }
    return ids;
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
