#include "recognition/androidmlkitocrengine.h"

#include <QFileInfo>
#include <QJniObject>

namespace gz::recognition {
namespace {

constexpr auto kBridgeClass = "com/tomoree/gzapp/AndroidOcrBridge";

}

bool AndroidMlKitOcrEngine::isAvailable() const
{
    return QJniObject::isClassAvailable(kBridgeClass);
}

QString AndroidMlKitOcrEngine::unavailableReason() const
{
    return isAvailable()
            ? QString{}
            : QStringLiteral("Android 内置文字识别组件未正确打包");
}

OcrResult AndroidMlKitOcrEngine::recognize(const QString &imagePath) const
{
    if (!isAvailable()) return {false, {}, unavailableReason()};
    if (!QFileInfo::exists(imagePath)) {
        return {false, {}, QStringLiteral("图片文件不存在")};
    }

    const QJniObject javaPath = QJniObject::fromString(imagePath);
    const QJniObject javaResult = QJniObject::callStaticObjectMethod(
            kBridgeClass,
            "recognize",
            "(Ljava/lang/String;)Ljava/lang/String;",
            javaPath.object<jstring>());
    if (!javaResult.isValid()) {
        return {false, {}, QStringLiteral("Android 内置文字识别调用失败")};
    }

    const QString text = javaResult.toString().trimmed();
    constexpr auto errorPrefix = "__GZAPP_OCR_ERROR__:";
    if (text.startsWith(QLatin1String(errorPrefix))) {
        return {false, {}, text.mid(QLatin1String(errorPrefix).size())};
    }
    if (text.isEmpty()) {
        return {false, {}, QStringLiteral("图片中未识别到文字")};
    }
    return {true, {text, QStringLiteral("android-mlkit-chinese-16.0.1")}, {}};
}

} // namespace gz::recognition
