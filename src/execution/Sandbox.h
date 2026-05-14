#pragma once

#include <QString>

class Sandbox {
public:
    static QString normalizeOutput(const QString& output);
    static QString preview(const QString& value, int maxCharacters = 600);
};
