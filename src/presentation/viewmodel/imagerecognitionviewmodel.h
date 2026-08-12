#pragma once

#include "application/imagerecognitionservice.h"

#include <QFutureWatcher>
#include <QObject>
#include <QUrl>

namespace gz::presentation {

class ImageRecognitionViewModel final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged FINAL)
    Q_PROPERTY(bool engineAvailable READ engineAvailable CONSTANT FINAL)
    Q_PROPERTY(QUrl imageUrl READ imageUrl NOTIFY imageUrlChanged FINAL)
    Q_PROPERTY(QString recognizedText READ recognizedText NOTIFY recognizedTextChanged FINAL)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged FINAL)

public:
    explicit ImageRecognitionViewModel(application::ImageRecognitionService &service,
                                       QObject *parent = nullptr);
    ~ImageRecognitionViewModel() override;

    [[nodiscard]] bool busy() const noexcept;
    [[nodiscard]] bool engineAvailable() const;
    [[nodiscard]] QUrl imageUrl() const;
    [[nodiscard]] QString recognizedText() const;
    [[nodiscard]] QString errorMessage() const;

    Q_INVOKABLE void selectImage(const QUrl &url);
    Q_INVOKABLE bool openImagePicker();
    Q_INVOKABLE bool recognize(double cropX = 0, double cropY = 0,
                               double cropWidth = 1, double cropHeight = 1);
    Q_INVOKABLE void changeRecognizedText(const QString &text);
    Q_INVOKABLE void reset();

    void acceptPickedImage(const QString &path, const QString &error);

signals:
    void busyChanged();
    void imageUrlChanged();
    void recognizedTextChanged();
    void errorMessageChanged();

private:
    void setError(QString error);

    application::ImageRecognitionService &m_service;
    QFutureWatcher<recognition::OcrResult> m_watcher;
    QUrl m_imageUrl;
    QString m_recognizedText;
    QString m_errorMessage;
};

} // namespace gz::presentation
