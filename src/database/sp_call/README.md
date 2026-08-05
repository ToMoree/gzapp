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
- base helper 无法清晰表达的 upsert、复杂 JOIN 或批量操作，使用 `Query::execute(SqlStatement)` 安全预编译接口；业务值仍必须放在独立绑定列表中；
- `sp_call` 不直接持有 `QSqlDatabase` 或 `QSqlQuery`，也不向上层泄漏 Qt SQL 查询对象。

`PatternRepository`、`ActiveProjectRepository`、`ImageAssetRepository` 已迁移到 base，并分别通过数据库集成测试。跨表写入统一使用 `TransactionContext`；任一中间语句失败后保留首个错误并阻止提交。
