#pragma once

#include "recognition/ocrengine.h"

namespace gz::application {

class ImageRecognitionService
{
public:
    explicit ImageRecognitionService(recognition::OcrEngine &engine);

    [[nodiscard]] bool isAvailable() const;
    [[nodiscard]] QString unavailableReason() const;
    [[nodiscard]] recognition::OcrResult recognizeText(const QString &imagePath) const;

private:
    recognition::OcrEngine &m_engine;
};

} // namespace gz::application
