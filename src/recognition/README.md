# Recognition infrastructure

This directory contains image-recognition infrastructure only. It must not own
navigation, pattern editing, persistence, or QML state.

- `OcrEngine` is the backend-independent boundary used by the application layer.
- `TesseractOcrEngine` is the first offline desktop PoC backend.
- Image cropping is orchestrated by `ImageRecognitionService`; OCR engines only receive the
  selected full image or a temporary cropped image.
- Desktop discovery checks `GZAPP_TESSERACT_PATH`, the configured development
  tool, an app-local `tools/tesseract` directory, and finally the system PATH.
- Future ONNX/RapidOCR and Android implementations must implement `OcrEngine`
  instead of adding model calls to a ViewModel or QML page.

Recognition returns an editable draft. It never persists a Pattern directly.
