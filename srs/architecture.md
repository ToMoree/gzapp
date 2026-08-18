# 系统架构

状态：交互设计 v0.2 架构迁移已接受，实施中
版本：1.9
更新日期：2026-08-18

## 1. 架构目标

架构必须支持：

- Android 单平台首发；
- Pattern 创建、Project 执行、保存和恢复全程离线可用；
- QML 界面与 C++ 业务逻辑分离；
- SQLite 事务满足进度更新、Project 切换、完成摘要和 Project 删除的原子性要求；
- 多个未完成 Project 中任一时刻最多一个 active；
- Project 使用不可变 JSON 快照，不受后续 Pattern 编辑影响；
- 桌面端可以快速构建和运行，用于开发调试，但不是 MVP 交付平台；
- 发布产物满足 Qt LGPL 及所用第三方组件的许可证义务。

## 2. 已确认技术栈

- UI：Qt Quick / QML；
- 核心语言：C++20；
- Qt：Qt 6.10.3；
- 本地数据库：SQLite 3，通过 Qt SQL 的 `QSQLITE` 驱动访问；
- 构建系统：CMake；
- 构建执行器：Ninja；
- Windows 桌面调试工具链：MSVC 2022 x64，不使用 MinGW；
- Android 编译器：NDK r27c 提供的 Clang；
- 首发目标：Android；
- 辅助目标：Windows、Linux 或 macOS 桌面构建，仅用于开发调试；
- 发布许可策略：按 LGPL 要求合规发布。

Android 工具链基线：

- 最低运行版本：Android 9，API 28；
- 目标版本：Android 16，API 36；
- Android NDK：r27c（27.2.12479018）；
- JDK：17；
- Android SDK、Build Tools、Gradle 和 Android Gradle Plugin 的精确版本在项目初始化时依据 Qt 6.10.3 官方支持矩阵锁定，并记录在构建配置中。

## 3. 系统边界

MVP 是无账号、无服务端、无云同步的单机应用。运行时数据只存在于 App 私有本地存储：

- SQLite 保存 Pattern、主题元数据、多个未完成 Project、完成摘要、进度、图片元数据和模式版本；
- QSettings 保存简约/详细模式和稳定的本地示例身份；
- App 私有文件目录保存导入的图片及缩略图；
- Android 系统能力只负责图片选择、应用生命周期和文件访问等平台集成；
- QML 不直接访问数据库、文件系统或 Android 平台 API。

## 4. 分层与依赖方向

```text
QML 页面与可复用组件
          ↓
C++ presentation/viewmodel
          ↓
presentation/model
          ↓
application
          ↓
database/sp_call
          ↓
database/base
          ↓
SQLite 数据库与 App 私有图片目录
```

`util` 提供不带业务语义的通用能力；`app` 负责启动和依赖装配。状态变化通过明确的返回值、Qt 属性和信号反馈到界面。

### 4.1 表现层

- QML 负责布局、视觉状态、动画、导航和用户输入；
- `presentation/viewmodel` 使用 `QObject`、`Q_PROPERTY`、属性变更信号和 `Q_INVOKABLE` 方法向 QML 暴露状态与操作；
- `presentation/model` 组织业务流程和列表数据，业务读写只调用 `application` Service，并读取
  其返回的 `domain` 值类型；Model 可以组合其他 Model 的可靠状态，但不得借此绕过 Service；
  Model 不得直接依赖 Repository、`database/base`、`QSqlQuery` 或 SQL；
- `QAbstractListModel` 及其他面向界面组织数据的 C++ Model 放在 `presentation/model`；
- C++ 类型注册到 QML 类型系统，不把 context property 作为默认集成方式；
- QML 不包含 SQL、持久化事务或 Project 推进算法。
- QML 使用一级底部导航和次级页面栈；主页、图解库、我的不直接持有数据库状态；
- QML 页面负责新建方式选择、格式检查后的直接导航和步骤折叠视觉状态；是否允许向后
  跳步由 C++ Model 的 `canStart` 角色提供，QML 不自行推导业务位置。

### 4.2 应用与领域层

- `application` 保存业务类封装，例如 `PatternService` 和 `ProjectService`；
- Pattern 服务负责创建、校验、编辑和删除；
- 文字解析服务只识别结构，不理解钩织语义；
- `TextPatternParser` 扫描 `R`/`Rnd` 圈号、连续圈号范围及行首数字编号；范围逐圈展开，
  保持候选顺序，并以结构化问题报告重复圈号、倒序、无效范围、空圈和无法解析等情况；
  解析不触发持久化；
- Project 服务负责创建快照、推进、重新开始已完成步骤、完成、放弃和恢复；
- 进度位置计算使用可独立测试的 C++ 领域逻辑；
- 应用服务定义事务边界，并将保存失败明确返回表现层。

`domain` 保存纯 C++ 实体、校验和进度算法，不依赖 QML、ViewModel 或数据库实现。

### 4.3 数据库层

