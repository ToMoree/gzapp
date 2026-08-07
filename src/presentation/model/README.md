# Model

组织业务流程并与 `application` Service 协作，为 ViewModel 提供稳定的 C++ 状态和操作结果。
Model 可以组合其他 Model 的可靠状态，但业务读写最终必须经过 Service。

Model 可以读取 Service 返回的 `domain` 值类型，但不直接访问 Repository、`database/base`、
`QSqlQuery` 或 SQL。持久化失败时继续保留最后一次成功状态，禁止乐观发布未保存的新状态。

- `ProjectExecutionModel`：组织制作进度、Step 展示状态、计时和 Project 操作结果；
- `HomeModel`：组织 Pattern 摘要列表、Active Project 入口和首页/制作页路由。
- `PatternEditorModel`：保存编辑副本，组织 Pattern、Round 和 Step 的增删改排序，并区分
  Draft 与 Ready 校验和保存；删除方法只在 ViewModel/QML 完成确认后调用。
- `TextImportModel`：保留名称和粘贴原文，管理格式检查的内部候选状态，将候选结构交给
  `PatternEditorModel` 编辑；格式检查本身不保存数据库。
- `PatternSummaryListModel`：将首页 Pattern 摘要转换为固定的 QML 列表角色；内容未变化时
  不重置列表，避免无意义刷新和滚动位置丢失。
- `PatternStructureListModel`：向编辑页暴露 Round、Step 及格式通过状态；
- `TextParseIssueListModel`：向文字格式检查页暴露解析问题、圈号和原文位置；
- `ProjectStepListModel`：向制作页暴露步骤状态、累计用时和后续 Step 的 `canStart`；仅计时值变化时使用
  `dataChanged`，避免每秒重置列表。
