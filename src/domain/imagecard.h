#pragma once

#include <QString>
#include <QtTypes>

namespace gz::domain {

struct ImageCard
{
    QString id;
    QString localAssetKey;
    qint64 createdAt = 0;

    bool operator==(const ImageCard &) const = default;
};

} // namespace gz::domain
