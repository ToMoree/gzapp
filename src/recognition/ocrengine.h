#pragma once

#include "domain/recognizedtext.h"

#include <QString>

namespace gz::recognition {

struct OcrResult
{
    bool success = false;
    domain::RecognizedText recognized;
    QString error;
};

class OcrEngine
{
public:
    virtual ~OcrEngine() = default;

    [[nodiscard]] virtual bool isAvailable() const = 0;
    [[nodiscard]] virtual QString unavailableReason() const = 0;
    [[nodiscard]] virtual OcrResult recognize(const QString &imagePath) const = 0;
};

} // namespace gz::recognition
