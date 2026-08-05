# 编码规则

状态：已接受

版本：0.3

更新日期：2026-08-05

## 1. 适用范围与原则

本规则适用于项目中的 C++20、Qt/QML、CMake、SQLite SQL 和测试代码。

- 优先遵循 Qt 官方编码风格和 QML 编码约定；
- 本文只补充 Qt 规则未覆盖或本项目需要明确的内容；
- 修改既有文件时保持该文件风格一致，计划性重构除外；
- 可由工具稳定判断的格式问题交给工具，不依赖人工记忆；
- 可读性优先于机械套用规则，不为减少行数牺牲语义；
- 当前任务、已接受 ADR、需求和架构文档的优先级高于本文。

## 2. 文件与文本

- 源码、QML、CMake、SQL 和 Markdown 统一使用 UTF-8；
- Git 中统一保存 LF 换行，Windows 构建脚本 `.bat` 可以使用 CRLF；
- 文件末尾保留一个换行，不保留行尾空格；
- 一个 C++ 主要类型使用一组同名 `.h` 和 `.cpp` 文件；
- C++ 文件名使用全小写，不使用空格，例如 `patternservice.h`；
- QML 组件文件名使用大驼峰并与组件名一致，例如 `ProjectPage.qml`；
- 目录名和 CMake target 使用全小写加下划线，例如 `database_base`；
- 不提交构建产物、数据库文件、IDE 用户配置或包含本机绝对路径的文件。

## 3. C++ 格式

### 3.1 缩进与行宽

- 使用 4 个空格缩进，不使用 Tab；
- 代码行原则上不超过 100 个字符；
- 每行只声明一个变量，每行只写一条语句；
- 变量在首次需要的位置声明，并尽量缩小作用域；
- 连续逻辑之间使用一个空行分组，不使用多个连续空行。

### 3.2 花括号

函数实现、类、结构体和命名空间的左花括号另起一行：

```cpp
class PatternService
{
public:
    void savePattern();
};

void PatternService::savePattern()
{
}
```

控制语句和 lambda 使用同行左花括号：

```cpp
if (pattern.isValid()) {
    save(pattern);
} else {
    reportError();
}
```

- 单行控制语句可以省略花括号，但语句必须另起一行；
- 任一分支包含多行时，整个 `if/else` 结构统一使用花括号；
- 不在 `return`、`break` 或 `continue` 后添加无意义的 `else`；
- 空循环体或空条件体必须显式使用 `{}`。

### 3.3 空格与换行

- 指针和引用符号靠近变量名：`QObject *object`、`const QString &name`；
- 二元运算符两侧留空格，逗号后留一个空格；
- 控制关键字与左括号之间留空格，例如 `if (`、`for (`；
- 长表达式换行时，运算符放在新行开头；
- 长参数列表按 Qt 风格对齐，优先让每个逻辑参数清晰可见；
- 避免 C 风格强制转换，使用 C++ 命名转换。

## 4. C++ 命名

- 类、结构体和枚举类型使用大驼峰：`PatternService`、`ProjectStatus`；
- 函数、变量和参数使用小驼峰：`savePattern()`、`patternId`；
- 私有成员变量使用 `m_` 前缀：`m_currentStepIndex`；
- 布尔值优先使用 `is`、`has`、`can`、`should` 前缀；
- getter 不使用 `get` 前缀：`name()`；setter 使用 `setName()`；
- 编译期常量使用 `k` 加大驼峰：`kSchemaVersion`；
- 使用 `enum class`，枚举值使用大驼峰：`ProjectState::Active`；
- 缩写按普通单词处理：`SqlQuery`、`JsonParser`、`QmlEngine`、`patternId`；
- 名称表达业务含义，除短循环计数器外不使用单字母或含义不清的缩写；
- 项目类型不使用 `Q` 前缀，避免与 Qt 自身类型混淆。

## 5. 头文件与接口