- `database/base` 保存连接、连接池、通用查询构造与底层执行封装，不包含 Pattern 或 Project 业务语义；
- `database/sp_call` 保存 Pattern、Project、图片资源等具体数据库调用；名称沿用项目约定，SQLite MVP 不依赖数据库存储过程；
- `database/sp_call` 默认复用 `database/base` 提供的 `Inserter`、`Selector`、`Updater`、`Deleter`、事务和连接封装；只有 base 尚不能安全表达的 SQL 才允许在该层直接使用 `QSqlQuery`；
- 复用 base 的前提是对应接口支持参数绑定、可靠的事务错误传播和结构化错误返回；不得为了统一调用形式降低 SQL 安全性或原子性；
- 数据库迁移由应用启动过程统一执行，不允许散落在界面代码中；
- 图片导入后复制到 App 私有目录，业务层只持有稳定资源键。

### 4.4 其他目录

- `util`：JSON 等无业务归属的工具函数，不反向依赖业务层；
- `app`：应用启动、依赖装配、QML 类型注册和平台初始化；
- `examples/db_example`：独立的 CMake + Qt Quick/QML 验证程序，覆盖数据库 base helpers、事务和多线程 SQLite；不属于正式 App 发布目标；
- `qml/pages`、`qml/components`、`qml/dialogs`：页面、复用组件和对话框；
- `tests/unit`、`tests/integration`、`tests/qml`：C++ 单元测试、数据库集成测试和预留的 QML 测试。

### 4.5 当前实施顺序

当前开发遵循 ADR-003 的由下向上门禁：

```text
database/base 安全参数绑定
  → 共享连接的跨表事务
  → 粘性事务错误、QVariant 主键、rowsAffected、结构化错误和预编译原始 SQL
  → base 边界与失败回滚测试
  → PatternRepository / ActiveProjectRepository / ImageAssetRepository 逐个迁移
  → App 启动数据库初始化
  → MigrationManager 接入启动流程
  → PatternService / ProjectService（已完成）
  → ProjectExecutionModel（已完成）
  → HomeModel（已完成）
  → PatternEditorModel（手动编辑已完成）
  → 文字解析 Service / Model（已完成）
  → ViewModel（已完成）
  → App 依赖装配与 QML 类型注册（已完成）
  → 首页、文字导入、Pattern 编辑和制作页（首版已完成）
```

Repository 必须逐个迁移和回归；上一个阶段未通过对应测试，不进入下一个阶段。

## 5. 数据持久化

- SQLite 数据库文件位于 App 私有数据目录；
- 启用外键约束，并用显式 schema 版本管理迁移；
- Pattern、Round、Step 和图片卡片使用规范化关系表保存，便于独立编辑和排序；
- 未完成 Project 使用多行表保存进度和不可变 JSON 快照，并由部分唯一索引保证最多一个 active；
- Project 的 Step 状态和累计用时独立于不可变快照保存在 `project_step_states`；
- Active Project 与图片资源之间使用独立引用表，保证删除 Pattern 后仍可保护 Project 所需图片；
- `patternSnapshot` 以带 `schemaVersion` 的 JSON 文本保存；
- Pattern 和 Active Project 通过稳定资源键共享图片文件，不为 Project 重复复制文件；
- 资源清理必须先确认 Pattern 和 Active Project 均不再引用目标图片；
- 推进、重新开始、显式跳步、Step 状态、累计用时及其 `updatedAt` 更新在同一事务中提交；
- 完成或放弃 Project 时，Project、快照和进度在同一事务中删除；
- SQL 使用参数绑定，业务代码不拼接用户输入形成查询；
- 数据库连接由基础设施层管理，并遵守 Qt SQL 的线程归属规则。

## 6. 运行时状态与生命周期

- SQLite 中最后一次成功提交的位置是进度的唯一事实来源；
- 界面只在事务成功后切换到新位置；
- App 进入后台或被终止不能成为唯一保存时机，每次推进和重新开始时即保存；
- Step 计时由 C++ 领域/应用逻辑计算，QML 只展示；任一时刻最多有一个 active Step；
- App 进入后台、锁屏或关闭时停止当前计时间隔并保存累计值，回到前台后从累计值开启新计时间隔；后台停留时间不计入；
- 启动时读取全部未完成 Project，但始终先进入主页；用户明确继续后才进入制作页；
- `AppController` 作为组合根持有 Repository、Service、Model 和 ViewModel，QML 只使用
  由它暴露的长生命周期 ViewModel，不自行构造业务依赖；
- App 生命周期状态由组合根转发给制作 ViewModel，后台和前台切换产生显式的暂停与恢复持久化；
- 数据读取或迁移失败时停止写入并显示错误，不自动重置数据库。

## 7. 构建与交付

- 根项目使用 CMake 管理 C++、QML 模块、资源、测试和平台配置；
- Ninja 作为本地和持续集成环境的默认构建执行器；
- Android 构建是发布质量门禁的必测目标；
- 桌面构建用于缩短界面和领域逻辑调试周期，不作为 Android 行为验证的替代；
- Android 特有能力必须在真机或模拟器上验证。

### 7.1 QML 视觉系统

