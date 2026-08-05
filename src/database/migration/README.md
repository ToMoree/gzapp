# Database Migration

SQLite schema 使用 `PRAGMA user_version` 按版本迁移。迁移由 `MigrationManager` 在业务读写开始前统一执行，每个版本位于独立 SQL 资源中，并在显式事务内完成。

规则：

- 已发布 SQL 文件不可原地修改；
- 新变更增加下一个顺序版本；
- 迁移失败必须回滚并阻止业务写入；
- 数据库版本高于当前程序支持版本时拒绝打开，不猜测降级。

当前 schema 版本为 1，对应 `migrations/001_initial.sql`。