- 头文件使用 `#pragma once`；
- `.cpp` 首先包含对应头文件，再包含项目头文件、Qt 头文件和标准库头文件；
- 每组 include 内按字母顺序排列，组之间空一行；
- 能前置声明时可以前置声明，但不以牺牲接口清晰度为代价；
- 头文件不得使用 `using namespace`；源文件也原则上不使用；
- 重写虚函数只写 `override`，不重复写 `virtual`；
- 不允许复制的类型使用 `Q_DISABLE_COPY` 或显式删除复制操作；
- 不会抛异常的移动、析构和简单查询函数应标记 `noexcept`；
- 有价值的返回值使用 `[[nodiscard]]`；
- 不为未来可能需求提前增加公共接口。

## 6. Qt 类型、C++ 标准库与所有权

- Qt/QML、数据库和应用层边界优先使用 Qt 类型，如 `QString`、`QList`、`QVariant`；
- 算法、所有权和纯 C++ 工具优先使用标准库，如 `std::unique_ptr`、`std::optional`；
- `domain` 不依赖 QObject、QML、Qt SQL、文件系统或平台 API；允许使用 Qt Core 值类型；
- QObject 默认使用父子关系管理生命周期；不得用 `std::shared_ptr` 管理有父对象的 QObject；
- 非 QObject 独占对象使用 `std::unique_ptr`；只有确有共享所有权时才使用 `std::shared_ptr`；
- 裸指针表示非拥有引用，接口无法保证非空时必须检查；
- 异步代码持有 QObject 时使用明确的生命周期策略，必要时使用 `QPointer`；
- 不返回指向临时对象、局部容器元素或已释放 QObject 的指针和引用；
- 时间持久化统一使用 UTC Unix epoch 毫秒，业务代码不得混用本地时间语义。

## 7. QObject、属性与信号

- 只有需要信号槽、属性系统、线程亲和性或 QML 暴露的类型才继承 QObject；
- QML 可见属性使用小驼峰，并提供明确的 `READ` 和 `NOTIFY`；
- 只读且不会被继承修改的 QML 属性优先标记 `FINAL`；
- 属性值确实改变后才发送变更信号；发信号前对象必须已处于一致状态；
- 属性通知信号命名为 `<property>Changed`，不携带可由 getter 读取的重复状态；
- `Q_INVOKABLE` 只承担界面命令入口，不直接编写 SQL 或复杂领域算法；
- 不允许异常穿过 Qt 信号槽、事件循环、QML 调用或线程边界；
- 跨线程连接显式确认接收对象线程，UI 状态只能在主线程更新；
- lambda 捕获 QObject 时不得无条件使用可能悬空的裸 `this`。

## 8. 分层与依赖

依赖方向为：

```text
QML -> viewmodel -> model -> application -> database/sp_call -> database/base
                              -> domain
database/sp_call -> database/base
app -> 各层装配
```

- `domain`：实体、校验、进度算法，不读取数据库，不依赖界面；
- `util`：无业务归属的通用工具，不反向依赖业务层；
- `application`：业务用例和事务意图，不依赖 QML 控件；
- `database/base`：连接和通用 SQL 能力，不知道 Pattern、Project 等业务概念；
- `database/sp_call`：业务 Repository 和具体持久化操作，优先通过 `database/base` 的通用查询与事务接口完成；
- `presentation/model`：组织界面所需业务状态，业务读写只调用 `application` Service，并读取
  其返回的 `domain` 值类型；可以组合其他 Model 的可靠状态，但不得绕过 Service；不得直接
  依赖 Repository、`database/base`、`QSqlQuery` 或 SQL；
- `presentation/viewmodel`：暴露 `Q_PROPERTY`、信号和 `Q_INVOKABLE`，不承担持久化细节；
- `app`：启动、依赖装配、QML 类型注册和平台生命周期接入；
- QML 不直接访问数据库、Repository 或全局服务定位器。

禁止形成反向依赖或循环依赖。确需跨层通信时，通过窄接口、返回值或信号完成。

## 9. 错误处理与日志

