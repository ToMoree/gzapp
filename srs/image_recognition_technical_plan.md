# 图片与摄像头图解识别技术方案

状态：静态图片 OCR Android 首版实施中
版本：0.3
更新日期：2026-08-11

## 1. 目标与结论

本文定义在现有 Qt 6.10.3 / QML / C++20 / Android / SQLite 技术栈下，实现图片识别与摄像头辅助识别的技术路线。

推荐按以下顺序实施：

1. 先实现静态图片中的文字图解 OCR，并将结果送入现有 `TextPatternParser` 和 Pattern 编辑器；
2. 再实现摄像头“稳定取景后自动抓拍并识别”，而不是持续对每一帧执行完整 OCR；
3. 最后单独立项实现符号图识别。符号图不是普通 OCR，需要自建数据集、符号检测模型和图结构重建算法；
4. 所有识别结果都必须进入可编辑草稿并显示置信度或问题标记，不得直接生成可开始制作的 Pattern。

Android 静态图片首版采用：

- 文字识别：ML Kit Text Recognition v2 中文 bundled model，模型随 APK 静态打包；
- 后端边界：Java bridge 只适配 Android SDK，C++ `AndroidMlKitOcrEngine` 保持现有
  `OcrEngine` 接口；
- 不使用依赖 Google Play 服务动态下载的 unbundled artifact；

后续摄像头和符号识别仍建议采用：

- 相机与视频帧：Qt Multimedia 的 `QCamera`、`QMediaCaptureSession`、`VideoOutput`、`QVideoSink`；
- 图像预处理：OpenCV 4.5+ 的 C++ API；
- 文字检测与识别：RapidOCR/PaddleOCR 的移动模型，以 ONNX Runtime Mobile C++ 作为首选推理后端；
- 符号检测 PoC：PaddleDetection 的 PP-PicoDet 或 MMDetection 的 RTMDet-tiny 训练，导出 ONNX 后复用同一推理后端；
- 若 ONNX Runtime 包体或端侧性能不达标，再评估 ncnn。ncnn 原生 C++、支持 Android 和 Vulkan，但会增加模型转换与双后端维护成本。

## 2. 识别对象分层

### 2.1 A 类：文字图解

输入主要包含 `R1`、`Rnd 2`、圈号范围、针法缩写、重复次数和自然语言说明。技术上属于文档/场景文字检测、方向校正和文字识别，再由现有文本解析器转换为 Round/Step。

这类输入已有成熟开源能力，风险主要来自：

- 拍照倾斜、阴影、折痕和低清晰度；
- 中英混排、针法缩写、括号和乘号；
- OCR 行顺序与实际图解阅读顺序不一致；
- OCR 正确但结构解析存在歧义。

### 2.2 B 类：网格或色块图

输入由规则网格、颜色或简单符号组成，可先检测网格，再逐格分类。它与自由布局钩织符号图不同，适合较早做 PoC。

### 2.3 C 类：自由布局符号图

输入包含锁针、短针、长针、引拔、加针、组合针等符号，并通过环形、扇形或不规则空间关系表达执行顺序。它至少需要：

1. 图解区域与图例区域分离；
2. 符号实例检测或分割；
3. 方向、层级、圈边界和连接关系推断；
4. 图例文字 OCR；
5. 将空间图重建为可执行 Round/Step；
6. 人工校对歧义。

当前未发现可直接嵌入并达到产品质量的开源钩织符号识别实现。`CrochetPARADE` 能生成和分析结构化钩织图，但不是从图片反向识别；`knitting_symbols` 可作为符号设计参考，但不构成训练数据集。两者可以辅助定义内部符号词表和合成样本，不能替代真实标注数据。

## 3. 开源方案调研

