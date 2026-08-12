#include "application/imagerecognitionservice.h"

#include <QImage>
#include <QImageReader>
#include <QTemporaryFile>

#include <cmath>

namespace gz::application {

ImageRecognitionService::ImageRecognitionService(recognition::OcrEngine &engine)
    : m_engine(engine)
{
}

bool ImageRecognitionService::isAvailable() const { return m_engine.isAvailable(); }
QString ImageRecognitionService::unavailableReason() const { return m_engine.unavailableReason(); }

recognition::OcrResult ImageRecognitionService::recognizeText(
        const QString &imagePath, const QRectF &normalizedCrop) const
{
    if (imagePath.trimmed().isEmpty()) {
        return {false, {}, QStringLiteral("请先选择图片")};
    }
    const QRectF imageBounds(0, 0, 1, 1);
    if (!normalizedCrop.isValid() || !imageBounds.contains(normalizedCrop)) {
        return {false, {}, QStringLiteral("裁剪区域无效，请重新框选")};
    }
    const bool requiresLocalCopy = imagePath.startsWith(QStringLiteral("content:"));
    if (normalizedCrop == imageBounds && !requiresLocalCopy) {
        return m_engine.recognize(imagePath);
    }

    QImageReader reader(imagePath);
    reader.setAutoTransform(true);
    const QSize sourceSize = reader.size();
    constexpr qint64 maxPixels = 24LL * 1024LL * 1024LL;
    if (!sourceSize.isValid()) {
        return {false, {}, QStringLiteral("无法读取该图片格式")};
    }
    if (qint64(sourceSize.width()) * qint64(sourceSize.height()) > maxPixels) {
        return {false, {}, QStringLiteral("图片超过 2400 万像素限制")};
    }

    const QImage source = reader.read();
    if (source.isNull()) {
        return {false, {}, QStringLiteral("无法读取该图片格式")};
    }
    const int left = std::clamp(
            static_cast<int>(std::floor(normalizedCrop.left() * source.width())),
            0, source.width() - 1);
    const int top = std::clamp(
            static_cast<int>(std::floor(normalizedCrop.top() * source.height())),
            0, source.height() - 1);
    const int right = std::clamp(
            static_cast<int>(std::ceil(normalizedCrop.right() * source.width())),
            left + 1, source.width());
    const int bottom = std::clamp(
            static_cast<int>(std::ceil(normalizedCrop.bottom() * source.height())),
            top + 1, source.height());
    const QImage cropped = normalizedCrop == imageBounds
            ? source : source.copy(left, top, right - left, bottom - top);

    QTemporaryFile temporaryFile(QStringLiteral("gz_app_crop_XXXXXX.png"));
    if (!temporaryFile.open() || !cropped.save(&temporaryFile, "PNG")) {
        return {false, {}, QStringLiteral("无法创建裁剪图片")};
    }
    temporaryFile.flush();
    return m_engine.recognize(temporaryFile.fileName());
}

} // namespace gz::application
