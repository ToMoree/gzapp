# 数据模型

状态：草案，待讨论
版本：0.1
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
- `status`：`draft` 或 `ready`；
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
- `patternSnapshot`：创建 Project 时复制的可执行结构和图片引用；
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

## 4. 文字解析中间数据

粘贴文字的解析结果先作为编辑预览，不直接覆盖 Pattern：

- `rawInput`：用户本次粘贴的完整原文；
- `detectedRounds`：根据 `R + 圈号` 标记识别的候选 Round；
- `warnings`：未识别圈号、重复圈号、顺序异常等提示；
- `isConfirmed`：用户是否确认并保存结果。

解析器不负责理解针法语义，也不自动决定 Step 的重复次数。

## 5. 关系

```text
Pattern 1 ──── N Round 1 ──── N Step
Pattern 1 ──── N ImageCard
Pattern 1 ──── N Project（历史上可有多个，但 MVP 同时只保留一个 Active Project）
Project 1 ──── 1 PatternSnapshot
Project 1 ──── 1 Progress（当前 Round、Step、Repeat）
```

## 6. 待确认问题

- `patternSnapshot` 使用嵌套 JSON 文档，还是拆成独立的 SnapshotRound/SnapshotStep 表；推荐 MVP 使用一个不可变快照文档，减少进度更新时的关联复杂度；
- Pattern 草稿是否允许只有名称而完全没有 Round；推荐允许保存草稿，但不可开始 Project；
- 图片卡片是否需要在 Project 快照中复制图片文件，还是复用 Pattern 的本地资源；推荐快照保存稳定资源引用，并在删除 Pattern 前保护 Active Project 所需资源。
