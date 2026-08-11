#include "presentation/viewmodel/imagerecognitionviewmodel.h"

#include <QtConcurrentRun>

#include <utility>

namespace gz::presentation {

ImageRecognitionViewModel::ImageRecognitionViewModel(
        application::ImageRecognitionService &service, QObject *parent)
    : QObject(parent), m_service(service)
{
    connect(&m_watcher, &QFutureWatcher<recognition::OcrResult>::finished, this, [this] {
        const recognition::OcrResult result = m_watcher.result();
        emit busyChanged();
        if (!result.success) {
            setError(result.error);
            return;
        }
        setError({});
        if (m_recognizedText != result.recognized.text) {
            m_recognizedText = result.recognized.text;
            emit recognizedTextChanged();
        }
    });
}

ImageRecognitionViewModel::~ImageRecognitionViewModel()
{
    m_watcher.waitForFinished();
}

bool ImageRecognitionViewModel::busy() const noexcept { return m_watcher.isRunning(); }
bool ImageRecognitionViewModel::engineAvailable() const { return m_service.isAvailable(); }
QUrl ImageRecognitionViewModel::imageUrl() const { return m_imageUrl; }
QString ImageRecognitionViewModel::recognizedText() const { return m_recognizedText; }
QString ImageRecognitionViewModel::errorMessage() const { return m_errorMessage; }

void ImageRecognitionViewModel::selectImage(const QUrl &url)
{
    if (busy() || m_imageUrl == url) return;
    m_imageUrl = url;
    m_recognizedText.clear();
    setError({});
    emit imageUrlChanged();
    emit recognizedTextChanged();
}

bool ImageRecognitionViewModel::recognize(double cropX, double cropY,
                                          double cropWidth, double cropHeight)
{
    if (busy()) return false;
    if (!m_service.isAvailable()) {
        setError(m_service.unavailableReason());
        return false;
    }
    const QString path = m_imageUrl.toLocalFile();
    if (path.isEmpty()) {
        setError(tr("请先选择本地图片"));
        return false;
    }
    setError({});
    emit busyChanged();
    const QRectF crop(cropX, cropY, cropWidth, cropHeight);
    m_watcher.setFuture(QtConcurrent::run([this, path, crop] {
        return m_service.recognizeText(path, crop);
    }));
    return true;
}

void ImageRecognitionViewModel::changeRecognizedText(const QString &text)
{
    if (m_recognizedText == text) return;
    m_recognizedText = text;
    emit recognizedTextChanged();
}

void ImageRecognitionViewModel::reset()
{
    if (busy()) return;
    const bool hadImage = !m_imageUrl.isEmpty();
    const bool hadText = !m_recognizedText.isEmpty();
    m_imageUrl = {};
    m_recognizedText.clear();
    setError({});
    if (hadImage) emit imageUrlChanged();
    if (hadText) emit recognizedTextChanged();
}

void ImageRecognitionViewModel::setError(QString error)
{
    if (m_errorMessage == error) return;
    m_errorMessage = std::move(error);
    emit errorMessageChanged();
}

} // namespace gz::presentation
