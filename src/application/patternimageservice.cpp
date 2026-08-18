#include "application/patternimageservice.h"

#include "database/sp_call/imageassetrepository.h"
#include "domain/imageasset.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QUuid>

namespace gz::application {
namespace {

qint64 currentTime() { return QDateTime::currentMSecsSinceEpoch(); }
QString createId() { return QUuid::createUuid().toString(QUuid::WithoutBraces); }

template<typename T>
database::DatabaseValueResult<T> invalid(QString message)
{
    return database::DatabaseValueResult<T>::failed(
            database::DatabaseErrorCode::InvalidData, std::move(message));
}

} // namespace

PatternImageService::PatternImageService(database::ImageAssetRepository &repository,
                                         QString dataRoot,
                                         Clock clock,
                                         IdGenerator idGenerator)
    : m_repository(repository)
    , m_dataRoot(std::move(dataRoot))
    , m_clock(clock ? std::move(clock) : Clock(currentTime))
    , m_idGenerator(idGenerator ? std::move(idGenerator) : IdGenerator(createId))
{
}

database::DatabaseValueResult<domain::ImageCard> PatternImageService::importImage(
        const QUrl &sourceUrl) const
{
    if (!sourceUrl.isValid() || sourceUrl.isEmpty()) {
        return invalid<domain::ImageCard>(QStringLiteral("请选择有效图片"));
    }

    const QString sourcePath = sourceUrl.isLocalFile() ? sourceUrl.toLocalFile() : sourceUrl.toString();
    QImageReader reader(sourcePath);
    reader.setAutoTransform(true);
    const QSize sourceSize = reader.size();
    constexpr qint64 maxPixels = 24LL * 1024LL * 1024LL;
    if (!sourceSize.isValid()
            || qint64(sourceSize.width()) * qint64(sourceSize.height()) > maxPixels) {
        return invalid<domain::ImageCard>(QStringLiteral("图片无效或超过 2400 万像素限制"));
    }

    QImage image = reader.read();
    if (image.isNull()) {
        return invalid<domain::ImageCard>(QStringLiteral("无法读取该图片格式"));
    }
    constexpr int maxEdge = 2048;
    if (image.width() > maxEdge || image.height() > maxEdge) {
        image = image.scaled(maxEdge, maxEdge, Qt::KeepAspectRatio,
                             Qt::SmoothTransformation);
    }

    const QString assetKey = m_idGenerator();
    const qint64 now = m_clock();
    if (assetKey.isEmpty() || now < 0 || m_dataRoot.trimmed().isEmpty()) {
        return invalid<domain::ImageCard>(QStringLiteral("无法创建图片资源"));
    }
    const bool hasAlpha = image.hasAlphaChannel();
    const QString extension = hasAlpha ? QStringLiteral("png") : QStringLiteral("jpg");
    const QString relativePath = QStringLiteral("images/%1.%2").arg(assetKey, extension);
    const QString absolutePath = QDir(m_dataRoot).filePath(relativePath);
    if (!QDir().mkpath(QFileInfo(absolutePath).absolutePath())
            || !image.save(absolutePath, hasAlpha ? "PNG" : "JPG", hasAlpha ? -1 : 88)) {
        return invalid<domain::ImageCard>(QStringLiteral("无法保存图片到应用目录"));
    }

    const QFileInfo storedFile(absolutePath);
    domain::ImageAsset asset{assetKey,
                             relativePath,
                             {},
                             hasAlpha ? QStringLiteral("image/png")
                                      : QStringLiteral("image/jpeg"),
                             storedFile.size(),
                             image.width(),
                             image.height(),
                             now};
    const auto inserted = m_repository.insert(asset);
    if (!inserted.success) {
        QFile::remove(absolutePath);
        return database::DatabaseValueResult<domain::ImageCard>::failed(
                inserted.error.code, inserted.error.message);
    }
    return database::DatabaseValueResult<domain::ImageCard>::succeeded(
            {m_idGenerator(), assetKey, now});
}

QUrl PatternImageService::localUrl(const QString &assetKey) const
{
    const auto loaded = m_repository.load(assetKey);
    if (!loaded.isSuccess()) return {};
    const QString path = QDir(m_dataRoot).filePath(loaded.value->relativePath);
    return QFileInfo::exists(path) ? QUrl::fromLocalFile(path) : QUrl{};
}

database::DatabaseValueResult<bool> PatternImageService::removeIfUnreferenced(
        const QString &assetKey) const
{
    const auto loaded = m_repository.load(assetKey);
    if (!loaded.isSuccess()) {
        return database::DatabaseValueResult<bool>::failed(
                loaded.error.code, loaded.error.message);
    }
    const auto removed = m_repository.removeIfUnreferenced(assetKey);
    if (!removed.isSuccess() || !*removed.value) return removed;
    QFile::remove(QDir(m_dataRoot).filePath(loaded.value->relativePath));
    if (!loaded.value->thumbnailRelativePath.isEmpty()) {
        QFile::remove(QDir(m_dataRoot).filePath(loaded.value->thumbnailRelativePath));
    }
    return removed;
}

} // namespace gz::application
