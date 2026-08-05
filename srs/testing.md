# 测试策略

状态：根 CMake、数据库 base demo、domain 单元测试与数据库集成测试门禁已建立
版本：0.5
更新日期：2026-08-04

## 1. 当前策略

- 当前阶段以 C++ 自动化测试为主；
- `tests/qml` 保留目录结构，QML 自动化测试范围后续讨论；
- ViewModel 测试必须验证 `Q_PROPERTY` 的值、属性变更信号和 `Q_INVOKABLE` 调用结果；
- C++ 状态正确不能单独证明 QML 属性名、导入、绑定表达式或布局正确，因此 QML 自动化后置不等于免除界面验证；
- Android 正式发布前必须执行 QML 加载和真机或模拟器手工冒烟验证。

## 2. `tests/unit`

覆盖：

- `domain` 的实体校验、ProgressNavigator 推进与回退边界；
- `util` 的 JSON 序列化、反序列化和错误输入；
- `application` 的 PatternService、ProjectService 业务分支；
- `presentation/model` 的业务组织、成功与失败状态；
- `presentation/viewmodel` 的初始属性、属性更新、`QSignalSpy` 信号次数和 `Q_INVOKABLE` 委托行为。

单元测试不得连接真实用户数据库或依赖 Android 设备。

## 3. `tests/integration`

覆盖：

- `database/base` 的连接生命周期、事务提交与回滚；
- `database/sp_call` 的实际增删改查和对象映射；
- schema 创建与逐版本迁移；
- 外键级联、单 Active Project 约束和图片资源保护；
- 保存失败、迁移失败和数据库读取错误；
- Pattern 删除后 Active Project 快照及图片引用仍然有效。

数据库集成测试使用独立临时文件数据库。涉及连接线程归属、关闭重开或 WAL 文件行为时，不使用纯内存数据库替代。

## 4. `tests/qml`

当前只保留目录。后续至少评估：

- QML 模块和根组件能否加载；
- ViewModel 属性和方法名称是否与 QML 引用一致；
- 核心页面在错误、空数据和 Active Project 状态下是否可创建；
- Android 返回键、字体放大和小屏布局。

## 5. 当前完成条件

- 文档与目录调整必须通过 `git diff --check`；
- 数据库 base 发生变化时，必须运行 `src\examples\db_example\build_and_run.bat --build-only`；
- 数据库行为必须运行 `src\examples\db_example\build_and_run.bat --headless`，并要求所有检查通过；
- QML/C++ 接口或 example 页面发生变化时，必须运行 `src\examples\db_example\build_and_run.bat --qml-smoke`；
- 根 CMake 工程必须使用 MSVC 2022 x64 + Ninja 成功配置和构建；
- 根构建目录必须运行 `ctest --test-dir build --output-on-failure`，数据库 headless 与 QML smoke
  测试均须通过；
- QML example 变更必须构建 `db_example_qmllint` 目标；警告应修复或在交付说明中明确记录；
- `domain` 发生变化时，必须运行 `domain_patternvalidator_tests` 和
  `domain_progressnavigator_tests`；快照 JSON 发生变化时还必须运行
  `domain_patternsnapshotjson_tests`；
- schema migration 或 `database/sp_call` 发生变化时，必须运行
  `database_repository_tests`；
- 无法运行的检查必须在交付说明中明确原因。

后续需要继续补充 Model、ViewModel 的 Qt Test 和 Android 构建门禁。
