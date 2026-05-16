#include "storage/Database.h"

#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QPair>
#include <QVector>
#include <QtGlobal>

namespace {
bool ensureColumn(QSqlDatabase database,
                  const QString& table,
                  const QString& column,
                  const QString& definition,
                  QString* error)
{
    QSqlQuery columns(database);
    if (!columns.exec(QStringLiteral("PRAGMA table_info(%1)").arg(table))) {
        if (error) {
            *error = columns.lastError().text();
        }
        return false;
    }

    while (columns.next()) {
        if (columns.value(1).toString() == column) {
            return true;
        }
    }

    QSqlQuery alter(database);
    const QString statement = QStringLiteral("ALTER TABLE %1 ADD COLUMN %2 %3").arg(table, column, definition);
    if (!alter.exec(statement)) {
        if (error) {
            *error = alter.lastError().text();
        }
        return false;
    }
    return true;
}
}

Database::Database()
    : connectionName_("structure-main")
{
}

Database::~Database()
{
    if (QSqlDatabase::contains(connectionName_)) {
        QSqlDatabase db = QSqlDatabase::database(connectionName_);
        db.close();
        QSqlDatabase::removeDatabase(connectionName_);
    }
}

bool Database::open()
{
    const QString path = databasePath();
    QDir().mkpath(QFileInfo(path).absolutePath());

    QSqlDatabase db = QSqlDatabase::contains(connectionName_)
        ? QSqlDatabase::database(connectionName_)
        : QSqlDatabase::addDatabase("QSQLITE", connectionName_);
    db.setDatabaseName(path);

    if (!db.open()) {
        lastError_ = db.lastError().text();
        return false;
    }

    return ensureSchema();
}

bool Database::isOpen() const
{
    return QSqlDatabase::contains(connectionName_) && QSqlDatabase::database(connectionName_).isOpen();
}

