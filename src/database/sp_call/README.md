# Database SP Call

业务级数据库调用，例如 Pattern、Project 和图片资源的具体查询与写入。调用由 `presentation/model` 或应用服务组织，底层能力复用 `database/base`。

目录名沿用项目约定；SQLite MVP 不依赖数据库存储过程。

当前接口：

- `PatternRepository`：Pattern 聚合的事务保存、读取、列表和删除；
- `ActiveProjectRepository`：不可变 JSON 快照与图片引用的原子创建、恢复、进度更新和删除；
- `ImageAssetRepository`：图片元数据写入、读取及无引用时回收记录。

Repository 只返回领域对象或结构化数据库错误，不向上层暴露 `QSqlQuery`。所有业务值均使用参数绑定。

## SQL 执行约定

- 默认优先复用 `database/base` 的 `Inserter`、`Selector`、`Updater`、`Deleter`、连接和事务封装；
- base 接口必须先满足参数绑定、完整事务错误传播、受影响行数检查和结构化错误转换，才能承载业务输入；
- base 无法安全表达的迁移、PRAGMA、复杂查询或批量操作，可以在本层直接使用 `QSqlQuery`，但必须使用参数绑定且不得向上层泄漏查询对象；
- 当前 base 的旧查询构造器仍会生成包含值的 SQL 字符串，因此现有 Repository 暂时保留直接绑定参数的 `QSqlQuery` 实现；后续先改造 base，再逐步迁移，不做降低安全性的机械替换。

`PatternRepository`、`ActiveProjectRepository`、`ImageAssetRepository` 逐个迁移，具体先后顺序按实施依赖和风险确定。每个 Repository 单独迁移并运行完整数据库集成测试。base 尚未满足 ADR-003 的参数绑定、共享事务连接、粘性错误、`QVariant` 主键、`rowsAffected` 和安全预编译执行门禁前，不开始迁移。
