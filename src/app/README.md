# App

正式应用的启动、依赖装配、QML 类型注册和平台初始化。

- `gz_app` 是 Windows 调试和 Android 交付共用的应用 target；
- 启动时在 App 私有数据目录创建 `gz_app.sqlite` 并顺序执行 schema migration；
- 数据库初始化失败时保留原文件并向 QML 暴露错误，不自动重建数据库；
- `--database-path <path>` 仅供自动化测试和开发诊断覆盖数据库位置。
