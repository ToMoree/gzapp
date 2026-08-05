#pragma once

#include "domain/pattern.h"

#include <QString>

#include <optional>

namespace gz::domain {

enum class SnapshotJsonError
{
    None,
    InvalidJson,
    RootNotObject,
    MissingField,
    InvalidFieldType,
    UnsupportedSchemaVersion,
    InvalidSnapshot,
};

struct SnapshotJsonResult
{
    std::optional<PatternSnapshot> snapshot;
    SnapshotJsonError error = SnapshotJsonError::None;
    QString detail;

    [[nodiscard]] bool isSuccess() const noexcept;
};

class PatternSnapshotJson
{
public:
    [[nodiscard]] static QString serialize(const PatternSnapshot &snapshot);
    [[nodiscard]] static SnapshotJsonResult deserialize(const QString &json);
};

} // namespace gz::domain
