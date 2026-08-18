# 数据模型

状态：schema v3 多 Project、主题元数据与完成摘要已实现
版本：0.9
更新日期：2026-08-18

## 1. 建模目标

数据模型必须保证：

- Pattern 可以反复使用；
- Project 使用创建时的 Pattern 可执行结构和图片引用快照；
- Pattern 后续编辑不会改变 Active Project 的执行内容；
- 下一步可以在“圈 → 步骤 → 重复次数”之间准确移动，已完成步骤可以被明确重新开始；
- App 被关闭或中断后能够恢复最后一次成功保存的位置；
- Step 用时可以跨多次开始累计，且后台、锁屏和关闭期间不计时；
- 从任意当前 Step 跳到后续 Step 时可以区分已执行、active、跳过和从未触达的 Step；
- 可保存多个未完成 Project，但任一时刻最多一个 active；
- 完成 Project 后写入摘要并删除可恢复进度；放弃只删除进度；两者都不删除 Pattern；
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
- `imageCards`：按顺序排列的图片参考卡片集合；
- `hookSize`：选填钩针说明；
- `yarnName`：选填线名；
- `yarnColors`：选填颜色字符串列表，保持用户顺序；
- `notes`：选填备注。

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

一次实际钩织制作。系统可以保存多个未完成 Project；任一时刻最多一个为 `active`，其余为 `paused`。

建议字段：

- `id`：本地唯一标识；
- `patternId`：来源 Pattern 的标识，仅用于追溯来源；
- `patternSnapshot`：创建 Project 时生成的单个不可变 JSON 文档，包含可执行结构和图片资源引用；
- `currentRoundIndex`：当前 Round 的内部索引；
- `currentStepIndex`：当前 Step 的内部索引；
- `currentRepeat`：当前 Step 正在执行的重复次数，范围为 1 到 `repeatTotal`；
- `createdAt`：Project 开始时间；
- `updatedAt`：最近一次成功保存进度的时间；
- `status`：`active` 或 `paused`。

Step 状态和累计用时不写入不可变 `patternSnapshot`，而是作为 Active Project 的可变执行状态单独保存。

Project 只保存未完成状态；完成或放弃后删除。完成会额外写入 CompletionSummary，放弃不会。

Active Project 创建后不允许更换或重新载入 Pattern。`patternId` 只记录来源，不参与运行时内容读取。

### 2.6 CompletionSummary

完成 Project 后保存的最小只读摘要：

- id：本地唯一标识；
- patternId：所属 Pattern，删除 Pattern 时级联删除；
- completedAt：完成时间，UTC Unix epoch 毫秒；
- totalElapsedMs：全部已开始 Step 的累计用时之和。

摘要不保存 Pattern 快照、逐步状态、图片副本或放弃记录。

## 3. 进度不变量

- 内部索引可以从 0 开始，界面展示的 Round、Step 和 Repeat 从 1 开始；
- 初始位置为 `Round[0]`、`Step[0]`、`currentRepeat = 1`；
- `currentRepeat` 永远不能小于 1 或大于当前 Step 的 `repeatTotal`；
- “下一步”按照重复次数、Step 顺序、Round 顺序依次推进；
- 重新开始某个已完成 Step 时，保留其之前的状态，删除目标及之后的 Step 状态，再以目标 Step 的第 1 次 Repeat 和 0 用时建立唯一 active 状态；
- 每个未完成 Project 内最多一个 Step 为 active 执行状态，且必须与该 Project 当前 Step 一致；
- 全部 Project 中最多一个状态为 `active`；paused Project 的 Step 不得存在运行中的 `activeStartedAt`；
- Step 重新成为 active 时保留原累计用时，并从该值继续累加；
- 当前 Step 显式跳到后续 Step 时，中间 Step 记录为 `skipped`，但不产生虚假用时；
- App 进入后台、锁屏或关闭时，active Step 保持 active 状态，但运行中的计时区间结束；恢复前台后开启新的计时区间；
- 进度变更与 `updatedAt` 必须在同一个本地持久化事务中完成；
- 删除 Project 必须同时删除其快照和进度，不能留下可被恢复的半状态。