bool Database::ensureSchema()
{
    QSqlQuery query(connection());
    const QStringList statements = {
        R"SQL(CREATE TABLE IF NOT EXISTS problems (
            id TEXT PRIMARY KEY,
            title TEXT NOT NULL,
            difficulty TEXT NOT NULL,
            tags_json TEXT NOT NULL,
            statement TEXT NOT NULL,
            examples_json TEXT NOT NULL,
            constraints_json TEXT NOT NULL,
            cpp_starter_code TEXT NOT NULL,
            python_starter_code TEXT,
            sample_tests_json TEXT NOT NULL,
            hidden_tests_json TEXT NOT NULL,
            expected_time_complexity TEXT,
            expected_space_complexity TEXT,
            primary_pattern TEXT,
            teaching_notes_json TEXT
        ))SQL",
        R"SQL(CREATE TABLE IF NOT EXISTS attempts (
            id TEXT PRIMARY KEY,
            problem_id TEXT NOT NULL,
            language TEXT NOT NULL,
            mode TEXT NOT NULL,
            code TEXT NOT NULL,
            elapsed_seconds INTEGER,
            run_count INTEGER,
            hint_level_used INTEGER,
            passed_sample_tests INTEGER,
            passed_hidden_tests INTEGER,
            compiled INTEGER,
            ran INTEGER,
            timed_out INTEGER,
            execution_elapsed_ms INTEGER,
            user_time_complexity TEXT,
            user_space_complexity TEXT,
            compiler_stdout TEXT,
            compiler_stderr TEXT,
            runtime_stdout TEXT,
            runtime_stderr TEXT,
            test_results_json TEXT,
            code_metrics_json TEXT,
            ai_feedback TEXT,
            created_at TEXT NOT NULL
        ))SQL",
        R"SQL(CREATE TABLE IF NOT EXISTS solutions (
            id TEXT PRIMARY KEY,
            problem_id TEXT NOT NULL,
            language TEXT NOT NULL,
            mode TEXT NOT NULL,
            code TEXT NOT NULL,
            code_hash TEXT NOT NULL,
            source TEXT NOT NULL,
            elapsed_seconds INTEGER,
            run_count INTEGER,
            hint_level_used INTEGER,
            code_metrics_json TEXT,
            created_at TEXT NOT NULL,
            updated_at TEXT NOT NULL
        ))SQL",
        R"SQL(CREATE UNIQUE INDEX IF NOT EXISTS idx_solutions_problem_language_hash
            ON solutions(problem_id, language, code_hash)
        )SQL",
        R"SQL(CREATE INDEX IF NOT EXISTS idx_solutions_problem_updated
            ON solutions(problem_id, updated_at)
        )SQL",
        R"SQL(CREATE TABLE IF NOT EXISTS review_cards (
            id TEXT PRIMARY KEY,
            problem_id TEXT,
            type TEXT NOT NULL,
            front TEXT NOT NULL,
            back TEXT NOT NULL,
            interval_days INTEGER NOT NULL,
            ease_factor INTEGER NOT NULL,
            due_date TEXT NOT NULL,
            created_at TEXT NOT NULL
        ))SQL",
        R"SQL(CREATE TABLE IF NOT EXISTS sessions (
            id TEXT PRIMARY KEY,
            mode TEXT NOT NULL,
            started_at TEXT NOT NULL,
            ended_at TEXT,
            total_attempts INTEGER,
            total_hints INTEGER,
            solved_count INTEGER
        ))SQL",
        R"SQL(CREATE TABLE IF NOT EXISTS settings (
            key TEXT PRIMARY KEY,
            value TEXT NOT NULL
        ))SQL",
    };

    for (const QString& statement : statements) {
        if (!query.exec(statement)) {
            lastError_ = query.lastError().text();
            return false;
        }
    }

    const QVector<QPair<QString, QString>> attemptColumns = {
        {"compiled", "INTEGER DEFAULT 0"},
        {"ran", "INTEGER DEFAULT 0"},
        {"timed_out", "INTEGER DEFAULT 0"},
        {"execution_elapsed_ms", "INTEGER DEFAULT 0"},
        {"compiler_stdout", "TEXT"},
        {"compiler_stderr", "TEXT"},
        {"runtime_stdout", "TEXT"},
        {"runtime_stderr", "TEXT"},
        {"test_results_json", "TEXT DEFAULT '[]'"},
        {"code_metrics_json", "TEXT DEFAULT '{}'"},
    };
    for (const auto& column : attemptColumns) {
        if (!ensureColumn(connection(), "attempts", column.first, column.second, &lastError_)) {
            return false;
        }
    }

    const QString oldDefaultEndpoint = "http://localhost:8080/v1/chat/completions";
    const QString oldOllamaEndpoint = "http://localhost:11434/v1/chat/completions";
    const QString ollamaEndpoint = "http://127.0.0.1:11434/v1/chat/completions";
    const QString currentEndpoint = setting("llm_endpoint");
    setSetting("llm_endpoint", currentEndpoint.isEmpty() || currentEndpoint == oldDefaultEndpoint || currentEndpoint == oldOllamaEndpoint
        ? ollamaEndpoint
        : currentEndpoint);

    const QString currentModel = setting("llm_model");
    setSetting("llm_model", currentModel.isEmpty() || currentModel == "gemma-4" || currentModel == "gemma4:e4b"
        ? QStringLiteral("gemma4:e2b")
        : currentModel);

    const QString currentTemperature = setting("llm_temperature");
    setSetting("llm_temperature", currentTemperature.isEmpty() || currentTemperature == "1.0" || currentTemperature == "0.4" ? QStringLiteral("0.2") : currentTemperature);
    const QString currentMaxTokens = setting("llm_max_tokens");
    const int maxTokens = currentMaxTokens.toInt();
    setSetting("llm_max_tokens", currentMaxTokens.isEmpty() || maxTokens == 256 || maxTokens > 512 ? QStringLiteral("512") : currentMaxTokens);
    const QString currentTimeout = setting("llm_timeout_ms");
    setSetting("llm_timeout_ms", currentTimeout.isEmpty() || currentTimeout.toInt() > 10000 ? QStringLiteral("10000") : currentTimeout);
    setSetting("llm_keep_alive", setting("llm_keep_alive", "1h"));
    setSetting("llm_warmup_on_start", setting("llm_warmup_on_start", "true"));
    const QString currentCppStandard = setting("cpp_standard");
    setSetting("cpp_standard", currentCppStandard.isEmpty() || currentCppStandard == "c++17" ? QStringLiteral("c++20") : currentCppStandard);
    setSetting("compiler_path", setting("compiler_path", "clang++"));
    setSetting("python_path", setting("python_path", "python3"));
    setSetting("default_mode", setting("default_mode", "Interview"));
    setSetting("default_language", setting("default_language", "C++"));
    setSetting("max_hint_level", setting("max_hint_level", "6"));
    setSetting("theme", setting("theme", "dark"));

    return true;
}

QString Database::databasePath() const
{
    const QString overridePath = qEnvironmentVariable("STRUCTURE_DB_PATH");
    if (!overridePath.isEmpty()) {
        return overridePath;
    }

    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty()) {
        base = QDir::homePath() + "/Library/Application Support/Structure";
    }
    return QDir(base).filePath("structure.sqlite");
}

QString Database::lastError() const
{
    return lastError_;
}

QString Database::setting(const QString& key, const QString& fallback) const
{
    if (!isOpen()) {
        return fallback;
    }

    QSqlQuery query(connection());
    query.prepare("SELECT value FROM settings WHERE key = ?");
    query.addBindValue(key);
    if (!query.exec() || !query.next()) {
        return fallback;
    }
    return query.value(0).toString();
}

bool Database::setSetting(const QString& key, const QString& value)
{
    if (!isOpen()) {
        return false;
    }

    QSqlQuery query(connection());
    query.prepare("INSERT INTO settings(key, value) VALUES(?, ?) "
                  "ON CONFLICT(key) DO UPDATE SET value = excluded.value");
    query.addBindValue(key);
    query.addBindValue(value);
    if (!query.exec()) {
        lastError_ = query.lastError().text();
        return false;
    }
    return true;
}

QSqlDatabase Database::connection() const
{
    return QSqlDatabase::database(connectionName_);
}
