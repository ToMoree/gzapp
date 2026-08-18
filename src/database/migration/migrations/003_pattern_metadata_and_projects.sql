ALTER TABLE patterns ADD COLUMN hook_size TEXT;

ALTER TABLE patterns ADD COLUMN yarn_name TEXT;

ALTER TABLE patterns ADD COLUMN yarn_colors_json TEXT NOT NULL DEFAULT '[]'
    CHECK (json_valid(yarn_colors_json) AND json_type(yarn_colors_json) = 'array');

ALTER TABLE patterns ADD COLUMN notes TEXT;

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

CREATE TABLE project_asset_refs (
    project_id  TEXT NOT NULL REFERENCES projects(id) ON DELETE CASCADE,
    asset_key   TEXT NOT NULL REFERENCES image_assets(asset_key) ON DELETE RESTRICT,
    PRIMARY KEY (project_id, asset_key)
) STRICT;

CREATE TABLE project_step_states (
    project_id              TEXT NOT NULL REFERENCES projects(id) ON DELETE CASCADE,
    step_id                 TEXT NOT NULL,
    status                  TEXT NOT NULL CHECK (status IN ('active', 'completed', 'skipped')),
    has_started             INTEGER NOT NULL CHECK (has_started IN (0, 1)),
    accumulated_elapsed_ms  INTEGER NOT NULL DEFAULT 0 CHECK (accumulated_elapsed_ms >= 0),
    active_started_at       INTEGER,
    PRIMARY KEY (project_id, step_id),
    CHECK ((status = 'skipped' AND has_started = 0)
        OR (status IN ('active', 'completed') AND has_started = 1)),
    CHECK (has_started = 1 OR accumulated_elapsed_ms = 0),
    CHECK (status = 'active' OR active_started_at IS NULL),
    CHECK (active_started_at IS NULL OR active_started_at >= 0)
) STRICT;

CREATE TABLE completion_summaries (
    id                TEXT PRIMARY KEY,
    pattern_id        TEXT NOT NULL REFERENCES patterns(id) ON DELETE CASCADE,
    completed_at      INTEGER NOT NULL CHECK (completed_at >= 0),
    total_elapsed_ms  INTEGER NOT NULL DEFAULT 0 CHECK (total_elapsed_ms >= 0)
) STRICT;

INSERT INTO projects(
    id,
    source_pattern_id,
    pattern_snapshot_json,
    current_round_index,
    current_step_index,
    current_repeat,
    status,
    created_at,
    updated_at)
SELECT
    id,
    source_pattern_id,
    pattern_snapshot_json,
    current_round_index,
    current_step_index,
    current_repeat,
    'active',
    created_at,
    updated_at
FROM active_project;

INSERT INTO project_asset_refs(project_id, asset_key)
SELECT active_project_id, asset_key
FROM active_project_asset_refs;

INSERT INTO project_step_states(
    project_id,
    step_id,
    status,
    has_started,
    accumulated_elapsed_ms,
    active_started_at)
SELECT
    active_project_id,
    step_id,
    status,
    has_started,
    accumulated_elapsed_ms,
    active_started_at
FROM active_project_step_states;

DROP TABLE active_project_step_states;

DROP TABLE active_project_asset_refs;

DROP TABLE active_project;

CREATE UNIQUE INDEX idx_projects_single_active
    ON projects(status)
    WHERE status = 'active';

CREATE UNIQUE INDEX idx_projects_source_pattern
    ON projects(source_pattern_id);

CREATE INDEX idx_projects_updated_at
    ON projects(updated_at DESC);

CREATE INDEX idx_project_asset_refs_asset_key
    ON project_asset_refs(asset_key);

CREATE UNIQUE INDEX idx_project_single_active_step
    ON project_step_states(project_id)
    WHERE status = 'active';

CREATE INDEX idx_completion_summaries_pattern_completed_at
    ON completion_summaries(pattern_id, completed_at DESC);
