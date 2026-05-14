#include "storage/ProblemRepository.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
QString jsonArrayString(const QJsonArray& array)
{
    return QString::fromUtf8(QJsonDocument(array).toJson(QJsonDocument::Compact));
}

QJsonArray parseArray(const QString& json)
{
    return QJsonDocument::fromJson(json.toUtf8()).array();
}

QJsonArray stringsToJson(const QStringList& strings)
{
    QJsonArray array;
    for (const QString& value : strings) {
        array.append(value);
    }
    return array;
}

QJsonArray testsToJson(const QVector<TestCase>& tests)
{
    QJsonArray array;
    for (const TestCase& test : tests) {
        array.append(test.toJson());
    }
    return array;
}

QStringList stringsFromJson(const QString& json)
{
    QStringList values;
    for (const QJsonValue& value : parseArray(json)) {
        values.append(value.toString());
    }
    return values;
}

QVector<TestCase> testsFromJson(const QString& json)
{
    QVector<TestCase> tests;
    for (const QJsonValue& value : parseArray(json)) {
        tests.append(TestCase::fromJson(value.toObject()));
    }
    return tests;
}
}

ProblemRepository::ProblemRepository(Database& database)
    : database_(database)
{
}

bool ProblemRepository::seedIfEmpty()
{
    QSqlQuery countQuery(database_.connection());
    if (!countQuery.exec("SELECT COUNT(*) FROM problems") || !countQuery.next()) {
        return false;
    }

    if (countQuery.value(0).toInt() > 0) {
        return true;
    }

    QFile seedFile(":/data/seed_problems.json");
    if (!seedFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }

    const QJsonDocument document = QJsonDocument::fromJson(seedFile.readAll());
    const QJsonArray problems = document.object().value("problems").toArray();
    for (const QJsonValue& value : problems) {
        if (!saveProblem(Problem::fromJson(value.toObject()))) {
            return false;
        }
    }

    return true;
}

QVector<Problem> ProblemRepository::allProblems() const
{
    QVector<Problem> problems;
    QSqlQuery query(database_.connection());
    query.exec("SELECT id, title, difficulty, tags_json, statement, examples_json, constraints_json, "
               "cpp_starter_code, python_starter_code, sample_tests_json, hidden_tests_json, "
               "expected_time_complexity, expected_space_complexity, primary_pattern, teaching_notes_json "
               "FROM problems ORDER BY rowid");

    while (query.next()) {
        Problem problem;
        problem.id = query.value(0).toString();
        problem.title = query.value(1).toString();
        problem.difficulty = query.value(2).toString();
        problem.tags = stringsFromJson(query.value(3).toString());
        problem.statement = query.value(4).toString();
        problem.examples = stringsFromJson(query.value(5).toString());
        problem.constraints = stringsFromJson(query.value(6).toString());
        problem.cppStarterCode = query.value(7).toString();
        problem.pythonStarterCode = query.value(8).toString();
        problem.sampleTests = testsFromJson(query.value(9).toString());
        problem.hiddenTests = testsFromJson(query.value(10).toString());
        problem.expectedTimeComplexity = query.value(11).toString();
        problem.expectedSpaceComplexity = query.value(12).toString();
        problem.primaryPattern = query.value(13).toString();
        problem.teachingNotes = stringsFromJson(query.value(14).toString());
        problems.append(problem);
    }

    return problems;
}

Problem ProblemRepository::problemById(const QString& id) const
{
    for (const Problem& problem : allProblems()) {
        if (problem.id == id) {
            return problem;
        }
    }
    return {};
}

bool ProblemRepository::saveProblem(const Problem& problem)
{
    QSqlQuery query(database_.connection());
    query.prepare("INSERT INTO problems(id, title, difficulty, tags_json, statement, examples_json, constraints_json, "
                  "cpp_starter_code, python_starter_code, sample_tests_json, hidden_tests_json, "
                  "expected_time_complexity, expected_space_complexity, primary_pattern, teaching_notes_json) "
                  "VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");
    query.addBindValue(problem.id);
    query.addBindValue(problem.title);
    query.addBindValue(problem.difficulty);
    query.addBindValue(jsonArrayString(stringsToJson(problem.tags)));
    query.addBindValue(problem.statement);
    query.addBindValue(jsonArrayString(stringsToJson(problem.examples)));
    query.addBindValue(jsonArrayString(stringsToJson(problem.constraints)));
    query.addBindValue(problem.cppStarterCode);
    query.addBindValue(problem.pythonStarterCode);
    query.addBindValue(jsonArrayString(testsToJson(problem.sampleTests)));
    query.addBindValue(jsonArrayString(testsToJson(problem.hiddenTests)));
    query.addBindValue(problem.expectedTimeComplexity);
    query.addBindValue(problem.expectedSpaceComplexity);
    query.addBindValue(problem.primaryPattern);
    query.addBindValue(jsonArrayString(stringsToJson(problem.teachingNotes)));
    return query.exec();
}