## 4. Pattern 保存不变量

- Pattern 名称不能为空；
- Pattern 必须至少包含一个 Round，且至少一个 Round 中包含一个动作文字非空的 Step，才能首次保存；
- 仅填写名称的编辑内容不能保存为 Pattern；
- 已达到最低保存条件、但尚未通过开始制作校验的内容可以保存为 `draft`；
- 只有通过全部有效性校验的 Pattern 才能标记为 `ready` 并开始 Project。

## 5. 文字解析中间数据

粘贴文字的解析结果先作为编辑草稿，不直接保存 Pattern：

- `rawInput`：用户本次粘贴的完整原文；
- `detectedRounds`：根据 `R + 圈号` 标记识别的候选 Round；
- `warnings`：未识别圈号、重复圈号、顺序异常等提示；
- `formatIssues`：用于决定编辑器中哪些 Step 默认展开的格式问题集合。

解析器不负责理解针法语义，也不自动决定 Step 的重复次数。

## 6. 图片资源生命周期

- Pattern 和 Project 快照通过稳定的 `localAssetKey` 引用同一份 App 本地图片资源，不为 Project 重复复制图片文件；
- 创建 Project 时，快照固定当时的图片资源引用列表，后续编辑 Pattern 不改变该列表；
- Active Project 仍引用图片资源时，编辑或删除 Pattern 只能解除 Pattern 自身的引用，不得删除底层图片资源；
- 仅当 Pattern 和 Active Project 均不再引用某图片资源时，系统才可以删除底层文件及其缩略图；
- 图片引用更新与资源清理必须避免产生失效引用或误删仍在使用的文件。

## 7. SQLite 物理表设计

当前已实现 schema version 3。v1、v2、v3 均保留为只增不改的迁移；所有业务标识使用由 C++ 生成的不透明 UUID 文本，时间使用 UTC Unix epoch 毫秒并保存为 SQLite `INTEGER`。表使用 SQLite `STRICT` 模式。

### 7.1 `patterns`

保存 Pattern 元信息，不保存 Project 进度。

```sql
CREATE TABLE patterns (
    id          TEXT PRIMARY KEY,
    name        TEXT NOT NULL CHECK (trim(name) <> ''),
    status      TEXT NOT NULL CHECK (status IN ('draft', 'ready')),
    raw_text    TEXT,
    hook_size   TEXT,
    yarn_name   TEXT,
    yarn_colors_json TEXT NOT NULL DEFAULT '[]',
    notes       TEXT,
    created_at  INTEGER NOT NULL,
    updated_at  INTEGER NOT NULL CHECK (updated_at >= created_at)
) STRICT;
```

### 7.2 `rounds`

```sql
CREATE TABLE rounds (
    id           TEXT PRIMARY KEY,
    pattern_id   TEXT NOT NULL REFERENCES patterns(id) ON DELETE CASCADE,
    label        TEXT NOT NULL DEFAULT '',
    sort_order   INTEGER NOT NULL CHECK (sort_order >= 0),
    source_text  TEXT NOT NULL DEFAULT '',
    UNIQUE (pattern_id, sort_order)
) STRICT;
```

### 7.3 `steps`

```sql
CREATE TABLE steps (
    id            TEXT PRIMARY KEY,
    round_id      TEXT NOT NULL REFERENCES rounds(id) ON DELETE CASCADE,
    instruction   TEXT NOT NULL DEFAULT '',
    sort_order    INTEGER NOT NULL CHECK (sort_order >= 0),
    repeat_total  INTEGER NOT NULL DEFAULT 1 CHECK (repeat_total >= 1),
    UNIQUE (round_id, sort_order)
) STRICT;
```

`draft` 可以包含尚未填写的 Round 标题或 Step；数据库保留这些占位内容。应用层仍必须保证整个 Pattern 至少存在一个动作文字非空的 Step 才能保存，并在标记为 `ready` 前验证所有可执行 Round 和 Step。

### 7.4 `image_assets`

