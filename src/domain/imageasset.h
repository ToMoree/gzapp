#pragma once

#include <QString>
#include <QtTypes>

namespace gz::domain {

struct ImageAsset
{
    QString assetKey;
    QString relativePath;
    QString thumbnailRelativePath;
    QString mimeType;
    qint64 byteSize = 0;
    int width = 0;
    int height = 0;
    qint64 createdAt = 0;

    bool operator==(const ImageAsset &) const = default;
};

} // namespace gz::domain
