# Pages

页面级 QML 组件。

- `HomePage.qml`：Active Project 入口、Pattern 列表、新建、编辑、删除和开始制作；
- `NewPatternPage.qml`：选择粘贴文本、按步骤新建或尚未开放的图片识别；
- `TextImportPage.qml`：粘贴原文、格式检查及失败问题展示；
- `PatternEditorPage.qml`：Pattern 名称、Round/Step 结构编辑及 Draft/Ready 保存；
- `ProjectPage.qml`：当前步骤、位置指示条、重复进度、步骤累计用时、重新开始、向后跳转、完成、再做一个和放弃。

页面只绑定 ViewModel 并转发交互，不包含校验、进度算法或数据库操作。
