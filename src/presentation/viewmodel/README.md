# ViewModel

面向 QML 的 `QObject` 类型，声明 `Q_PROPERTY`、发出属性变更信号，并提供必要的
`Q_INVOKABLE` 操作入口。

- `HomeViewModel`：暴露首页路由、忙碌状态、Active Project、Pattern 列表和错误信息；
  将加载、开始制作、删除及页面切换命令委托给 `HomeModel`；
- `PatternEditorViewModel`：暴露 Pattern 元数据、Round/Step 结构、Draft/Ready 校验和完整编辑
  命令；删除命令只在 QML 完成确认后调用；
- `TextImportViewModel`：暴露输入、解析问题、预览确认和取消，并与编辑器 ViewModel 共享同一
  候选草稿；解析和确认不触发保存；
- `ProjectExecutionViewModel`：暴露当前位置、重复进度、步骤状态、累计用时和完成确认，并将
  推进、回退、首步跳转、暂停恢复、完成和放弃委托给制作 Model；
- ViewModel 只在属性真实变化后发送通知；Model 操作失败时保留已发布状态并暴露中文错误；
- ViewModel 实例由后续 `app` 依赖装配创建并注册给 QML，不在 ViewModel 内部查找全局服务；
  `ProjectExecutionViewModel` 的显示计时器只刷新界面值，持久化仍由应用服务处理。