保存 App 私有目录中图片文件的稳定资源记录。路径必须是相对于受控资源根目录的相对路径，不能保存外部选择器返回的临时 URI。

```sql
CREATE TABLE image_assets (
    asset_key                TEXT PRIMARY KEY,
    relative_path            TEXT NOT NULL UNIQUE,
    thumbnail_relative_path  TEXT,
    mime_type                TEXT NOT NULL,
    byte_size                INTEGER NOT NULL CHECK (byte_size >= 0),
    width                     INTEGER NOT NULL CHECK (width > 0),
    height                    INTEGER NOT NULL CHECK (height > 0),
    created_at                INTEGER NOT NULL
) STRICT;
```

### 7.5 `pattern_image_cards`

Pattern 与图片资源的有序关联。删除 Pattern 时只级联删除卡片关联，不直接删除底层图片文件。

```sql
CREATE TABLE pattern_image_cards (
    id          TEXT PRIMARY KEY,
    pattern_id  TEXT NOT NULL REFERENCES patterns(id) ON DELETE CASCADE,
    asset_key   TEXT NOT NULL REFERENCES image_assets(asset_key) ON DELETE RESTRICT,
    sort_order  INTEGER NOT NULL CHECK (sort_order >= 0),
    created_at  INTEGER NOT NULL,
    UNIQUE (pattern_id, sort_order),
    UNIQUE (pattern_id, asset_key)
) STRICT;
```

### 7.6 `projects`

保存多个未完成 Project。`source_pattern_id` 故意不设外键：Project 完全依赖不可变快照运行；应用层禁止删除仍有未完成 Project 的 Pattern。部分唯一索引保证任一时刻最多一个 active Project，来源唯一索引保证同一 Pattern 最多一个未完成 Project。

```sql
CREATE TABLE projects (
    id                    TEXT PRIMARY KEY,
    source_pattern_id     TEXT NOT NULL,
    pattern_snapshot_json TEXT NOT NULL CHECK (trim(pattern_snapshot_json) <> ''),
    current_round_index   INTEGER NOT NULL CHECK (current_round_index >= 0),
    current_step_index    INTEGER NOT NULL CHECK (current_step_index >= 0),
    current_repeat        INTEGER NOT NULL CHECK (current_repeat >= 1),
    status                TEXT NOT NULL CHECK (status IN ('active', 'paused')),
    created_at            INTEGER NOT NULL,
    updated_at            INTEGER NOT NULL CHECK (updated_at >= created_at)
) STRICT;
```

数据库只能约束索引非负；当前位置是否落在快照范围内，由 C++ 领域校验器在读取和写入时验证。

```sql
CREATE UNIQUE INDEX idx_projects_single_active
    ON projects(status) WHERE status = 'active';

CREATE UNIQUE INDEX idx_projects_source_pattern
    ON projects(source_pattern_id);
```

### 7.7 `project_asset_refs`

该表是 Project 图片资源的生命周期保护索引。其资源集合必须与 `pattern_snapshot_json` 中的 `assetKey` 集合一致，并在创建 Project 的同一事务中写入。

```sql
CREATE TABLE project_asset_refs (
    project_id         TEXT NOT NULL REFERENCES projects(id) ON DELETE CASCADE,
    asset_key          TEXT NOT NULL REFERENCES image_assets(asset_key) ON DELETE RESTRICT,
    PRIMARY KEY (project_id, asset_key)
) STRICT;
```

### 7.8 `project_step_states`

只保存已经 active、已经完成或被明确跳过的 Step；从未触达的普通 Step 不创建记录。`step_id` 来自不可变 Project 快照。

