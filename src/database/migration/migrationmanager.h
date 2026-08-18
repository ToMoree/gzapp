#pragma once

#include "database/base/databaseresult.h"

namespace gz::database {

class MigrationManager
{
public:
    static constexpr int kCurrentSchemaVersion = 3;

    [[nodiscard]] DatabaseValueResult<int> currentVersion() const;
    [[nodiscard]] DatabaseWriteResult migrate() const;
};

} // namespace gz::database
