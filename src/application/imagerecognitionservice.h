#pragma once

#include "recognition/ocrengine.h"

#include <QRectF>

namespace gz::application {

class ImageRecognitionService
{
public:
    explicit ImageRecognitionService(recognition::OcrEngine &engine);

    [[nodiscard]] bool isAvailable() const;
    [[nodiscard]] QString unavailableReason() const;
    [[nodiscard]] recognition::OcrResult recognizeText(
            const QString &imagePath,
            const QRectF &normalizedCrop = QRectF(0, 0, 1, 1)) const;

private:
    recognition::OcrEngine &m_engine;
};

} // namespace gz::application
