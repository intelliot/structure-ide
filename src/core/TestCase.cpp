#include "core/TestCase.h"

namespace {
QString decodeSeedText(QString value)
{
    value.replace("\\r\\n", "\n");
    value.replace("\\n", "\n");
    value.replace("\\t", "\t");
    return value;
}
}

TestCase TestCase::fromJson(const QJsonObject& object)
{
    TestCase test;
    test.name = decodeSeedText(object.value("name").toString());
    test.input = decodeSeedText(object.value("input").toString());
    test.expectedOutput = decodeSeedText(object.value("expected_output").toString());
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
