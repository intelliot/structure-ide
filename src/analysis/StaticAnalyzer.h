#pragma once

#include <QString>
#include <QStringList>

class StaticAnalyzer {
public:
    static QStringList quickCppWarnings(const QString& code);
};