- App 显式使用 Qt Quick Controls Material Style，保证 Android 与桌面调试构建采用一致的控件基线；
- 颜色、间距、圆角和状态色由 `qml/components/AppTheme.qml` 集中维护，页面不得复制主题常量；
- 卡片、主要按钮和次要按钮分别复用 `SoftCard`、`PrimaryButton` 和 `SoftButton`；
- 视觉方向采用低饱和鼠尾草绿、暖白表面、大圆角与低对比边界，状态仍须通过文字和结构表达，不能只依赖颜色；
- 主题组件只负责表现，不得访问 ViewModel、Repository 或数据库。

### 7.2 Qt 版本维护策略

- MVP 开发基线固定为稳定版 Qt 6.10.3；
- 6.10.3 不是 LTS，项目不能假设该分支持续获得常规补丁；
- 不使用 Qt Beta、RC 或其他预发布版本生成正式发布包；
- Qt 6.12 稳定版发布后，在首个正式版本发布前评估升级；
- LGPL 发布策略下，即使迁移到 LTS 分支，也必须持续评估公开补丁、安全修复和后续稳定版本，不能依赖商业 LTS 更新；
- Qt 升级必须通过完整的桌面自动化检查和 Android 真机或模拟器回归测试。

## 8. LGPL 发布约束

项目选择 LGPL 合规发布，但本节不是法律意见。每次发布前必须完成许可证审查，至少包括：

- 仅使用与既定发布方式兼容的 Qt 模块和第三方组件，避免无意引入 GPL-only 模块；
- 采用符合 LGPL 要求的链接与分发方式，不对 Qt 库进行不必要的私有修改；
- 随产品提供适用的许可证文本、版权声明和显著的 Qt 使用说明；
- 提供所用 Qt 库准确版本的对应源代码或合规获取方式，并保留构建版本记录；
- 不通过最终用户协议或技术措施禁止 LGPL 所允许的调试、替换或重新链接权利；
- 检查应用商店条款、签名安装流程和重新链接所需材料是否满足实际合规要求；
- 维护第三方软件清单，并在发布检查中验证各自许可证义务。

若某次发布无法确认满足 LGPL，必须在发布前改用合适的商业许可或调整依赖与分发方式。

### 7.3 v0.2 页面与服务边界

- Home 只读取 active/paused Project 摘要并发起原子切换；
- Library 读取 Pattern 摘要，Detail 组合 Pattern、未完成 Project 和 Completion Summary；
- PatternEditor 保存后返回 Detail，保存并开始由应用层串联 Pattern 保存与 Project 创建；
- Share 服务负责离屏渲染、本地文件写入和系统分享，不进入 QML 业务逻辑；
- Preference 服务封装 QSettings，制作 ViewModel 只读取展示模式。

## 9. 主要技术风险

- QML 风格控件不等同于原生 Android 控件，需要在真机验证字体、键盘、返回手势和可访问性；
- Android 图片选择器返回的 URI 不能作为永久业务引用，必须复制到 App 私有目录；
- 主线程执行大图处理或较重数据库操作可能造成卡顿，耗时工作需要移出 UI 线程；
- SQLite 连接具有线程归属，跨线程复用连接会产生错误；
- 桌面调试无法覆盖 Android 生命周期、权限、存储和打包差异；
- Qt 开源模块范围、应用商店条款或发布配置变化可能影响 LGPL 合规方案。

## 10. 后续待定

### 图片文字识别模块

首版 OCR 采用独立、可替换的模块边界：

- `domain/recognizedtext.h` 只定义与引擎无关的识别结果；
- `recognition/OcrEngine` 是后端接口，`TesseractOcrEngine` 是桌面离线 PoC 实现；
- `application/ImageRecognitionService` 校验输入并编排识别，不接触 QML；
- `ImageCropper.qml` 只维护标准化裁剪坐标，`ImageRecognitionService` 在识别工作线程中
  映射原图像素、生成临时裁剪图片，并在单次 OCR 完成后清理；
- `presentation/ImageRecognitionViewModel` 管理异步任务和页面状态；
- `ImageRecognitionPage.qml` 只负责选图、预览、编辑结果和进入文字格式检查。

识别任务通过 Qt Concurrent 离开 UI 线程，单个 ViewModel 同时只允许一个任务。桌面调试
使用 Tesseract 后端；Android 使用随 APK 静态打包的 ML Kit 中文文字识别 v2 模型，由
`AndroidMlKitOcrEngine` 和 Java bridge 适配到同一 `OcrEngine` 接口。Android 首次识别
不下载模型、不要求用户安装附加程序，也不允许页面直接调用平台或模型 API。
Android 图片选择通过自定义 `GzActivity` 调用系统 `ACTION_OPEN_DOCUMENT`，将返回的
`content://` 内容复制到 App 缓存后再交给 QML 预览和 C++ 识别，避免依赖厂商对 Qt
`FileDialog` Activity result 的兼容性。

- Android SDK、Build Tools、Gradle 和 Android Gradle Plugin 的锁定版本；
- SQLite 备份与损坏恢复策略；
- 图片参考卡片的应用层、表现层和平台文件选择器接入；
- 日志、崩溃诊断和本地数据导出策略；
- 持续集成环境及 Android 签名发布流程。