- 可预期的业务失败使用明确的结果类型或错误对象，不使用异常控制正常流程；
- 异常仅用于无法在当前层恢复的初始化失败或违反底层契约的情况；
- 捕获异常时保留原始原因，不使用空 `catch`；
- 面向用户的错误与诊断信息分离：用户信息可理解，日志保留技术上下文；
- 错误对象至少能表达错误类别和可读消息，不依赖解析日志字符串；
- 保存失败、迁移失败和数据损坏不得静默忽略或自动重建用户数据；
- 日志使用 `QLoggingCategory`，不得提交临时 `qDebug()`；
- 日志不得记录用户图解正文、图片内容、隐私数据或密钥；
- 不记录相同错误的多份重复日志，由最了解上下文且能决定处理方式的层记录。

## 10. SQLite 与多线程

- 所有用户输入必须使用绑定参数，不得拼接进入 SQL；
- SQL 关键字使用大写，表名和列名使用 `snake_case`；
- 每个连接建立后立即启用 `PRAGMA foreign_keys = ON`；
- `QSqlDatabase` 和 `QSqlQuery` 只能在创建它们的线程中使用和销毁；
- 不在线程之间传递连接对象、查询对象或仍依赖查询结果的惰性对象；
- 工作线程结束前释放查询并关闭该线程拥有的连接；
- 跨多表写入、进度更新、Project 创建和删除必须使用显式事务；
- 事务作用域尽量短，事务内不执行文件选择、图片解码或网络操作；
- Repository 返回领域数据或结构化错误，不向上层泄漏 `QSqlQuery`；
- `database/sp_call` 应优先使用 `Inserter`、`Selector`、`Updater`、`Deleter` 和 base 事务封装，避免重复实现连接获取、SQL 执行和错误转换；
- 只有在 base 无法安全表达迁移、PRAGMA、复杂查询或批量操作时，才允许在 `database/sp_call` 内直接使用 `QSqlQuery`；直接使用时仍必须采用参数绑定，并保持 Repository 的事务与错误边界；
- 判断 base 接口是否可用于业务数据时，必须同时确认参数绑定、事务内任一语句失败均可传播、受影响行数可检查以及错误信息不会被后续查询覆盖；任一条件不满足时不得勉强复用；
- 已发布迁移不可原地修改；新 schema 变更必须增加版本并提供顺序迁移；
- 迁移或写入失败必须回滚，禁止自动删除并重建用户数据库。

当前 `database/base` 尚未完成全路径参数绑定和事务错误传播改造；完成前，业务层不得把用户输入直接交给会生成 SQL 字符串的旧接口。现有 Repository 可以继续直接使用带绑定参数的 `QSqlQuery`，后续应先升级 base 并补齐回归测试，再逐步迁移到统一封装。

### 10.1 `database/base` 改造门禁

- `Inserter`、`Selector`、`Updater`、`Deleter` 只能生成 SQL 模板和独立绑定值，业务值不得出现在生成的 SQL 文本中；
- SQL 模板使用命名或位置占位符，执行层统一调用 `prepare()` 和绑定接口；
- 事务上下文必须独占并复用同一个线程所属数据库连接，事务内所有 helper 和安全原始 SQL 都显式使用该上下文；
- 事务中任一语句失败后，事务上下文进入不可提交状态，保留首个结构化错误；后续成功不得清除或覆盖该错误；
- 事务上下文析构时若未成功提交必须回滚，不允许隐式提交；
- 插入主键使用 `QVariant` 表达，不假设主键必为整数；
- 写入结果必须提供 `rowsAffected`，调用方可区分成功修改、零行匹配和执行失败；
- 数据库错误至少包含错误类别、驱动错误文本和必要的执行上下文，不向上层暴露 `QSqlQuery`；
- 安全原始 SQL 接口只接受 SQL 模板和绑定值，不提供把业务值直接拼接成 SQL 的便捷接口；
- `PatternRepository`、`ActiveProjectRepository`、`ImageAssetRepository` 必须逐个迁移，每一步保持外部行为和事务边界不变；具体先后顺序按实施依赖和风险确定；
- 上述能力和测试完成前，不开始依赖新 base 的 App、Service 或表现层实现。

## 11. QML