| 方案 | 能力与适配性 | 优点 | 主要问题 | 建议 |
| --- | --- | --- | --- | --- |
| [PaddleOCR](https://github.com/PaddlePaddle/PaddleOCR) | 文字检测、方向分类、文字识别；提供移动模型和 C++/Android 资料 | 中文和英文覆盖好，模型与训练链完整，Apache-2.0 | 官方移动部署资料仍较偏 Paddle-Lite，直接接 Qt/CMake 需要适配 | 用其模型与训练体系 |
| [RapidOCR](https://github.com/RapidAI/RapidOCR) | 将 PaddleOCR 模型封装到 ONNX Runtime、MNN 等后端，支持 C++ | 跨平台、离线、C++ 集成路径短 | 需锁定具体 C++ 子项目版本并自行做 Qt/Android 构建验证 | 文字 OCR PoC 首选封装 |
| [ONNX Runtime Mobile](https://onnxruntime.ai/docs/tutorials/mobile/) | Android C/C++ 推理，支持 CPU、XNNPACK、NNAPI | 一个后端可承载 OCR 和自训练检测模型；可做裁剪构建 | 完整 AAR/动态库包体较大；NNAPI 收益依设备和算子而异 | 首选统一推理后端 |
| [ncnn](https://github.com/Tencent/ncnn) | 面向移动端的纯 C++ 推理，提供 Android 包、Vulkan 和检测示例 | 包体和端侧性能有优势，Qt/C++ 边界自然 | 模型转换、算子兼容和精度对齐需要额外维护 | 性能不达标时的备选 |
| [OpenCV](https://github.com/opencv/opencv) | 透视校正、去噪、二值化、轮廓、网格和清晰度分析 | C++ 成熟，算法齐全，适合相机帧前处理 | Android 包体需按模块裁剪；不能替代语义识别模型 | 必选预处理组件 |
| [ML Kit Text Recognition v2](https://developers.google.com/ml-kit/vision/text-recognition/v2/android) | Android 端中文与拉丁文字识别，可选择模型随 App 打包 | 首版集成短、模型立即可用、不需要识别服务器 | SDK 与模型并非开源；仅作为 Android 静态文字 OCR 后端 | Android 首版交付后端 |
| [PaddleDetection](https://github.com/PaddlePaddle/PaddleDetection) | PP-PicoDet 等轻量目标检测模型 | Apache-2.0，移动模型路线清晰 | 需要钩织符号数据集和重新训练 | 符号检测 PoC 首选 |
| [MMDetection](https://github.com/open-mmlab/mmdetection) | RTMDet、旋转框和分割模型 | 模型选择丰富，Apache-2.0 | 训练栈较重，部署仍需导出与验证 | 复杂符号/旋转框备选 |
| [YOLOX](https://github.com/Megvii-BaseDetection/YOLOX) | 可导出 ONNX/ncnn 的轻量检测器 | Apache-2.0，移动部署资料多 | 项目更新节奏较慢，权重许可需逐项核验 | 备选，不作为默认 |

不建议首版引入端侧视觉大模型。它对包体、内存、发热和响应时间的成本明显高于任务需要，并且对图解结构正确性仍无法提供确定性保证。

## 4. 静态图片识别流水线

```text
系统图片选择器 / 相机抓拍
        ↓
复制原图到 App 私有临时目录
        ↓
解码安全检查、EXIF 方向修正、尺寸限制
        ↓
文档边界检测与透视校正
        ↓
清晰度、曝光、反光质量评分
        ↓
OCR 文字检测 → 方向校正 → 文字识别
        ↓
按几何位置重建行与阅读顺序
        ↓
领域词典纠错与低置信度标记
        ↓
TextPatternParser 结构解析
        ↓
Pattern 编辑器人工校对
        ↓
用户确认后持久化
```

### 4.1 输入与安全限制

- 原始图片解码必须在工作线程执行；
- 对解码后的总像素数设置上限，建议 PoC 从 24 MP 开始验证；
- 识别工作副本最长边缩放到 1600～2200 像素，原图只用于用户回看和局部重识别；
- 校验 MIME、真实解码结果、宽高和内存预算，不信任扩展名；
- 临时文件在成功保存或用户取消后清理；
- 不向网络上传图片、裁剪区域或识别文本。

### 4.2 预处理

OpenCV 工作流建议为：

1. EXIF/设备方向归一化；
2. 文档四边形检测，提示用户调整裁剪框；
3. 透视变换得到俯视图；
4. 灰度化、局部对比度增强；
5. 根据质量评分选择轻度去噪或自适应二值化；
6. 保留彩色副本，避免二值化损坏浅色文字或图例；
7. OCR 同时评估原始校正图和增强图，按置信度选择结果。

不要对所有图片固定使用强二值化。复杂背景下它可能改善检测，但浅色印刷、细线符号和照片屏幕会被破坏。

### 4.3 OCR 后处理

- 保留每个文本框的多边形、文字、置信度和原图坐标；
- 使用框中心、基线角度和高度聚类恢复行顺序；
- 针对 `R`、`Rnd`、`x`/`×`、括号、数字和常见针法缩写建立有限词典；
- 词典只用于候选排序，不得静默改写低置信度原文；
- 将低置信度字符、重复圈号、倒序和无法解析段落传给现有问题列表；
- 原始 OCR 文本、修正文本和用户最终文本分开保存，便于问题回溯与后续模型评估。

## 5. 摄像头动态识别方案

### 5.1 Qt 集成

Qt Multimedia 官方接口允许通过 `QVideoSink::videoFrameChanged()` 按帧取得相机数据。Android 相机帧可能是 YUV420P、NV12 或 NV21，不能假设设备始终返回指定像素格式；`QVideoFrame` 映射后也应尽快释放，不能长期持有。

建议组件边界：

```text
QML CameraScanPage
  ├─ Camera + CaptureSession + VideoOutput（预览）
  └─ CameraRecognitionViewModel
          ↓
CameraFrameSource（Qt Multimedia，平台帧归一化）
          ↓
FrameQualityGate（工作线程）
          ↓ 稳定帧
ImageRecognitionService（OCR/符号检测）
          ↓
RecognitionDraftModel
```

QML 只显示预览、取景框、质量提示和结果；像素转换、质量评估、推理与结构解析都在 C++ 工作线程执行。

### 5.2 帧门控而非逐帧 OCR

相机预览可为 30 FPS，但 PoC 只需每 150～250 ms 抽样一帧做轻量质量分析。满足以下条件连续 3～5 帧后，才复制一帧进入完整 OCR：

- 取景区域移动量低于阈值；
- 拉普拉斯方差或其他清晰度指标高于阈值；
- 文档四角在取景框内且面积足够；
- 曝光不过暗、不过曝；
- 反光高亮区域比例可接受；
- 当前没有识别任务运行。

完整 OCR 默认单任务运行；新稳定帧到来时，如果旧任务仍在运行，只保留最新候选，不排队积压。识别结束后在预览上叠加文本框或提示“已捕获”，由用户确认进入编辑器。

### 5.3 推荐交互

- 实时反馈只显示“移近一点”“保持稳定”“光线太暗”“检测到反光”等质量提示；
- 自动抓拍前提供 0.3～0.5 秒稳定反馈；
- 允许手动拍照覆盖自动抓拍；
- OCR 完成后冻结捕获帧，不在用户阅读结果时持续识别；
- 支持用户框选局部重新识别；
- 权限拒绝时仍允许从相册导入，且不影响其他 Pattern 创建方式。

## 6. 符号图识别专项方案

### 6.1 数据集

首个可用模型比推理框架更依赖数据质量。建议先定义 15～25 个高频符号类别，并收集：

- 不同出版社、语言、扫描件、屏幕截图和手机照片；
- 不同线宽、旋转、缩放、透视、阴影和压缩质量；
- 单符号、组合符号、重叠符号和图例样本；
- 圆形图、行式图和局部裁剪。

PoC 最低建议每类 300 个真实实例；正式训练目标每类至少 1000 个实例，并按“来源图解”划分训练/验证/测试集，避免同一张图的裁剪泄漏到不同集合。

可用 SVG 符号生成合成图做预训练，但最终效果必须由真实照片测试集决定。训练数据、字体、图解和模型权重的许可需要逐项登记。

### 6.2 模型与重建

第一阶段使用轻量目标检测器输出 `class、box、angle/方向、confidence`。当组合符号重叠严重时，再比较旋转框检测或实例分割。

检测结果不能直接按 x/y 排序为步骤，必须构建空间图：

- 估计中心、圈边界或行基线；
- 将符号分配到 Round/Row；
- 根据极角或横向位置排序；
- 识别重复括号、箭头、起针标记和连接边；
- 通过领域规则检查闭环、针数和非法跳跃；
- 无法唯一解释时生成多个候选，让用户选择。

推荐把检测和拓扑重建分开测试。模型负责“看见什么”，领域算法负责“它们如何组成图解”。

## 7. 代码与数据架构

建议新增：

```text
src/recognition/
  imagepreprocessor.*
  ocrengine.h
  onnxocrengine.*
  framequalitygate.*
  cameraframesource.*
  symboldetector.*

src/application/
  imagerecognitionservice.*

src/domain/
  recognitiondraft.*
  recognizedtextblock.*
  recognitionsymbol.*
  recognitionissue.*

src/presentation/model/
  recognitiondraftmodel.*

src/presentation/viewmodel/
  imagerecognitionviewmodel.*
  camerarecognitionviewmodel.*

qml/pages/
  ImageRecognitionPage.qml
  CameraScanPage.qml
```

`ocrengine.h` 必须是后端无关接口，使桌面测试可以使用假实现，并允许在 ONNX Runtime 与 ncnn 之间做 A/B 对比。模型文件带独立版本号、SHA-256、输入尺寸、词典版本和类别表版本。

识别草稿建议至少保存：

- 来源图片资源键和裁剪/透视矩阵；
- 引擎与模型版本；
- 原始文本块或符号实例；
- 置信度、坐标和问题；
- 结构化候选；
- 用户修正后的最终内容。

识别阶段不直接写 Pattern 表。用户在编辑器确认后，复用现有 Pattern 保存事务。

## 8. 线程、性能与包体预算

- 相机回调线程只复制必要帧或轻量句柄，不运行 OCR；
- 图像解码、OpenCV 和推理使用有界工作队列，最多 1 个完整识别任务；
- ViewModel 通过 queued signal 接收不可变结果，不跨线程传递 `QSqlQuery`、数据库连接或长期持有的 `QVideoFrame`；
- Android 首轮基准设备至少覆盖低端 API 28、中端和近两年主流设备各一台；
- 首版性能目标：静态图 P50 小于 1.5 秒、P95 小于 3 秒；稳定取景到结果 P50 小于 2 秒；识别峰值额外内存低于 250 MB；
- 动态预览质量分析平均不超过 5 FPS，完整 OCR 不超过 1 个并发；
- 通过 ONNX Runtime 的 reduced-operator custom build 缩减运行库。官方文档示例显示，针对固定模型裁剪可显著降低 Android AAR 和原生库体积；实际值必须用本项目模型测量；
- 先以 CPU/XNNPACK 建立一致性基线，再测试 NNAPI。ONNX Runtime 明确说明 NNAPI 性能依设备、模型和算子分区而变化，不能默认一定更快。

## 9. 质量指标与测试集

### 9.1 文字 OCR

- 字符错误率 CER；
- 圈号识别准确率；
- 行顺序准确率；
- `TextPatternParser` 生成 Round/Step 的完全正确率；
- 用户完成校对所需编辑次数和时间。

建议门槛：清晰扫描件 CER ≤ 3%，合格手机照片 CER ≤ 8%，圈号召回率 ≥ 98%，结构完全正确率 ≥ 85%。低于门槛仍可发布“辅助转写”，但不能宣传为自动生成正确图解。

### 9.2 符号图

- 每类 AP、总体 mAP50-95；
- 漏检率和误检率；
- Round/Row 分配准确率；
- 符号顺序和连接边准确率；
- 整张图完全重建率；
- 人工校对耗时相对手工录入的节省比例。

符号检测 mAP 高并不代表图解可执行；发布门槛必须包含整图结构指标。

### 9.3 自动化与真机测试

- 纯 C++：预处理参数、框排序、词典纠错、结构候选和取消任务；
- 模型回归：固定图片集输出指标及逐版本差异报告；
- QML：权限拒绝、空结果、低置信度、取消和页面销毁；
- Android：旋转、后台恢复、内存压力、相机被占用、不同 YUV 布局；
- 性能：冷启动、首帧、稳定帧检测、OCR 时延、峰值内存、温升和连续运行耗电。

## 10. 分阶段实施计划

### Phase 0：离线 PoC（1～2 周）

- 收集并脱敏 100～200 张文字图解图片；
- 在桌面工具中比较 PaddleOCR/RapidOCR 模型和两组预处理参数；
- 产出 CER、圈号准确率、时延、模型大小和失败样例报告；
- Go/No-Go：手机照片圈号召回率达到 95%，且结构草稿明显减少手工录入。

### Phase 1：静态图片 OCR（2～4 周）

- 接入 OpenCV 和 ONNX Runtime Mobile；
- 实现图片导入、裁剪、识别、问题标记和编辑器衔接；
- 完成桌面自动化、Android arm64 构建和三档真机基准；
- 图片识别入口从“暂未开放”改为可用。

### Phase 2：摄像头辅助识别（2～3 周）

- 接入 Qt Multimedia 和 Android 相机权限；
- 实现质量门控、自动/手动抓拍、冻结结果和局部重识别；
- 不增加新的 OCR 模型，复用 Phase 1 流水线。

### Phase 3：符号检测 PoC（4～8 周）

- 确定首批符号词表与标注规范；
- 建立真实/合成数据集和版权台账；
- 比较 PP-PicoDet、RTMDet-tiny；
- 只交付检测框与人工校对，不承诺自动拓扑重建。

### Phase 4：符号图结构重建（独立评估）

- 构建 Round/Row、顺序、连接和重复关系算法；
- 以整图完全正确率与校对耗时决定是否产品化；
- 若真实数据无法达到可靠门槛，保留“识别符号并辅助标注”，不自动生成可执行 Pattern。

## 11. 风险与决策点

1. **数据风险最高**：通用 OCR 模型不认识钩织结构，符号模型没有数据就无法获得稳定效果；
2. **版权风险**：训练图片、出版社图解、符号字体和预训练权重必须分别核查，代码 Apache-2.0 不代表训练数据也可商用；
3. **准确性风险**：错误图解会导致用户返工，必须保留人工确认门；
4. **包体风险**：Qt Multimedia、OpenCV、推理运行库和模型会显著增加 APK，需要裁剪 ABI、OpenCV 模块和 ONNX 算子；
5. **设备碎片化**：Android 相机像素格式与 NNAPI 支持不一致，必须以 CPU 路径作为可靠回退；
6. **维护风险**：首版只选一个推理后端，避免同时维护 Paddle-Lite、ONNX Runtime、ncnn；
7. **产品范围**：需要先决定图片识别入口是只支持文字图解，还是同时承诺符号图。建议首版明确标注“文字图解识别”。

## 12. 依赖与资料

- Qt `QVideoSink` 可逐帧接收视频数据，并提醒视频帧会占用显著资源、不应长期持有：[QVideoSink](https://doc.qt.io/qt-6/qvideosink.html)
- Qt 相机高级用法明确支持通过自定义 `QVideoSink` 处理预览帧：[Camera Overview](https://doc.qt.io/qt-6/cameraoverview.html)
- Android 相机可能实际返回 YUV420P、NV12 或 NV21，需要运行时兼容：[QCamera](https://doc.qt.io/qt-6/qcamera.html)
- PaddleOCR 提供移动端 C++/Android 路线与轻量 OCR 模型：[PaddleOCR mobile deployment](https://github.com/PaddlePaddle/PaddleOCR/blob/main/deploy/lite/readme.md)
- RapidOCR 提供基于 ONNX Runtime、MNN 等后端的跨语言离线 OCR：[RapidOCR](https://github.com/RapidAI/RapidOCR)
- ONNX Runtime Mobile 支持 Android C/C++、XNNPACK 和 NNAPI，并支持按模型裁剪运行库：[Deploy on mobile](https://onnxruntime.ai/docs/tutorials/mobile/)
- NNAPI 可以从 C/C++ 注册，但性能和算子支持需要逐设备验证：[NNAPI Execution Provider](https://onnxruntime.ai/docs/execution-providers/NNAPI-ExecutionProvider.html)
- ncnn 是移动端优化的纯 C++ 推理框架，提供 Android 构建和检测示例：[Tencent/ncnn](https://github.com/Tencent/ncnn)
- PaddleDetection 包含 PP-PicoDet 等模型并采用 Apache-2.0：[PaddleDetection](https://github.com/PaddlePaddle/PaddleDetection)
- MMDetection 提供 RTMDet 和旋转目标检测能力并采用 Apache-2.0：[MMDetection](https://github.com/open-mmlab/mmdetection)
- 可参考但不能直接用于识别的钩织结构项目：[CrochetPARADE](https://github.com/crochetparade/CrochetPARADE)
- 可辅助定义针织符号词表和合成图的 MIT 资源：[knitting_symbols](https://github.com/marnen/knitting_symbols)

## 13. 建议立即确认的产品决策

在进入实现前需要确认：

1. Phase 1 是否明确只支持“拍照/导入文字图解”；
2. 是否坚持全离线；本文按全离线设计；
3. 首发识别语言：建议中文、英文和常见拉丁针法缩写；
4. 是否允许用户选择并提交失败样本用于未来训练；若允许，必须另行设计显式授权和隐私规则；
5. 可接受的 APK 增量、最低设备内存和首版性能门槛。
