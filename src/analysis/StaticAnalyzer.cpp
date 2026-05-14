#include "analysis/StaticAnalyzer.h"

QStringList StaticAnalyzer::quickCppWarnings(const QString& code)
{
    QStringList warnings;
    if (code.contains("using namespace std;")) {
        warnings.append("using namespace std is common in interviews, but know how to write std:: explicitly.");
    }
    if (code.contains("map<") && !code.contains("unordered_map<")) {
        warnings.append("Check whether ordered map is required. unordered_map is often the intended O(1)-average lookup.");
    }
    if (code.contains(".size() - 1")) {
        warnings.append("Watch unsigned underflow when subtracting from size().");
    }
    if (code.contains("int i = 0") && code.contains(".size()")) {
        warnings.append("If comparing int to size_t, be explicit about casts or use size_t where appropriate.");
    }
    return warnings;
}
