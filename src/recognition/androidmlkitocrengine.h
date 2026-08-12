#pragma once

#include "recognition/ocrengine.h"

namespace gz::recognition {

class AndroidMlKitOcrEngine final : public OcrEngine
{
public:
    [[nodiscard]] bool isAvailable() const override;
    [[nodiscard]] QString unavailableReason() const override;
    [[nodiscard]] OcrResult recognize(const QString &imagePath) const override;
};

} // namespace gz::recognition
