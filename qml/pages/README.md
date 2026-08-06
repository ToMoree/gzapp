# Pages

页面级 QML 组件。

- `HomePage.qml`：Active Project 入口、Pattern 列表、新建、导入、编辑、删除和开始制作；
- `TextImportPage.qml`：粘贴原文、解析问题展示和预览确认；
- `PatternEditorPage.qml`：Pattern 名称、Round/Step 结构编辑及 Draft/Ready 保存；
- `ProjectPage.qml`：当前步骤、重复进度、步骤累计用时、推进、回退、首步跳转、完成和放弃。

页面只绑定 ViewModel 并转发交互，不包含校验、进度算法或数据库操作。
