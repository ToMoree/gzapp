#include "database/sp_call/imageassetrepository.h"

#include "database/base/scopeddatabaseconnection.h"

#include <QSqlError>
#include <QSqlQuery>

namespace gz::database {

DatabaseWriteResult ImageAssetRepository::insert(const domain::ImageAsset &asset) const
{
    if (asset.assetKey.trimmed().isEmpty() || asset.relativePath.trimmed().isEmpty()
        || asset.mimeType.trimmed().isEmpty() || asset.byteSize < 0 || asset.width < 1
        || asset.height < 1) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::InvalidData,
                                           QStringLiteral("图片资源字段无效"));
    }

    ScopedDatabaseConnection connection;
    if (!connection.isOpen()) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::Connection,
                                           connection.errorText());
    }

    QSqlQuery query(connection.database());
    query.prepare(QStringLiteral(
            "INSERT INTO image_assets("
            "asset_key, relative_path, thumbnail_relative_path, mime_type, byte_size, width, "
            "height, created_at) VALUES(?, ?, ?, ?, ?, ?, ?, ?)"));
    query.addBindValue(asset.assetKey);
    query.addBindValue(asset.relativePath);
    query.addBindValue(asset.thumbnailRelativePath.isNull()
                               ? QVariant(QMetaType::fromType<QString>())
                               : QVariant(asset.thumbnailRelativePath));
    query.addBindValue(asset.mimeType);
    query.addBindValue(asset.byteSize);
    query.addBindValue(asset.width);
    query.addBindValue(asset.height);
    query.addBindValue(asset.createdAt);
    if (!query.exec())
        return DatabaseWriteResult::failed(DatabaseErrorCode::Query, query.lastError().text());
    return DatabaseWriteResult::succeeded();
}

DatabaseValueResult<domain::ImageAsset> ImageAssetRepository::load(
        const QString &assetKey) const
{
    ScopedDatabaseConnection connection;
    if (!connection.isOpen()) {
        return DatabaseValueResult<domain::ImageAsset>::failed(DatabaseErrorCode::Connection,
                                                               connection.errorText());
    }

    QSqlQuery query(connection.database());
    query.prepare(QStringLiteral(
            "SELECT asset_key, relative_path, thumbnail_relative_path, mime_type, byte_size, "
            "width, height, created_at FROM image_assets WHERE asset_key = ?"));
    query.addBindValue(assetKey);
    if (!query.exec()) {
        return DatabaseValueResult<domain::ImageAsset>::failed(DatabaseErrorCode::Query,
                                                               query.lastError().text());
    }
    if (!query.next()) {
        return DatabaseValueResult<domain::ImageAsset>::failed(DatabaseErrorCode::NotFound,
                                                               QStringLiteral("图片资源不存在"));
    }

    domain::ImageAsset asset;
    asset.assetKey = query.value(0).toString();
    asset.relativePath = query.value(1).toString();
    asset.thumbnailRelativePath = query.value(2).toString();
    asset.mimeType = query.value(3).toString();
    asset.byteSize = query.value(4).toLongLong();
    asset.width = query.value(5).toInt();
    asset.height = query.value(6).toInt();
    asset.createdAt = query.value(7).toLongLong();
    return DatabaseValueResult<domain::ImageAsset>::succeeded(std::move(asset));
}

DatabaseValueResult<bool> ImageAssetRepository::removeIfUnreferenced(
        const QString &assetKey) const
{
    ScopedDatabaseConnection connection;
    if (!connection.isOpen()) {
        return DatabaseValueResult<bool>::failed(DatabaseErrorCode::Connection,
                                                 connection.errorText());
    }

    QSqlQuery query(connection.database());
    query.prepare(QStringLiteral(
            "DELETE FROM image_assets WHERE asset_key = ? "
            "AND NOT EXISTS (SELECT 1 FROM pattern_image_cards WHERE asset_key = ?) "
            "AND NOT EXISTS (SELECT 1 FROM active_project_asset_refs WHERE asset_key = ?)"));
    query.addBindValue(assetKey);
    query.addBindValue(assetKey);
    query.addBindValue(assetKey);
    if (!query.exec()) {
        return DatabaseValueResult<bool>::failed(DatabaseErrorCode::Query,
                                                 query.lastError().text());
    }
    return DatabaseValueResult<bool>::succeeded(query.numRowsAffected() == 1);
}

} // namespace gz::database
