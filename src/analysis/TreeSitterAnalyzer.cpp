#include "analysis/TreeSitterAnalyzer.h"

bool TreeSitterAnalyzer::isAvailable()
{
    return false;
}

QString TreeSitterAnalyzer::statusMessage()
{
    return "Tree-sitter integration is planned after the MVP editor and runner are stable.";
}
