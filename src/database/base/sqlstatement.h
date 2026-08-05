#pragma once

#include <QString>
#include <QVariant>

namespace gz::database {

struct SqlStatement
{
    QString sql;
    QVariantList bindings;
};

} // namespace gz::database