```sql
CREATE TABLE project_step_states (
    project_id             TEXT NOT NULL REFERENCES projects(id) ON DELETE CASCADE,
    step_id                TEXT NOT NULL,
    status                 TEXT NOT NULL CHECK (status IN ('active', 'completed', 'skipped')),
    has_started            INTEGER NOT NULL CHECK (has_started IN (0, 1)),
    accumulated_elapsed_ms INTEGER NOT NULL DEFAULT 0 CHECK (accumulated_elapsed_ms >= 0),
    active_started_at      INTEGER,
    PRIMARY KEY (project_id, step_id),
    CHECK ((status = 'skipped' AND has_started = 0)
        OR (status IN ('active', 'completed') AND has_started = 1)),
    CHECK (has_started = 1 OR accumulated_elapsed_ms = 0),
    CHECK (status = 'active' OR active_started_at IS NULL),
    CHECK (active_started_at IS NULL OR active_started_at >= 0)
) STRICT;

CREATE UNIQUE INDEX idx_project_single_active_step
    ON project_step_states(project_id)
    WHERE status = 'active';
```

- `accumulated_elapsed_ms` 保存已经结束的全部前台计时间隔之和；
- `active_started_at` 仅在 App 位于前台且该 Step 正在计时时保存本次开始时间；进入后台、锁屏或关闭时先把本次间隔累加，再置为 `NULL`；
- active Step 在后台仍保持 `status = 'active'`，但 `active_started_at = NULL`，因此后台时间不计入；
- 回到前台时为同一 active Step 写入新的 `active_started_at`，不清空累计值；
- `has_started = 0` 的 skipped Step 不显示计时信息。

### 7.9 `completion_summaries`

```sql
CREATE TABLE completion_summaries (
    id                TEXT PRIMARY KEY,
    pattern_id        TEXT NOT NULL REFERENCES patterns(id) ON DELETE CASCADE,
    completed_at      INTEGER NOT NULL CHECK (completed_at >= 0),
    total_elapsed_ms  INTEGER NOT NULL DEFAULT 0 CHECK (total_elapsed_ms >= 0)
) STRICT;
```

## 8. 索引

主键、`UNIQUE` 约束已覆盖按父实体和顺序查找的主要路径。额外创建：

```sql
CREATE INDEX idx_patterns_updated_at
    ON patterns(updated_at DESC);

CREATE INDEX idx_pattern_image_cards_asset_key
    ON pattern_image_cards(asset_key);

CREATE INDEX idx_project_asset_refs_asset_key
    ON project_asset_refs(asset_key);

CREATE INDEX idx_projects_updated_at
    ON projects(updated_at DESC);

CREATE INDEX idx_completion_summaries_pattern_completed_at
    ON completion_summaries(pattern_id, completed_at DESC);
```

图片卡片和 Project 资源引用索引用于快速判断图片资源是否仍被使用；其余索引支持主页排序和历史查询。

## 9. Project 快照格式

`pattern_snapshot_json` 至少包含：

```json
{
  "schemaVersion": 1,
  "pattern": {
    "id": "source-pattern-id",
    "name": "Pattern name",
    "rounds": [
      {
        "id": "round-id",
        "label": "R1",
        "steps": [
          {
            "id": "step-id",
            "instruction": "原始动作文字",
            "repeatTotal": 1
          }
        ]
      }
    ],
    "imageCards": [
      {
        "id": "card-id",
        "assetKey": "asset-key"
      }
    ]
  }
}
```

- 数组顺序就是执行或展示顺序，快照内不重复保存 `sort_order`；
- 快照创建后不可更新；只有 `projects` 的状态、进度和 `updated_at` 可以变化；
- App 必须拒绝无法识别的 `schemaVersion`，不得猜测或重置进度；
- 快照升级使用显式迁移器，并保留迁移前数据直到新数据完整验证成功。

## 10. 事务边界

- 保存 Pattern：`patterns`、`rounds`、`steps` 和 `pattern_image_cards` 在同一事务中写入；应用层在提交前验证最低保存条件和 `ready` 条件；
- 创建 Project：原子暂停原 active Project，并插入 `projects`、初始 active Step 状态和全部 `project_asset_refs`；
- 推进或重新开始：当前位置、相关 Step 状态、累计用时和 `updated_at` 在同一事务中更新；
- 向后跳步：停止原 Step 计时、标记中间 Step 为 skipped、启动目标 Step、更新当前位置和 `updated_at`，必须在同一事务中完成；
- 进入后台、锁屏或关闭：结束当前前台计时间隔并更新累计用时；恢复前台时为同一 active Step 开启新计时间隔；
- 完成：写入 `completion_summaries` 后删除 `projects`，两步处于同一事务；放弃只删除 Project；
- 删除 Pattern：存在未完成 Project 时应用层拒绝；否则级联删除结构、卡片关联和完成摘要；
- 图片回收：仅选择两张引用表均未引用的 `image_assets`。先尝试删除底层文件，文件已删除或原本不存在后，再删除资源记录；失败时保留记录供下次重试；
- 图片导入：先写入临时文件，完成解码和元数据校验后移动到受控路径，再在事务中创建资源和卡片关联；失败时清理临时文件。

