# 数据模型

状态：MVP 核心数据决策与 SQLite 方向已确认，表结构待设计
版本：0.2
更新日期：2026-07-31

## 1. 建模目标

数据模型必须保证：

- Pattern 可以反复使用；
- Project 使用创建时的 Pattern 可执行结构和图片引用快照；
- Pattern 后续编辑不会改变 Active Project 的执行内容；
- 下一步和上一步可以在“圈 → 步骤 → 重复次数”之间准确移动；
- App 被关闭或中断后能够恢复最后一次成功保存的位置；
- 完成或放弃 Project 后只删除该次进度，不删除 Pattern；
- MVP 不依赖账号、网络或云端数据库。

## 2. 核心实体

### 2.1 Pattern

可重复使用的钩织模板。

建议字段：

- `id`：本地唯一标识；
- `name`：用户填写的 Pattern 名称，必填；
- `createdAt`：首次保存时由系统生成；
- `updatedAt`：系统维护的最近修改时间；
- `status`：`draft` 或 `ready`；仅有名称、没有至少一个 Round 和非空 Step 的内容不能保存为 Pattern；
- `rawText`：用户粘贴的原始文字，可为空，但解析失败时必须保留；
- `rounds`：按顺序排列的 Round 集合；
- `imageCards`：按顺序排列的图片参考卡片集合。

### 2.2 Round

Pattern 中按顺序执行的一圈。

建议字段：

- `id`：本地唯一标识；
- `label`：用户看到的圈号或原始圈标题，例如 `R12`；
- `order`：在 Pattern 中的顺序；
- `sourceText`：解析或手动录入的原始圈内容；
- `steps`：按顺序排列的 Step 集合。

### 2.3 Step

Round 内按顺序执行的一项动作描述。

建议字段：

- `id`：本地唯一标识；
- `instruction`：用户看到的原始动作文字；
- `order`：在 Round 中的顺序；
- `repeatTotal`：总重复次数，整数且大于等于 1。

### 2.4 ImageCard

Pattern 的本地图片参考卡片。

建议字段：

- `id`：本地唯一标识；
- `localAssetKey`：App 内部可持续访问的本地资源标识；
- `order`：卡片展示顺序；
- `createdAt`：添加时间；
- `thumbnailMetadata`：用于列表展示的缩略图信息。

MVP 不包含 PDF、远程 URL、OCR 结果或图片语义解析字段。

### 2.5 Project

一次实际钩织制作。MVP 同时最多存在一个 Project；完成或放弃后删除该实体，不保留历史。

建议字段：

- `id`：本地唯一标识；
- `patternId`：来源 Pattern 的标识，仅用于追溯来源；
- `patternSnapshot`：创建 Project 时生成的单个不可变 JSON 文档，包含可执行结构和图片资源引用；
- `currentRoundIndex`：当前 Round 的内部索引；
- `currentStepIndex`：当前 Step 的内部索引；
- `currentRepeat`：当前 Step 正在执行的重复次数，范围为 1 到 `repeatTotal`；
- `createdAt`：Project 开始时间；
- `updatedAt`：最近一次成功保存进度的时间。

Project 的存在即表示它是 Active Project，不额外持久化 `completed` 或 `abandoned` 状态。

## 3. 进度不变量

- 内部索引可以从 0 开始，界面展示的 Round、Step 和 Repeat 从 1 开始；
- 初始位置为 `Round[0]`、`Step[0]`、`currentRepeat = 1`；
- `currentRepeat` 永远不能小于 1 或大于当前 Step 的 `repeatTotal`；
- “下一步”按照重复次数、Step 顺序、Round 顺序依次推进；
- “上一步”是上述顺序的严格逆操作；
- 进度变更与 `updatedAt` 必须在同一个本地持久化事务中完成；
- 删除 Project 必须同时删除其快照和进度，不能留下可被恢复的半状态。

## 4. Pattern 保存不变量

- Pattern 名称不能为空；
- Pattern 必须至少包含一个 Round，且至少一个 Round 中包含一个动作文字非空的 Step，才能首次保存；
- 仅填写名称的编辑内容不能保存为 Pattern；
- 已达到最低保存条件、但尚未通过开始制作校验的内容可以保存为 `draft`；
- 只有通过全部有效性校验的 Pattern 才能标记为 `ready` 并开始 Project。

## 5. 文字解析中间数据

粘贴文字的解析结果先作为编辑预览，不直接覆盖 Pattern：

- `rawInput`：用户本次粘贴的完整原文；
- `detectedRounds`：根据 `R + 圈号` 标记识别的候选 Round；
- `warnings`：未识别圈号、重复圈号、顺序异常等提示；
- `isConfirmed`：用户是否确认并保存结果。

解析器不负责理解针法语义，也不自动决定 Step 的重复次数。

## 6. 图片资源生命周期

- Pattern 和 Project 快照通过稳定的 `localAssetKey` 引用同一份 App 本地图片资源，不为 Project 重复复制图片文件；
- 创建 Project 时，快照固定当时的图片资源引用列表，后续编辑 Pattern 不改变该列表；
- Active Project 仍引用图片资源时，编辑或删除 Pattern 只能解除 Pattern 自身的引用，不得删除底层图片资源；
- 仅当 Pattern 和 Active Project 均不再引用某图片资源时，系统才可以删除底层文件及其缩略图；
- 图片引用更新与资源清理必须避免产生失效引用或误删仍在使用的文件。

## 7. 关系

```text
Pattern 1 ──── N Round 1 ──── N Step
Pattern 1 ──── N ImageCard
Pattern 1 ──── N Project（历史上可有多个，但 MVP 同时只保留一个 Active Project）
Project 1 ──── 1 PatternSnapshot（单个不可变 JSON 文档）
Project 1 ──── 1 Progress（当前 Round、Step、Repeat）
```

## 8. 已确认的数据决策

- DM-001：MVP 的 `patternSnapshot` 使用单个不可变 JSON 文档，不拆分 SnapshotRound 或 SnapshotStep；
- DM-002：不允许保存只有名称而没有 Round 和非空 Step 的 Pattern；
- DM-003：Project 快照保存稳定的图片资源引用，不重复复制图片文件；Active Project 引用的资源必须受到生命周期保护。

## 9. 存储实现待定

- SQLite 表结构、索引和迁移方案；
- JSON 快照的版本字段和未来迁移策略；
- 图片资源引用计数、可达性扫描或其他安全清理机制的具体实现；
- 创建日期使用的本地时区及存储格式。
