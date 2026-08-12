# Recognition infrastructure

This directory contains image-recognition infrastructure only. It must not own
navigation, pattern editing, persistence, or QML state.

- `OcrEngine` is the backend-independent boundary used by the application layer.
- `TesseractOcrEngine` is the first offline desktop PoC backend.
- `AndroidMlKitOcrEngine` calls the bundled Chinese Text Recognition v2 model through a
  small Java bridge. The model is packaged in the APK and does not require a separate app,
  Google Play Services model download, or a recognition server.
- Image cropping is orchestrated by `ImageRecognitionService`; OCR engines only receive the
  selected full image or a temporary cropped image.
- Desktop discovery checks `GZAPP_TESSERACT_PATH`, the configured development
  tool, an app-local `tools/tesseract` directory, and finally the system PATH.
- Future ONNX/RapidOCR and Android implementations must implement `OcrEngine`
  instead of adding model calls to a ViewModel or QML page.

Recognition returns an editable draft. It never persists a Pattern directly.
