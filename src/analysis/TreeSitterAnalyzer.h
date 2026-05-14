#pragma once

#include <QString>

class TreeSitterAnalyzer {
public:
    static bool isAvailable();
    static QString statusMessage();
};
