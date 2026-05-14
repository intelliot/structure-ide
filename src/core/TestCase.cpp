#include "core/TestCase.h"

TestCase TestCase::fromJson(const QJsonObject& object)
{
    TestCase test;
    test.name = object.value("name").toString();
    test.input = object.value("input").toString();
    test.expectedOutput = object.value("expected_output").toString();
    test.hidden = object.value("hidden").toBool(false);
    return test;
}

QJsonObject TestCase::toJson() const
{
    return {
        {"name", name},
        {"input", input},
        {"expected_output", expectedOutput},
        {"hidden", hidden},
    };
}
