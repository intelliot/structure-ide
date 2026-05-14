#pragma once

#include "core/TestCase.h"

#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVector>

struct Problem {
    QString id;
    QString title;
    QString difficulty;
    QStringList tags;
    QString statement;
    QStringList examples;
    QStringList constraints;
    QString cppStarterCode;
    QString pythonStarterCode;
    QVector<TestCase> sampleTests;
    QVector<TestCase> hiddenTests;
    QString expectedTimeComplexity;
    QString expectedSpaceComplexity;
    QString primaryPattern;
    QStringList teachingNotes;

    static Problem fromJson(const QJsonObject& object);
    QJsonObject toJson() const;
};
