#pragma once

#include "database/base/databaseresult.h"
#include "domain/imageasset.h"

#include <QString>

namespace gz::database {

class ImageAssetRepository
{
public:
    [[nodiscard]] DatabaseWriteResult insert(const domain::ImageAsset &asset) const;
    [[nodiscard]] DatabaseValueResult<domain::ImageAsset> load(const QString &assetKey) const;
    [[nodiscard]] DatabaseValueResult<bool> removeIfUnreferenced(const QString &assetKey) const;
};

} // namespace gz::database
