#include "database/sp_call/imageassetrepository.h"

#include "database/base/query.h"

namespace gz::database {

DatabaseWriteResult ImageAssetRepository::insert(const domain::ImageAsset& asset) const
{
    if (asset.assetKey.trimmed().isEmpty() || asset.relativePath.trimmed().isEmpty()
        || asset.mimeType.trimmed().isEmpty() || asset.byteSize < 0 || asset.width < 1
        || asset.height < 1) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::InvalidData,
                                           QStringLiteral("图片资源字段无效"));
    }

    Query query(QStringLiteral("image_assets"), QStringLiteral("asset_key"));
    const auto result = query.execute({QStringLiteral(
        "INSERT INTO image_assets("
        "asset_key, relative_path, thumbnail_relative_path, mime_type, byte_size, width, "
        "height, created_at) VALUES(?, ?, ?, ?, ?, ?, ?, ?)"),
        {asset.assetKey,
         asset.relativePath,
         asset.thumbnailRelativePath.isNull()
             ? QVariant(QMetaType::fromType<QString>())
             : QVariant(asset.thumbnailRelativePath),
         asset.mimeType,
         asset.byteSize,
         asset.width,
         asset.height,
         asset.createdAt}});
    if (!result.success) {
        return DatabaseWriteResult::failed(result.error.code, result.error.message);
    }
    return DatabaseWriteResult::succeeded(result.rowsAffected);
}

DatabaseValueResult<domain::ImageAsset> ImageAssetRepository::load(
    const QString& assetKey) const
{
    Query query(QStringLiteral("image_assets"), QStringLiteral("asset_key"));
    const auto result = query.execute({QStringLiteral(
        "SELECT asset_key, relative_path, thumbnail_relative_path, mime_type, byte_size, "
        "width, height, created_at FROM image_assets WHERE asset_key = ?"), {assetKey}});
    if (!result.success) {
        return DatabaseValueResult<domain::ImageAsset>::failed(result.error.code,
                                                               result.error.message);
    }
    if (result.rows.isEmpty()) {
        return DatabaseValueResult<domain::ImageAsset>::failed(DatabaseErrorCode::NotFound,
                                                               QStringLiteral("图片资源不存在"));
    }

    const QVariantMap& row = result.rows.first();
    domain::ImageAsset asset;
    asset.assetKey = row.value(QStringLiteral("asset_key")).toString();
    asset.relativePath = row.value(QStringLiteral("relative_path")).toString();
    asset.thumbnailRelativePath = row.value(QStringLiteral("thumbnail_relative_path")).toString();
    asset.mimeType = row.value(QStringLiteral("mime_type")).toString();
    asset.byteSize = row.value(QStringLiteral("byte_size")).toLongLong();
    asset.width = row.value(QStringLiteral("width")).toInt();
    asset.height = row.value(QStringLiteral("height")).toInt();
    asset.createdAt = row.value(QStringLiteral("created_at")).toLongLong();
    return DatabaseValueResult<domain::ImageAsset>::succeeded(std::move(asset));
}

DatabaseValueResult<bool> ImageAssetRepository::removeIfUnreferenced(
    const QString& assetKey) const
{
    Query query(QStringLiteral("image_assets"), QStringLiteral("asset_key"));
    const auto result = query.execute({QStringLiteral(
        "DELETE FROM image_assets WHERE asset_key = ? "
        "AND NOT EXISTS (SELECT 1 FROM pattern_image_cards WHERE asset_key = ?) "
        "AND NOT EXISTS (SELECT 1 FROM active_project_asset_refs WHERE asset_key = ?)"),
        {assetKey, assetKey, assetKey}});
    if (!result.success) {
        return DatabaseValueResult<bool>::failed(result.error.code, result.error.message);
    }
    return DatabaseValueResult<bool>::succeeded(result.rowsAffected == 1);
}

} // namespace gz::database
