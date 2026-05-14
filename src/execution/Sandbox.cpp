#include "execution/Sandbox.h"

#include <QStringList>

QString Sandbox::normalizeOutput(const QString& output)
{
    QString normalized = output;
    normalized.replace("\r\n", "\n");
    normalized.replace('\r', '\n');

    const QStringList lines = normalized.split('\n');
    QStringList trimmedLines;
    trimmedLines.reserve(lines.size());
    for (QString line : lines) {
        trimmedLines.append(line.trimmed());
    }

    while (!trimmedLines.isEmpty() && trimmedLines.last().isEmpty()) {
        trimmedLines.removeLast();
    }

    return trimmedLines.join('\n').trimmed();
}

QString Sandbox::preview(const QString& value, int maxCharacters)
{
    if (value.size() <= maxCharacters) {
        return value;
    }
    return value.left(maxCharacters) + "\n...";
}
