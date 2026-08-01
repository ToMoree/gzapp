# Database SP Call

业务级数据库调用，例如 Pattern、Project 和图片资源的具体查询与写入。调用由 `presentation/model` 或应用服务组织，底层能力复用 `database/base`。

目录名沿用项目约定；SQLite MVP 不依赖数据库存储过程。
