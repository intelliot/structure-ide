#include "storage/SolutionRepository.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QSqlQuery>
#include <QVariant>
#include <QtGlobal>

namespace {
QString selectColumns()
{
    return QStringLiteral("id, problem_id, language, mode, code, code_hash, source, elapsed_seconds, "
                          "run_count, hint_level_used, code_metrics_json, created_at, updated_at");
}

SolutionSnapshot snapshotFromQuery(const QSqlQuery& query)
{
    SolutionSnapshot snapshot;
    int column = 0;
    snapshot.id = query.value(column++).toString();
    snapshot.problemId = query.value(column++).toString();
    snapshot.language = query.value(column++).toString();
    snapshot.mode = query.value(column++).toString();
    snapshot.code = query.value(column++).toString();
    snapshot.codeHash = query.value(column++).toString();
    snapshot.source = query.value(column++).toString();
    snapshot.elapsedSeconds = query.value(column++).toInt();
    snapshot.runCount = query.value(column++).toInt();
    snapshot.hintLevelUsed = query.value(column++).toInt();
    snapshot.codeMetricsJson = query.value(column++).toString();
    snapshot.createdAt = QDateTime::fromString(query.value(column++).toString(), Qt::ISODate);
    snapshot.updatedAt = QDateTime::fromString(query.value(column++).toString(), Qt::ISODate);
    return snapshot;
}
}

SolutionRepository::SolutionRepository(Database& database)
    : database_(database)
{
}

bool SolutionRepository::save(SolutionSnapshot snapshot)
{
    if (snapshot.problemId.isEmpty() || snapshot.language.isEmpty() || snapshot.code.isEmpty()) {
        return false;
    }

    const QDateTime now = QDateTime::currentDateTimeUtc();
    if (snapshot.id.isEmpty()) {
        return false;
    }
    if (snapshot.codeHash.isEmpty()) {
        snapshot.codeHash = hashCode(snapshot.code);
    }
    if (!snapshot.createdAt.isValid()) {
        snapshot.createdAt = now;
    }
    if (!snapshot.updatedAt.isValid()) {
        snapshot.updatedAt = now;
    }

    QSqlQuery query(database_.connection());
    query.prepare("INSERT INTO solutions(id, problem_id, language, mode, code, code_hash, source, elapsed_seconds, "
                  "run_count, hint_level_used, code_metrics_json, created_at, updated_at) "
                  "VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?) "
                  "ON CONFLICT(problem_id, language, code_hash) DO UPDATE SET "
                  "mode = excluded.mode, "
                  "source = excluded.source, "
                  "elapsed_seconds = excluded.elapsed_seconds, "
                  "run_count = excluded.run_count, "
                  "hint_level_used = excluded.hint_level_used, "
                  "code_metrics_json = excluded.code_metrics_json, "
                  "updated_at = excluded.updated_at");
    query.addBindValue(snapshot.id);
    query.addBindValue(snapshot.problemId);
    query.addBindValue(snapshot.language);
    query.addBindValue(snapshot.mode);
    query.addBindValue(snapshot.code);
    query.addBindValue(snapshot.codeHash);
    query.addBindValue(snapshot.source.isEmpty() ? QStringLiteral("autosave") : snapshot.source);
    query.addBindValue(snapshot.elapsedSeconds);
    query.addBindValue(snapshot.runCount);
    query.addBindValue(snapshot.hintLevelUsed);
    query.addBindValue(snapshot.codeMetricsJson);
    query.addBindValue(snapshot.createdAt.toString(Qt::ISODate));
    query.addBindValue(snapshot.updatedAt.toString(Qt::ISODate));
    return query.exec();
}

SolutionSnapshot SolutionRepository::latestForProblemLanguage(const QString& problemId, const QString& language) const
{
    QSqlQuery query(database_.connection());
    query.prepare(QStringLiteral("SELECT %1 FROM solutions WHERE problem_id = ? AND language = ? "
                                 "ORDER BY updated_at DESC LIMIT 1")
                      .arg(selectColumns()));
    query.addBindValue(problemId);
    query.addBindValue(language);
    if (!query.exec() || !query.next()) {
        return {};
    }
    return snapshotFromQuery(query);
}

QVector<SolutionSnapshot> SolutionRepository::recentForProblem(const QString& problemId, int limit) const
{
    QVector<SolutionSnapshot> snapshots;
    QSqlQuery query(database_.connection());
    query.prepare(QStringLiteral("SELECT %1 FROM solutions WHERE problem_id = ? "
                                 "ORDER BY updated_at DESC LIMIT ?")
                      .arg(selectColumns()));
    query.addBindValue(problemId);
    query.addBindValue(qMax(1, limit));
    if (!query.exec()) {
        return snapshots;
    }

    while (query.next()) {
        snapshots.append(snapshotFromQuery(query));
    }
    return snapshots;
}

QString SolutionRepository::hashCode(const QString& code)
{
    return QString::fromLatin1(QCryptographicHash::hash(code.toUtf8(), QCryptographicHash::Sha256).toHex());
}