- Qt 6 import 不写版本号；删除重复或未使用的 import；
- 一个 QML 文件只定义一个主要组件；可复用视觉单元提取到 `qml/components`；
- `id` 使用小驼峰，根对象通常命名为 `root`；
- 对象内容顺序遵循 Qt 约定：`id`、属性、信号、JavaScript 函数、对象属性、子对象；
- 不同类别之间空一行，相关属性放在一起；
- 引用外层对象属性时通过 `id` 显式限定，不使用未限定访问；
- 委托或组件依赖外部数据时优先声明 `required property`；
- 信号处理器需要参数时使用具名箭头函数，例如 `event => { ... }`；
- 多行 JavaScript 语句使用分号；超过少量简单语句的逻辑移到 C++ 或独立函数；
- QML 只负责显示、绑定、动画和交互转发，不实现进度算法、校验、事务或 SQL；
- 不混用互相冲突的 anchors 和 Layout 几何控制；
- 用户可见文字使用 `qsTr()`；用户输入的 Pattern 原文不得翻译或改写；
- 不在主线程执行同步数据库查询、文件复制、图片解码或其他可能阻塞界面的操作；
- 使用 `qmllint`，新增代码不得引入未解释的警告；
- 使用 `qmlformat` 统一机械格式，人工调整只用于工具无法正确表达的布局。

## 12. CMake

- 使用 target-based CMake，不使用全局 include path、编译定义或链接目录污染其他 target；
- 每个模块声明自己的源文件和 `PUBLIC`、`PRIVATE`、`INTERFACE` 依赖；
- C++ 标准由根工程统一设置为 C++20，子目录不得静默降低或覆盖；
- Qt 模块通过 `find_package(Qt6 ...)` 和 `Qt6::<Module>` target 引用；
- 平台差异使用窄范围条件表达，公共业务代码中避免散布平台宏；
- 构建输出继续使用 `cmake/GzOutputLayout.cmake` 的平台和配置分层；
- 测试通过 CTest 注册，测试不得依赖真实用户数据或固定本机绝对路径。

## 13. 测试规则

- 新增或修改业务行为时，同一改动必须包含相应测试；
- 测试名称描述行为和预期，不描述实现细节；
- 一个测试聚焦一个失败原因，准备、执行、断言三个阶段清晰分隔；
- 单元测试必须可重复、可独立运行，不依赖执行顺序、网络或系统当前时间；
- 时间、UUID、文件目录和外部服务通过可替换依赖控制；
- 数据库集成测试使用独立临时文件，每个测试拥有隔离数据；
- 多线程测试必须设置有限超时，不允许无限等待；
- ViewModel 测试同时验证属性值、通知信号次数和失败状态；
- 修复缺陷时先增加能复现缺陷的回归测试；
- 完成条件以 `srs/testing.md` 为准。

## 14. 注释与文档

- 代码通过命名表达“做什么”，注释重点解释“为什么”和约束；
- 不写重复代码字面含义、已失效或无法验证的注释；
- `TODO` 必须说明未完成事项及触发条件，不写无上下文的 `TODO`；
- 公共接口、线程限制、所有权、事务边界和非显然前置条件必须有文档；
- 代码标识符使用英文，产品文档和用户界面使用中文；
- 代码注释优先使用中文；引用协议、外部 API 名称和通用术语时可使用英文；
- 修改行为时同步更新需求、ADR、README 和测试说明中的相关内容。

## 15. 工具门禁

提交前至少满足：

- `git diff --check` 无错误；
- C++ 编译开启项目约定的警告级别，新增代码不引入警告；
- QML 通过 `qmllint`；
- 修改过的 QML 使用 `qmlformat`；
- 执行 `srs/testing.md` 中与本次改动相关的构建和测试；
- 不使用格式化工具批量改写与任务无关的旧文件。

后续应在仓库中增加 `.clang-format`、`.qmlformat.ini` 和对应 CMake/CI 检查，使可机械执行的
规则自动化；配置落地前，以本文和同目录既有代码为准。

## 16. 参考

- [Qt Coding Style](https://wiki.qt.io/Qt_Coding_Style)
- [Qt Coding Conventions](https://wiki.qt.io/Coding_Conventions)
- [QML Coding Conventions](https://doc.qt.io/qt-6/qml-codingconventions.html)
- [Qt 6.10 QML Tooling](https://doc.qt.io/qt-6.10/qtqml-tooling.html)
