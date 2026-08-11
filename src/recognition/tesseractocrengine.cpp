#include "recognition/tesseractocrengine.h"

#include <QFileInfo>
#include <QCoreApplication>
#include <QDir>
#include <QImageReader>
#include <QProcess>
#include <QStandardPaths>

#include <utility>

namespace gz::recognition {

TesseractOcrEngine::TesseractOcrEngine(QString executable)
    : m_executable(std::move(executable))
{
    if (m_executable.isEmpty()) {
        m_executable = qEnvironmentVariable("GZAPP_TESSERACT_PATH");
    }
#ifdef GZAPP_DEV_TESSERACT_PATH
    if (m_executable.isEmpty()) {
        m_executable = QString::fromUtf8(GZAPP_DEV_TESSERACT_PATH);
    }
#endif
    if (m_executable.isEmpty()) {
        const QString bundled = QDir(QCoreApplication::applicationDirPath())
                                        .filePath(QStringLiteral("tools/tesseract/tesseract.exe"));
        if (QFileInfo::exists(bundled)) m_executable = bundled;
    }
    if (m_executable.isEmpty()) {
        m_executable = QStandardPaths::findExecutable(QStringLiteral("tesseract"));
    }
}

bool TesseractOcrEngine::isAvailable() const
{
    return !m_executable.isEmpty() && QFileInfo::exists(m_executable);
}

QString TesseractOcrEngine::unavailableReason() const
{
    return isAvailable() ? QString{} : QStringLiteral("未检测到本地 Tesseract OCR，请先安装并加入 PATH");
}

OcrResult TesseractOcrEngine::recognize(const QString &imagePath) const
{
    if (!isAvailable()) return {false, {}, unavailableReason()};

    const QFileInfo file(imagePath);
    if (!file.exists() || !file.isFile()) {
        return {false, {}, QStringLiteral("图片文件不存在")};
    }

    QImageReader reader(imagePath);
    const QSize size = reader.size();
    if (!size.isValid()) return {false, {}, QStringLiteral("无法读取该图片格式")};
    constexpr qint64 maxPixels = 24LL * 1024LL * 1024LL;
    if (qint64(size.width()) * qint64(size.height()) > maxPixels) {
        return {false, {}, QStringLiteral("图片超过 2400 万像素限制")};
    }

    QProcess process;
    process.start(m_executable,
                  {imagePath, QStringLiteral("stdout"), QStringLiteral("-l"),
                   QStringLiteral("chi_sim+eng"), QStringLiteral("--psm"),
                   QStringLiteral("6")});
    if (!process.waitForStarted(3000)) {
        return {false, {}, QStringLiteral("OCR 引擎启动失败")};
    }
    if (!process.waitForFinished(30000)) {
        process.kill();
        process.waitForFinished();
        return {false, {}, QStringLiteral("文字识别超时")};
    }
    const QString text = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        const QString detail = QString::fromUtf8(process.readAllStandardError()).trimmed();
        return {false, {}, detail.isEmpty() ? QStringLiteral("文字识别失败") : detail};
    }
    if (text.isEmpty()) return {false, {}, QStringLiteral("图片中未识别到文字")};
    return {true, {text, QStringLiteral("tesseract")}, {}};
}

} // namespace gz::recognition
