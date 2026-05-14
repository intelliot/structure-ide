#pragma once

#include "core/Attempt.h"
#include "core/Problem.h"
#include "core/ReviewCard.h"
#include "storage/Database.h"

#include <QVector>

class ReviewRepository {
public:
    explicit ReviewRepository(Database& database);

    bool save(const ReviewCard& card);
    QVector<ReviewCard> dueCards() const;
    QVector<ReviewCard> generateCards(const Problem& problem, const Attempt& attempt) const;

private:
    Database& database_;
};
