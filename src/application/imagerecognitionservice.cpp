#include "application/imagerecognitionservice.h"

namespace gz::application {

ImageRecognitionService::ImageRecognitionService(recognition::OcrEngine &engine)
    : m_engine(engine)
{
}

bool ImageRecognitionService::isAvailable() const { return m_engine.isAvailable(); }
QString ImageRecognitionService::unavailableReason() const { return m_engine.unavailableReason(); }

recognition::OcrResult ImageRecognitionService::recognizeText(const QString &imagePath) const
{
    if (imagePath.trimmed().isEmpty()) {
        return {false, {}, QStringLiteral("请先选择图片")};
    }
    return m_engine.recognize(imagePath);
}

} // namespace gz::application
