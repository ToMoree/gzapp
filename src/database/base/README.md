# Database Base

数据库连接、连接池、通用查询构造和底层执行封装。这里不放 Pattern 或 Project 的具体业务查询。

当前统一使用 `DBConnectionPool` 和 `Query` 及其 Selector/Inserter/Updater/Deleter helpers。旧的 `AConnectionPool`、`ASqlQuery` 已移除。

这些 helpers 已通过 `src/db_demo` 验证 Qt 6.10.3/MSVC 编译、SQLite 事务提交与回滚，以及多线程连接归属和并发写入。当前值仍通过字符串生成 SQL，尚未完成参数绑定改造；在此之前，`database/sp_call` 不得把用户输入直接交给这些 helpers。
