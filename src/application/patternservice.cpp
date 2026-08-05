#include "application/patternservice.h"

#include "database/sp_call/patternrepository.h"
#include "domain/patternvalidator.h"

#include <QDateTime>
#include <QUuid>

namespace gz::application {
namespace {

qint64 currentTime()
{
    return QDateTime::currentMSecsSinceEpoch();
}

QString createId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

} // namespace

PatternService::PatternService(database::PatternRepository& repository,
                               Clock clock,
                               IdGenerator idGenerator)
    : m_repository(repository)
    , m_clock(clock ? std::move(clock) : Clock(currentTime))
    , m_idGenerator(idGenerator ? std::move(idGenerator) : IdGenerator(createId))
{
}

database::DatabaseValueResult<domain::Pattern> PatternService::save(
    domain::Pattern pattern) const
{
    const domain::ValidationResult validation = pattern.status == domain::PatternStatus::Ready
        ? domain::PatternValidator::validateForProject(pattern)
        : domain::PatternValidator::validateForSave(pattern);
    if (!validation.isValid()) {
        return database::DatabaseValueResult<domain::Pattern>::failed(
            database::DatabaseErrorCode::InvalidData,
            validation.issues().first().path);
    }

    const qint64 now = m_clock();
    if (now < 0) {
        return database::DatabaseValueResult<domain::Pattern>::failed(
            database::DatabaseErrorCode::InvalidData,
            QStringLiteral("系统时间无效"));
    }
    if (pattern.id.isEmpty()) {
        pattern.id = m_idGenerator();
        pattern.createdAt = now;
    }
    if (pattern.id.isEmpty() || now < pattern.createdAt) {
        return database::DatabaseValueResult<domain::Pattern>::failed(
            database::DatabaseErrorCode::InvalidData,
            QStringLiteral("Pattern 标识或创建时间无效"));
    }
    pattern.updatedAt = now;

    const auto saved = m_repository.save(pattern);
    if (!saved.success) {
        return database::DatabaseValueResult<domain::Pattern>::failed(saved.error.code,
                                                                      saved.error.message);
    }
    return database::DatabaseValueResult<domain::Pattern>::succeeded(std::move(pattern));
}

database::DatabaseValueResult<domain::Pattern> PatternService::load(
    const QString& patternId) const
{
    return m_repository.load(patternId);
}

database::DatabaseValueResult<QList<domain::Pattern>> PatternService::loadAll() const
{
    return m_repository.loadAll();
}

database::DatabaseWriteResult PatternService::remove(const QString& patternId) const
{
    return m_repository.remove(patternId);
}

domain::ValidationResult PatternService::validateForSave(
    const domain::Pattern &pattern) const
{
    return domain::PatternValidator::validateForSave(pattern);
}

domain::ValidationResult PatternService::validateForProject(
    const domain::Pattern &pattern) const
{
    return domain::PatternValidator::validateForProject(pattern);
}

} // namespace gz::application
