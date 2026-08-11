# Unit Tests

纯 C++ 领域逻辑、Model 和 ViewModel 状态/信号测试。

当前已建立：

- `domain_patternvalidator_tests`：Pattern 保存、开始 Project、快照和进度范围校验；
- `domain_progressnavigator_tests`：重复、Step、Round 边界以及前进/回退严格对称性。
- `application_service_tests`：Pattern 与 Project 应用服务的业务分支和失败传播；
- `project_execution_model_tests`：制作进度、跳步、计时及持久化失败状态；
- `home_model_tests`：首页路由、Pattern 列表与 Active Project 操作；
- `pattern_editor_model_tests`：Pattern、Round、Step 编辑、校验与保存；
- `text_import_model_tests`：整段文字解析、问题报告、候选预览、确认、取消和原文保留。
- `home_viewmodel_tests`：首页属性、列表角色、通知信号、QML 命令委托、路由和失败状态。
- `workflow_viewmodel_tests`：Pattern 编辑、文字预览和制作页 ViewModel 的属性、列表角色、
  命令委托、计时、重新开始、最终位置及失败保持。
