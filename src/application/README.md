# Application

业务用例和服务封装，负责组织领域逻辑并通过 Repository 提交事务：

- `PatternService`：校验、创建标识与时间戳，以及 Pattern 的保存、读取和删除；向编辑
  Model 提供最低保存条件与 Ready 完整条件的校验结果；
- `ProjectService`：创建不可变快照、推进、回退、向后跳步、暂停/恢复计时、完成和放弃；
- `TextPatternParser`：识别 `R1`、`Rnd1`、`R6-R10` 和 `1、` 等圈号标记，范围标记按圈
  展开并生成原顺序候选结构；报告重复、倒序、无效范围、空圈及解析失败，不推断针法、
  重复次数，也不访问数据库；
- Step 跨步骤切换、跳步和计时状态使用 `ActiveProjectRepository::updateExecutionState()` 原子保存；
- `ActiveProjectRepository::updateProgress()` 仅保留给同一 Step 内的 repeat 更新，跨 Step 更新会被拒绝；
- Service 只有在持久化成功后才返回新状态，表现层不得提前切换界面状态。

计时使用注入的 UTC Unix epoch 毫秒时钟。进入后台、锁屏或关闭前调用
`pauseTiming()`，恢复前台后调用 `resumeTiming()`；暂停期间不累计用时。
