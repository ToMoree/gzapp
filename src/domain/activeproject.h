#pragma once

#include "domain/pattern.h"
#include "domain/projectprogress.h"

#include <QString>
#include <QtTypes>

namespace gz::domain {

class ActiveProject
{
public:
    ActiveProject(QString id,
                  QString sourcePatternId,
                  PatternSnapshot patternSnapshot,
                  ProjectProgress progress,
                  qint64 createdAt,
                  qint64 updatedAt);

    [[nodiscard]] const QString &id() const noexcept;
    [[nodiscard]] const QString &sourcePatternId() const noexcept;
    [[nodiscard]] const PatternSnapshot &patternSnapshot() const noexcept;
    [[nodiscard]] const ProjectProgress &progress() const noexcept;
    [[nodiscard]] qint64 createdAt() const noexcept;
    [[nodiscard]] qint64 updatedAt() const noexcept;

    void updateProgress(const ProjectProgress &progress, qint64 updatedAt) noexcept;

private:
    QString m_id;
    QString m_sourcePatternId;
    PatternSnapshot m_patternSnapshot;
    ProjectProgress m_progress;
    qint64 m_createdAt = 0;
    qint64 m_updatedAt = 0;
};

} // namespace gz::domain
