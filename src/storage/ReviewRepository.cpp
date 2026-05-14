#include "storage/ReviewRepository.h"

#include <QDate>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>

ReviewRepository::ReviewRepository(Database& database)
    : database_(database)
{
}

bool ReviewRepository::save(const ReviewCard& card)
{
    QSqlQuery query(database_.connection());
    query.prepare("INSERT INTO review_cards(id, problem_id, type, front, back, interval_days, ease_factor, due_date, created_at) "
                  "VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?)");
    query.addBindValue(card.id);
    query.addBindValue(card.problemId);
    query.addBindValue(card.type);
    query.addBindValue(card.front);
    query.addBindValue(card.back);
    query.addBindValue(card.intervalDays);
    query.addBindValue(card.easeFactor);
    query.addBindValue(card.dueDate.toString(Qt::ISODate));
    query.addBindValue(card.createdAt.toString(Qt::ISODate));
    return query.exec();
}

QVector<ReviewCard> ReviewRepository::dueCards() const
{
    QVector<ReviewCard> cards;
    QSqlQuery query(database_.connection());
    query.prepare("SELECT id, problem_id, type, front, back, interval_days, ease_factor, due_date, created_at "
                  "FROM review_cards WHERE due_date <= ? ORDER BY due_date LIMIT 25");
    query.addBindValue(QDate::currentDate().toString(Qt::ISODate));
    query.exec();

    while (query.next()) {
        ReviewCard card;
        card.id = query.value(0).toString();
        card.problemId = query.value(1).toString();
        card.type = query.value(2).toString();
        card.front = query.value(3).toString();
        card.back = query.value(4).toString();
        card.intervalDays = query.value(5).toInt();
        card.easeFactor = query.value(6).toInt();
        card.dueDate = QDate::fromString(query.value(7).toString(), Qt::ISODate);
        card.createdAt = QDateTime::fromString(query.value(8).toString(), Qt::ISODate);
        cards.append(card);
    }

    return cards;
}

QVector<ReviewCard> ReviewRepository::generateCards(const Problem& problem, const Attempt& attempt) const
{
    const QDate today = QDate::currentDate();
    const QDateTime now = QDateTime::currentDateTimeUtc();

    ReviewCard pattern;
    pattern.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    pattern.problemId = problem.id;
    pattern.type = "pattern";
    pattern.front = "What pattern should you recognize for " + problem.title + "?";
    pattern.back = problem.primaryPattern.isEmpty() ? "Name the data structure or traversal pattern before coding." : problem.primaryPattern;
    pattern.intervalDays = 1;
    pattern.dueDate = today.addDays(pattern.intervalDays);
    pattern.createdAt = now;

    ReviewCard complexity;
    complexity.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    complexity.problemId = problem.id;
    complexity.type = "complexity";
    complexity.front = "What target Big O should your solution hit for " + problem.title + "?";
    complexity.back = "Time: " + problem.expectedTimeComplexity + ", Space: " + problem.expectedSpaceComplexity + ".";
    complexity.intervalDays = attempt.passedHiddenTests ? 3 : 1;
    complexity.dueDate = today.addDays(complexity.intervalDays);
    complexity.createdAt = now;

    ReviewCard independence;
    independence.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    independence.problemId = problem.id;
    independence.type = "mistake";
    independence.front = "What should you do before asking for a high-level hint on this pattern?";
    independence.back = "State inputs/outputs, brute force, edge cases, and the target complexity out loud first.";
    independence.intervalDays = 1;
    independence.dueDate = today.addDays(1);
    independence.createdAt = now;

    return {pattern, complexity, independence};
}
