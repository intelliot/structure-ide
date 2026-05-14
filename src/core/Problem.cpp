#include "core/Problem.h"

#include <QJsonArray>
#include <QJsonValue>

namespace {
QString decodeSeedText(QString value)
{
    value.replace("\\r\\n", "\n");
    value.replace("\\n", "\n");
    value.replace("\\t", "\t");
    return value;
}

QStringList stringListFromJson(const QJsonArray& array)
{
    QStringList values;
    for (const QJsonValue& value : array) {
        values.append(decodeSeedText(value.toString()));
    }
    return values;
}

QJsonArray stringListToJson(const QStringList& values)
{
    QJsonArray array;
    for (const QString& value : values) {
        array.append(value);
    }
    return array;
}

QVector<TestCase> testsFromJson(const QJsonArray& array)
{
    QVector<TestCase> tests;
    for (const QJsonValue& value : array) {
        tests.append(TestCase::fromJson(value.toObject()));
    }
    return tests;
}

QJsonArray testsToJson(const QVector<TestCase>& tests)
{
    QJsonArray array;
    for (const TestCase& test : tests) {
        array.append(test.toJson());
    }
    return array;
}
}

Problem Problem::fromJson(const QJsonObject& object)
{
    Problem problem;
    problem.id = decodeSeedText(object.value("id").toString());
    problem.title = decodeSeedText(object.value("title").toString());
    problem.difficulty = decodeSeedText(object.value("difficulty").toString());
    problem.tags = stringListFromJson(object.value("tags").toArray());
    problem.statement = decodeSeedText(object.value("statement").toString());
    problem.examples = stringListFromJson(object.value("examples").toArray());
    problem.constraints = stringListFromJson(object.value("constraints").toArray());
    problem.cppStarterCode = decodeSeedText(object.value("cpp_starter_code").toString());
    problem.pythonStarterCode = decodeSeedText(object.value("python_starter_code").toString());
    problem.sampleTests = testsFromJson(object.value("sample_tests").toArray());
    problem.hiddenTests = testsFromJson(object.value("hidden_tests").toArray());
    problem.expectedTimeComplexity = decodeSeedText(object.value("expected_time_complexity").toString());
    problem.expectedSpaceComplexity = decodeSeedText(object.value("expected_space_complexity").toString());
    problem.primaryPattern = decodeSeedText(object.value("primary_pattern").toString());
    problem.teachingNotes = stringListFromJson(object.value("teaching_notes").toArray());
    return problem;
}

QJsonObject Problem::toJson() const
{
    return {
        {"id", id},
        {"title", title},
        {"difficulty", difficulty},
        {"tags", stringListToJson(tags)},
        {"statement", statement},
        {"examples", stringListToJson(examples)},
        {"constraints", stringListToJson(constraints)},
        {"cpp_starter_code", cppStarterCode},
        {"python_starter_code", pythonStarterCode},
        {"sample_tests", testsToJson(sampleTests)},
        {"hidden_tests", testsToJson(hiddenTests)},
        {"expected_time_complexity", expectedTimeComplexity},
        {"expected_space_complexity", expectedSpaceComplexity},
        {"primary_pattern", primaryPattern},
        {"teaching_notes", stringListToJson(teachingNotes)},
    };
}
