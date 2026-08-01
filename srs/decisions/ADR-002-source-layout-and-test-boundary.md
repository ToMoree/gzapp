# ADR-002：源码目录、表现层职责与测试边界

- 状态：已接受
- 日期：2026-07-31

## 背景

现有 `src` 包含一套数据库连接与 Query Builder 封装，同时混有 Widgets、线程和查询示例。MVP 将使用 QML、ViewModel、C++ 业务层和 SQLite，需要先把可复用封装与 demo 分开，并明确 Model、ViewModel 和测试职责。

## 决策

- `domain` 保存纯 C++ 实体、校验和进度算法；
- `util` 保存 JSON 等无业务归属工具；
- `application` 保存 PatternService、ProjectService 等业务类封装；
- `database/base` 保存数据库通用封装；
- `database/sp_call` 保存具体业务数据库调用，SQLite MVP 不依赖存储过程；
- `presentation/viewmodel` 保存供 QML 绑定和调用的 QObject；
- `presentation/model` 组织业务逻辑并与 application、database 协作；
- `app` 负责启动、依赖装配和 QML 注册；
- `examples/db_example` 建立为 CMake + Qt Quick/QML 验证程序，覆盖数据库 base helpers、事务和多线程 SQLite，不进入正式 App；
- 自动化测试当前以 C++ 为主，QML 测试目录保留并后续扩展。

## 备选方案

### 沿用单层 `src`

文件少时简单，但数据库通用封装、业务查询、UI 和 demo 会持续混杂，无法形成清晰依赖边界。

### ViewModel 同时处理 SQL 和业务逻辑

初期文件较少，但属性绑定层会承担数据库生命周期和事务职责，难以独立测试和维护。

### 当前立即建立完整 QML 自动化测试

覆盖更完整，但现阶段页面和 QML 工程尚未建立，先保留目录并优先验证 C++ 状态传播与数据库行为。

## 后果

- 通用数据库代码和业务数据库调用具有明确边界；
- ViewModel 可以通过属性、信号和可调用方法进行 C++ 自动化测试；
- Model 可以组织业务与数据库交互，但不得包含原始 SQL；
- QML 自动化测试被后置，正式发布前仍需补充组件加载检查和 Android 界面冒烟验证；
- `examples/db_example` 提供数据库 base 的可重复验证入口，但不决定正式 App 的页面或业务架构。
