# database/base QML Example

这是一个独立的 CMake + Qt Quick 演示工程，不属于正式 App 发布目标。它使用独立 SQLite
文件验证 `database/base` 中的连接池、查询构造器、增删改查、条件表达式、事务和多线程访问。

它既可以由仓库根目录的 CMake 工程构建，也可以继续作为独立 CMake 工程构建。

## Qt Creator

在 Qt Creator 中打开仓库根目录的 `CMakeLists.txt`，选择 Qt 6.10.3 MSVC 2022 64-bit
Kit，然后构建并运行 `db_example` 目标。程序启动后会显示 QML 测试界面。
正常启动时不会自动修改数据库，只有当前应执行的一步可点击。每步完成后，可以在 SQLite
工具中核对界面列出的预期结果，再继续下一步。界面仍保留“全部测试”按钮，可一次执行全部步骤。

分步顺序为：初始化数据库、插入数据、查询与 JOIN、更新数据、事务提交、事务回滚、删除数据和多线程写入。

MSVC x64 Debug 构建的可执行文件和数据库位于：

```text
bin/windows-msvc-x64/debug/db_example.exe
bin/windows-msvc-x64/debug/db_example.sqlite
```

界面和控制台日志也会显示数据库完整路径。数据库在执行第 1 步或“全部测试”开始时重建，
但程序退出后保留，可以使用 DB Browser for SQLite 或 SQLiteStudio 查看。如果查看工具锁定了数据库，
执行第 1 步前需要先关闭其数据库连接。

## Windows 构建

最简单的方式是在普通命令提示符中执行：

```bat
src\examples\db_example\build_and_run.bat --build-only
```

运行 QML 界面：

```bat
src\examples\db_example\build_and_run.bat
```

运行无界面自检：

```bat
src\examples\db_example\build_and_run.bat --headless
```

运行离屏 QML 加载检查：

```bat
src\examples\db_example\build_and_run.bat --qml-smoke
```

`--headless` 和 `--qml-smoke` 会自动执行全部步骤；普通 QML 界面由用户选择分步或全部执行。
示例只重建 `bin` 平台目录中的示例数据库，不接触用户数据。
CMake 自动测试使用独立的 `db_example_headless_test.sqlite` 和
`db_example_qml_smoke_test.sqlite`，不会覆盖界面使用的 `db_example.sqlite`。
