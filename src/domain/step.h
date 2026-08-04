#pragma once

#include <QString>

namespace gz::domain {

struct Step
{
    QString id;
    QString instruction;
    int repeatTotal = 1;

    bool operator==(const Step &) const = default;
};

} // namespace gz::domain