## 11. 数据库初始化与迁移

- 每个 SQLite 连接建立后立即执行 `PRAGMA foreign_keys = ON`；
- 使用 `PRAGMA user_version` 保存数据库 schema 版本，当前版本为 `3`；
- v1 → v2 迁移新增 `active_project_step_states`，并为已有 Active Project 创建与当前位置一致、暂停计时的初始 active Step 状态；
- v2 → v3 迁移新增 Pattern 主题字段，将旧单行 Project 及其 Step/资源引用完整迁移到多 Project 表，并新增完成摘要；
- 迁移必须按版本逐级执行，并置于显式事务中；
- 迁移失败时回滚并停止业务写入，不得自动删除或重建用户数据库；
- SQL 迁移脚本作为应用资源随版本管理，已发布迁移不得原地修改；
- 数据库打开后执行最小完整性检查，包括 schema 版本、单 active Project 约束和 Project 进度范围校验。

## 12. 关系

```text
Pattern 1 ──── N Round 1 ──── N Step
Pattern 1 ──── N PatternImageCard N ──── 1 ImageAsset
Project 1 ──── 1 PatternSnapshot（不可变 JSON）
Project 1 ──── N ProjectAssetRef N ──── 1 ImageAsset
Project 1 ──── N ProjectStepState
Pattern 1 ──── N CompletionSummary
```

Pattern 与 Project 只有逻辑上的来源关系，不设数据库外键。

## 13. 已确认的数据决策

- DM-001：MVP 的 `patternSnapshot` 使用单个不可变 JSON 文档，不拆分 SnapshotRound 或 SnapshotStep；
- DM-002：不允许保存只有名称而没有 Round 和非空 Step 的 Pattern；
- DM-003：Project 快照保存稳定的图片资源引用，不重复复制图片文件；Active Project 引用的资源必须受到生命周期保护；
- DM-004：Active Project 不允许更换或重新载入 Pattern；
- DM-005：Pattern 结构使用规范化关系表，Active Project 使用单行进度加不可变 JSON 快照；
- DM-006：使用 `project_asset_refs` 保护快照引用的图片资源；
- DM-007：时间统一保存为 UTC Unix epoch 毫秒，数据库版本使用 `PRAGMA user_version`。
- DM-008：Step 计时和跳步状态作为 Project 的可变状态单独保存在 `project_step_states`，不修改不可变 Pattern 快照。
- DM-009：后台、锁屏和关闭期间暂停 Step 计时，恢复前台后从累计用时继续。

## 14. schema v3 已实现迁移

schema v3 已按只增不改原则实现：

1. patterns 增加 hook_size、yarn_name、yarn_colors_json 和 notes；
2. 将单行 active_project 迁移为 projects，多行保存并通过 partial unique index 保证最多一个 status = active；
3. project_asset_refs 和 project_step_states 使用 project_id 关联新表；
4. completion_summaries 关联 patterns，并在 Pattern 删除时级联删除；
5. 旧 active_project 数据迁移为一条 active Project，快照、位置、Step 用时和资源引用必须保持一致；
6. 任一步失败都回滚，不修改 v1/v2 迁移，也不重建用户数据库。

偏好和本地模拟身份使用 QSettings，不进入业务数据库。

## 15. 存储实现待定

- 数据库备份和损坏恢复策略；
- 图片资源定期回收的触发时机；
- 单元测试使用内存数据库还是临时文件数据库；
- 用户主动导出数据时的格式和隐私规则。
