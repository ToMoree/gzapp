#pragma once

namespace gz::domain {

struct ProjectProgress
{
    int roundIndex = 0;
    int stepIndex = 0;
    int currentRepeat = 1;

    bool operator==(const ProjectProgress &) const = default;
};

} // namespace gz::domain
