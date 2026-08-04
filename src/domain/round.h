#pragma once

#include "domain/step.h"

#include <QList>
#include <QString>

namespace gz::domain {

struct Round
{
    QString id;
    QString label;
    QString sourceText;
    QList<Step> steps;

    bool operator==(const Round &) const = default;
};

} // namespace gz::domain
