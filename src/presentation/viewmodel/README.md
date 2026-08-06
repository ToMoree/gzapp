# ViewModel

面向 QML 的 `QObject` 类型，声明 `Q_PROPERTY`、发出属性变更信号，并提供必要的
`Q_INVOKABLE` 操作入口。

- `HomeViewModel`：暴露首页路由、忙碌状态、Active Project、Pattern 列表和错误信息；
  将加载、开始制作、删除及页面切换命令委托给 `HomeModel`；
- ViewModel 只在属性真实变化后发送通知；Model 操作失败时保留已发布状态并暴露中文错误；
- ViewModel 实例由后续 `app` 依赖装配创建并注册给 QML，不在 ViewModel 内部查找全局服务。
