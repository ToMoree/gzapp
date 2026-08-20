# 测试策略

状态：v0.2 多 Project、详情、历史与新版 QML 测试门禁已定义
版本：1.9
更新日期：2026-08-18

## 1. 当前策略

- 当前阶段以 C++ 自动化测试为主；
- `tests/qml` 保留目录结构，QML 自动化测试范围后续讨论；
- ViewModel 测试必须验证 `Q_PROPERTY` 的值、属性变更信号和 `Q_INVOKABLE` 调用结果；
- C++ 状态正确不能单独证明 QML 属性名、导入、绑定表达式或布局正确，因此 QML 自动化后置不等于免除界面验证；
- Android 正式发布前必须执行 QML 加载和真机或模拟器手工冒烟验证。

## 2. `tests/unit`

覆盖：

- `domain` 的实体校验、ProgressNavigator 推进与回退边界；
- Step 计时开始、暂停、恢复、停止和重新开始累加，以及任意当前位置向后跳步的状态转换；
- `util` 的 JSON 序列化、反序列化和错误输入；
- `application` 的 PatternService、ProjectService 业务分支；
- Project 原子切换、单 active 约束、同 Pattern 单未完成 Project、完成摘要和放弃无历史；
- 本地偏好读写、分享选择保持和生成失败恢复；
- `presentation/model` 的业务组织、成功与失败状态；`ProjectExecutionModel` 必须覆盖加载、
  推进边界、连续向后跳步、`canStart` 角色、计时展示、保存失败保持旧状态以及完成和放弃；
- `HomeModel` 必须覆盖 Pattern 摘要、启动路由、Active Project 入口、开始制作、删除成功与
  失败保持旧状态；
- `PatternEditorModel` 必须覆盖新建和加载、Round/Step 增删改排序、索引与重复次数错误、
  Draft/Ready 校验、自动标识和时间戳，以及保存和加载失败保留编辑状态；
- `TextPatternParser` 必须覆盖整段及单行文本、`R`/`Rnd` 圈号、连续范围展开、行首数字编号、
  单词内部误识别、重复与倒序圈号、无效范围、空内容和标识生成失败；`TextImportModel`
  必须覆盖格式检查、原文保留、候选编辑及内部候选状态，
  以及解析和确认阶段不触发持久化；
- `presentation/viewmodel` 的初始属性、属性更新、`QSignalSpy` 信号次数和 `Q_INVOKABLE` 委托行为。
- `HomeViewModel` 必须覆盖初始属性、Pattern 列表角色、加载和错误状态、路由、Active Project、
  删除后的列表更新，以及成功和失败时准确的属性通知次数；
- `PatternEditorViewModel` 必须覆盖结构列表角色、格式问题的默认展开标记、编辑命令、
  Draft/Ready 校验、保存状态和失败保留；`TextImportViewModel` 必须覆盖问题列表、格式检查后
  共享编辑草稿以及检查阶段不持久化；
- `ProjectExecutionViewModel` 必须覆盖当前位置、重复进度、列表状态、实时累计用时、暂停恢复、
  推进回退、任意当前位置向后跳转、完成确认，以及保存失败时保持最后发布位置；

单元测试不得连接真实用户数据库或依赖 Android 设备。

## 3. `tests/integration`

覆盖：

- `database/base` 的连接生命周期、事务提交与回滚；
- helper 生成 SQL 模板与独立绑定值，覆盖 NULL、中文、单引号和 Blob；
- 整数及 UUID 文本主键通过 `QVariant` 正确返回；
- `rowsAffected`、结构化错误和安全预编译原始 SQL 的成功与失败路径；
- 多表事务共享同一连接，任一中间语句失败后保留首个错误并完整回滚；
- `database/sp_call` 的实际增删改查和对象映射；
- Step 累计用时、单 active Step 约束、skipped 状态以及跳步原子事务；
- schema 创建与逐版本迁移；
- 外键级联、单 active Project 约束、多 paused Project、完成摘要和图片资源保护；
- v2 到 v3 迁移完整保留旧 Project 快照、位置、计时、Step 状态和图片引用；
- 保存失败、迁移失败和数据库读取错误；
- Pattern 删除后 Active Project 快照及图片引用仍然有效。

数据库集成测试使用独立临时文件数据库。涉及连接线程归属、关闭重开或 WAL 文件行为时，不使用纯内存数据库替代。

## 4. `tests/qml`

当前只保留目录。后续至少评估：

