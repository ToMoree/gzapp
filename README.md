# gzapp

钩针项目，使用 Qt 6.10.3、QML、C++20、SQLite、CMake 和 Ninja。

## 在 Qt Creator 中运行数据库示例

1. 在 Qt Creator 中打开仓库根目录的 `CMakeLists.txt`。
2. 选择 Qt 6.10.3 MSVC 2022 64-bit Kit。
3. 配置工程并构建 `db_example` 目标。
4. 将 `db_example` 设为运行目标后直接运行。

根工程默认构建数据库示例。若暂时不需要示例，可在 CMake 配置中设置
`GZAPP_BUILD_DB_EXAMPLE=OFF`。

桌面调试产物放在仓库根目录的 `bin/<平台>/<构建类型>/`：

- Windows MSVC x64：`bin/windows-msvc-x64/debug/` 或 `release/`；
- Android 保持 Qt 的默认构建目录布局，使应用库、部署描述和 APK staging 文件保持在
  对应 Kit 的 `build/.../src/app/` 下，供 Qt Creator 和 `androiddeployqt` 直接使用。

`db_example.sqlite` 与 `db_example.exe` 位于同一目录，运行后可以直接用 SQLite
查看工具打开。再次运行测试前需要先关闭占用该数据库的工具。

命令行也可以在 “x64 Native Tools Command Prompt for VS 2022” 中从根目录构建：

```bat
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=D:\software\Qt\Qt6\Qt6.10.3\6.10.3\msvc2022_64
cmake --build build
ctest --test-dir build --output-on-failure
```
