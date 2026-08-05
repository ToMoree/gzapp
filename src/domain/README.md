# Domain

纯 C++ 领域实体、校验规则和进度算法。该层不依赖 QML、ViewModel 或数据库实现。

当前包含：

- `Pattern`、`Round`、`Step` 和 `ImageCard` 可编辑值对象；
- `PatternSnapshot`、`ProjectProgress` 和不提供快照更新接口的 `ActiveProject`；
- `PatternSnapshotJson` 的 schema v1 快照序列化、严格反序列化和版本拒绝；
- `ImageAsset` 图片资源元数据值对象；
- `PatternValidator` 的草稿保存、开始制作、快照与进度校验；
- `ProgressNavigator` 的下一位置、上一位置及完成确认边界。

领域对象使用 Qt Core 值类型，但不继承 `QObject`，不执行 SQL、文件读写或界面操作。
