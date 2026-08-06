# App

正式应用的启动、依赖装配、QML 类型注册和平台初始化。

- `gz_app` 是 Windows 调试和 Android 交付共用的应用 target；
- 启动时在 App 私有数据目录创建 `gz_app.sqlite` 并顺序执行 schema migration；
- `AppController` 是组合根，按 Repository → Service → Model → ViewModel 的顺序装配依赖，
  并向 QML 暴露四个长生命周期 ViewModel；
- 启动时加载首页和 Active Project；存在进行中的 Project 时恢复计时并进入制作页；
- App 进入后台、锁屏或关闭时暂停当前 Step 计时，回到前台后继续累计；
- 数据库初始化失败时保留原文件并向 QML 暴露错误，不自动重建数据库；
- `--database-path <path>` 仅供自动化测试和开发诊断覆盖数据库位置。