- QML 模块和根组件能否加载；
- ViewModel 属性和方法名称是否与 QML 引用一致；
- 核心页面在错误、空数据和 Active Project 状态下是否可创建；
- 图解库搜索必须覆盖名称与 Step 文字匹配、大小写、无结果和清除搜索；状态筛选必须覆盖全部、未完成 Project、完成摘要以及两种状态同时存在；
- 图解库搜索与 Tab 条件叠加，从详情返回后保持条件；筛选为空与整个图解库为空必须展示不同提示；
- 新建方式页三个入口、格式检查后直接进入编辑器，以及通过/问题 Step 的默认折叠状态；
- 新建方式页三张入口卡必须整卡可点击、具有按压反馈，并在小屏或字体放大时保持文字完整可见；
- active Step 高度不小于未开始 Step、后续 Step 持续显示“开始”、累计用时和滑动浏览不改变计时；
- 制作页左侧滑块随步骤列表滚动位置变化，且不再创建 active Step 轨道圆点；
- 制作页加载及位置变化后，active Step 自动定位到列表第二行的视觉位置，列表首尾也不得将其裁掉；
- 底部导航、详情返回图解库、仅保存与保存并开始的不同去向；
- 主页、图解库、详情、历史和制作页的空、错误、加载状态；
- 图解库封面只显示顶部圆角，随机半透明纹理和真实图片均不得从圆角遮罩外泄；
- 图解库搜索框、三个 Tab 和右侧新建按钮在 390 × 844、小屏及字体放大时均可操作，触控目标不小于 48 × 48 dp；
- Android 返回键、字体放大、小屏、横屏和底部安全区布局。
- Android 返回手势必须覆盖二级页面逐层返回、制作页返回时暂停计时，以及主页返回后台后连续两次重新进入不崩溃。
- Android 分享 APK 必须包含授权内部 `cache` 目录的 `FileProvider` paths；至少在一个 Android 14/15 设备上验证长图可打开系统分享面板并被目标应用读取。
- 放弃 Project 后再次进入来源 Pattern 详情，编辑和删除限制必须立即解除，不得沿用放弃前的缓存状态。

正式应用当前通过 CTest 中的 `gz_app_qml_smoke` 验证根 QML 和全部已注册页面能加载、启动
控制器能完成独立 SQLite 数据库迁移、全部核心 ViewModel 均完成装配，并且不会访问真实用户
数据库。它是启动级冒烟测试，不代替后续页面交互测试。

### 4.1 视觉回归

- 以 srs/design/界面效果图/views/ 的 390 × 844 画板为视觉基准；
- 主页、图解库、详情、编辑器、识别复查、制作中、分享、历史和我的至少各保留一张同尺寸截图；
- P0/P1/P2 视觉差异必须修复后才可交付，剩余 P3 仅作为后续记录；
- 所有可点击目标 Android 不小于 48 × 48 dp，颜色不得作为唯一状态信号。

## 5. 当前完成条件

- 文档与目录调整必须通过 `git diff --check`；
- 数据库 base 发生变化时，必须运行 `src\examples\db_example\build_and_run.bat --build-only`；
- 数据库行为必须运行 `src\examples\db_example\build_and_run.bat --headless`，并要求所有检查通过；
- QML/C++ 接口或 example 页面发生变化时，必须运行 `src\examples\db_example\build_and_run.bat --qml-smoke`；
- 正式应用入口或 `qml/Main.qml` 发生变化时，必须构建 `gz_app_qmllint` 并运行
  `ctest --test-dir build -R gz_app_qml_smoke --output-on-failure`；
- 根 CMake 工程必须使用 MSVC 2022 x64 + Ninja 成功配置和构建；
- 根构建目录必须运行 `ctest --test-dir build --output-on-failure`，数据库 headless 与 QML smoke
  测试均须通过；
- QML example 变更必须构建 `db_example_qmllint` 目标；警告应修复或在交付说明中明确记录；
- `domain` 发生变化时，必须运行 `domain_patternvalidator_tests` 和
  `domain_progressnavigator_tests`；快照 JSON 发生变化时还必须运行
  `domain_patternsnapshotjson_tests`；
- schema migration 或 `database/sp_call` 发生变化时，必须运行
  `database_repository_tests`；
- `database/base` 安全改造必须先通过 NULL、中文、单引号、Blob、`QVariant` 主键、
  `rowsAffected`、多表事务和中间失败回滚测试，才能开始 Repository 迁移；
- 三个 Repository 必须逐个迁移；每完成一个都运行全部数据库集成测试，不允许等三个全部替换后再统一验证；
- Repository 门禁全部通过后，才进入 App 初始化、MigrationManager 启动接入和上层模块实现；
- `ProjectExecutionModel` 发生变化时，必须运行 `project_execution_model_tests`；
- `HomeModel` 发生变化时，必须运行 `home_model_tests`；
- `PatternEditorModel` 或 PatternService 校验接口发生变化时，必须运行
  `pattern_editor_model_tests` 和 `application_service_tests`；
- `TextPatternParser` 或 `TextImportModel` 发生变化时，必须运行
  `text_import_model_tests`；
- `HomeViewModel` 或 `PatternSummaryListModel` 发生变化时，必须运行
  `home_viewmodel_tests`；
- Pattern 编辑、文字预览、制作页 ViewModel 或其列表模型发生变化时，必须运行
  `workflow_viewmodel_tests`；
- 正式 Android 应用入口发生变化时，必须使用 Android arm64-v8a Kit 构建
  `gz_app_make_apk`，并确认生成的 APK 包含 `arm64-v8a` 原生库；
- 无法运行的检查必须在交付说明中明确原因。

后续需要继续补充 Model、ViewModel 的 Qt Test 和 Android 构建门禁。
