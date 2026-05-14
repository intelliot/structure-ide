#pragma once

#include <QSqlDatabase>
#include <QString>

class Database {
public:
    Database();
    ~Database();

    bool open();
    bool isOpen() const;
    bool ensureSchema();

    QString databasePath() const;
    QString lastError() const;

    QString setting(const QString& key, const QString& fallback = QString()) const;
    bool setSetting(const QString& key, const QString& value);

    QSqlDatabase connection() const;

private:
    QString connectionName_;
    QString lastError_;
};
