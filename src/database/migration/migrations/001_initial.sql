CREATE TABLE patterns (
    id          TEXT PRIMARY KEY,
    name        TEXT NOT NULL CHECK (trim(name) <> ''),
    status      TEXT NOT NULL CHECK (status IN ('draft', 'ready')),
    raw_text    TEXT,
    created_at  INTEGER NOT NULL,
    updated_at  INTEGER NOT NULL CHECK (updated_at >= created_at)
) STRICT;

CREATE TABLE rounds (
    id           TEXT PRIMARY KEY,
    pattern_id   TEXT NOT NULL REFERENCES patterns(id) ON DELETE CASCADE,
    label        TEXT NOT NULL DEFAULT '',
    sort_order   INTEGER NOT NULL CHECK (sort_order >= 0),
    source_text  TEXT NOT NULL DEFAULT '',
    UNIQUE (pattern_id, sort_order)
) STRICT;

CREATE TABLE steps (
    id            TEXT PRIMARY KEY,
    round_id      TEXT NOT NULL REFERENCES rounds(id) ON DELETE CASCADE,
    instruction   TEXT NOT NULL DEFAULT '',
    sort_order    INTEGER NOT NULL CHECK (sort_order >= 0),
    repeat_total  INTEGER NOT NULL DEFAULT 1 CHECK (repeat_total >= 1),
    UNIQUE (round_id, sort_order)
) STRICT;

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

CREATE TABLE pattern_image_cards (
    id          TEXT PRIMARY KEY,
    pattern_id  TEXT NOT NULL REFERENCES patterns(id) ON DELETE CASCADE,
    asset_key   TEXT NOT NULL REFERENCES image_assets(asset_key) ON DELETE RESTRICT,
    sort_order  INTEGER NOT NULL CHECK (sort_order >= 0),
    created_at  INTEGER NOT NULL,
    UNIQUE (pattern_id, sort_order),
    UNIQUE (pattern_id, asset_key)
) STRICT;

CREATE TABLE active_project (
    singleton_key         INTEGER PRIMARY KEY CHECK (singleton_key = 1),
    id                    TEXT NOT NULL UNIQUE,
    source_pattern_id     TEXT NOT NULL,
    pattern_snapshot_json TEXT NOT NULL CHECK (trim(pattern_snapshot_json) <> ''),
    current_round_index   INTEGER NOT NULL CHECK (current_round_index >= 0),
    current_step_index    INTEGER NOT NULL CHECK (current_step_index >= 0),
    current_repeat        INTEGER NOT NULL CHECK (current_repeat >= 1),
    created_at            INTEGER NOT NULL,
    updated_at            INTEGER NOT NULL CHECK (updated_at >= created_at)
) STRICT;

CREATE TABLE active_project_asset_refs (
    active_project_id  TEXT NOT NULL REFERENCES active_project(id) ON DELETE CASCADE,
    asset_key          TEXT NOT NULL REFERENCES image_assets(asset_key) ON DELETE RESTRICT,
    PRIMARY KEY (active_project_id, asset_key)
) STRICT;

CREATE INDEX idx_patterns_updated_at
    ON patterns(updated_at DESC);

CREATE INDEX idx_pattern_image_cards_asset_key
    ON pattern_image_cards(asset_key);

CREATE INDEX idx_active_project_asset_refs_asset_key
    ON active_project_asset_refs(asset_key);
