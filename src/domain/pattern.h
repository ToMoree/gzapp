#pragma once

#include "domain/imagecard.h"
#include "domain/round.h"

#include <QList>
#include <QString>
#include <QtTypes>

namespace gz::domain {

enum class PatternStatus
{
    Draft,
    Ready,
};

struct Pattern
{
    QString id;
    QString name;
    PatternStatus status = PatternStatus::Draft;
    QString rawText;
    QList<Round> rounds;
    QList<ImageCard> imageCards;
    qint64 createdAt = 0;
    qint64 updatedAt = 0;

    bool operator==(const Pattern &) const = default;
};

struct PatternSnapshot
{
    static constexpr int kCurrentSchemaVersion = 1;

    int schemaVersion = kCurrentSchemaVersion;
    QString patternId;
    QString name;
    QList<Round> rounds;
    QList<ImageCard> imageCards;

    bool operator==(const PatternSnapshot &) const = default;
};

} // namespace gz::domain
