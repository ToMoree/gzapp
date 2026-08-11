#pragma once

#include "recognition/ocrengine.h"

namespace gz::recognition {

class TesseractOcrEngine final : public OcrEngine
{
public:
    explicit TesseractOcrEngine(QString executable = {});

    [[nodiscard]] bool isAvailable() const override;
    [[nodiscard]] QString unavailableReason() const override;
    [[nodiscard]] OcrResult recognize(const QString &imagePath) const override;

private:
    QString m_executable;
};

} // namespace gz::recognition
