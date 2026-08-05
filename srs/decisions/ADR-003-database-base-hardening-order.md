# ADR-003：数据库 Base 安全改造与上层实施顺序

- 状态：已接受
- 日期：2026-08-05

## 背景

现有 `database/base` 查询构造器会把部分值拼入 SQL，事务不能稳定保证跨表操作共享同一连接，
并存在事务中间失败被后续成功状态覆盖的风险。三个 Repository 当前使用直接绑定参数的
`QSqlQuery` 保证安全，不能在 base 能力不足时进行机械替换。

正式 App、Service、表现层和 QML 都依赖可靠的持久化边界，因此必须先完成数据库基础能力，
再由下向上推进。

## 决策

数据库阶段严格按以下顺序实施：

1. `Inserter`、`Selector`、`Updater`、`Deleter` 生成“SQL 模板 + 绑定值”，不得把业务值拼入 SQL；
2. 新增事务上下文，使一次事务内的所有语句共享同一个数据库连接，并支持跨表事务；
3. 事务采用粘性失败状态：任一中间语句失败后保留首个错误、标记必须回滚，后续成功不得覆盖；
4. 插入结果主键使用 `QVariant`，同时支持 SQLite 整数主键和 UUID 文本主键；
5. 执行结果提供 `rowsAffected`、结构化错误，以及只接受 SQL 模板和绑定值的安全预编译原始 SQL 接口；
6. 增加 NULL、中文、单引号、Blob、多表事务及中间失败回滚测试，并全部通过；
7. 将 `PatternRepository`、`ActiveProjectRepository`、`ImageAssetRepository` 逐个迁移到 base；每迁移一个都运行 Repository 集成回归，不一次性机械替换；三个 Repository 的内部先后顺序在实施时按依赖和风险确定。

数据库阶段完成后，继续按以下顺序实施：

1. 正式 App 启动数据库初始化；
2. `MigrationManager` 接入启动流程；
3. `PatternService`、`ProjectService`；
4. `presentation/model`；
5. ViewModel；
6. QML 页面。

上一个阶段未满足测试门禁时，不进入下一个阶段。

## 备选方案

### 先实现页面，再补数据库基础能力

可以较快看到界面，但会让 Service、Model 和 ViewModel 建立在不稳定的事务与错误语义之上，
后续返工范围更大。

### 直接把 Repository 改成旧 Query Builder

调用形式更统一，但旧接口会拼接值且不能可靠传播事务中间错误，会降低当前 Repository 已具备的
参数绑定和原子性保证。

### 长期保留 Repository 中的直接 `QSqlQuery`

短期安全，但连接、事务、错误转换和结果处理会持续重复，无法形成统一且可测试的数据库边界。

## 后果

- base 改造期间，现有 Repository 继续保留安全的参数绑定实现；
- base API 的兼容性可以调整，以正确性、安全性和可测试性优先；
- Repository 迁移必须逐个完成并保留行为回归证据；
- App 启动装配及其上层业务实现被明确后置；
- 新增 schema v2 迁移时复用已经通过门禁的事务和预编译执行能力。
