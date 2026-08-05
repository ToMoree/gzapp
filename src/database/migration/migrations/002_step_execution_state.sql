CREATE TABLE active_project_step_states (
    active_project_id      TEXT NOT NULL REFERENCES active_project(id) ON DELETE CASCADE,
    step_id                TEXT NOT NULL,
    status                 TEXT NOT NULL CHECK (status IN ('active', 'completed', 'skipped')),
    has_started            INTEGER NOT NULL CHECK (has_started IN (0, 1)),
    accumulated_elapsed_ms INTEGER NOT NULL DEFAULT 0 CHECK (accumulated_elapsed_ms >= 0),
    active_started_at      INTEGER,
    PRIMARY KEY (active_project_id, step_id),
    CHECK ((status = 'skipped' AND has_started = 0)
        OR (status IN ('active', 'completed') AND has_started = 1)),
    CHECK (has_started = 1 OR accumulated_elapsed_ms = 0),
    CHECK (status = 'active' OR active_started_at IS NULL),
    CHECK (active_started_at IS NULL OR active_started_at >= 0)
) STRICT;

CREATE UNIQUE INDEX idx_active_project_single_active_step
    ON active_project_step_states(active_project_id)
    WHERE status = 'active';

INSERT INTO active_project_step_states(
    active_project_id,
    step_id,
    status,
    has_started,
    accumulated_elapsed_ms,
    active_started_at)
SELECT
    id,
    json_extract(
        pattern_snapshot_json,
        '$.pattern.rounds[' || current_round_index || '].steps[' || current_step_index || '].id'),
    'active',
    1,
    0,
    NULL
FROM active_project;
