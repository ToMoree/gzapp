#pragma once

#include "database/base/databaseresult.h"
#include "domain/imagecard.h"

#include <QUrl>

#include <functional>

namespace gz::database { class ImageAssetRepository; }

namespace gz::application {

class PatternImageService
{
public:
    using Clock = std::function<qint64()>;
    using IdGenerator = std::function<QString()>;

    PatternImageService(database::ImageAssetRepository &repository,
                        QString dataRoot,
                        Clock clock = {},
                        IdGenerator idGenerator = {});

    [[nodiscard]] database::DatabaseValueResult<domain::ImageCard> importImage(
            const QUrl &sourceUrl) const;
    [[nodiscard]] QUrl localUrl(const QString &assetKey) const;
    [[nodiscard]] database::DatabaseValueResult<bool> removeIfUnreferenced(
            const QString &assetKey) const;

private:
    database::ImageAssetRepository &m_repository;
    QString m_dataRoot;
    Clock m_clock;
    IdGenerator m_idGenerator;
};

} // namespace gz::application
