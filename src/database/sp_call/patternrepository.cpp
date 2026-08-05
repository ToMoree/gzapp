#include "database/sp_call/patternrepository.h"

#include "database/base/scopeddatabaseconnection.h"
#include "domain/patternvalidator.h"

#include <QHash>
#include <QSqlError>
#include <QSqlQuery>

namespace gz::database {
namespace {

QString statusToString(domain::PatternStatus status)
{
    return status == domain::PatternStatus::Ready ? QStringLiteral("ready")
                                                  : QStringLiteral("draft");
}

bool statusFromString(const QString &text, domain::PatternStatus &status)
{
    if (text == QStringLiteral("draft")) {
        status = domain::PatternStatus::Draft;
        return true;
    }
    if (text == QStringLiteral("ready")) {
        status = domain::PatternStatus::Ready;
        return true;
    }
    return false;
}

DatabaseWriteResult queryFailure(QSqlDatabase &database, const QSqlQuery &query)
{
    database.rollback();
    return DatabaseWriteResult::failed(DatabaseErrorCode::Query, query.lastError().text());
}

bool hasPersistenceIds(const domain::Pattern &pattern)
{
    if (pattern.id.trimmed().isEmpty())
        return false;
    for (const domain::Round &round : pattern.rounds) {
        if (round.id.trimmed().isEmpty())
            return false;
        for (const domain::Step &step : round.steps) {
            if (step.id.trimmed().isEmpty())
                return false;
        }
    }
    for (const domain::ImageCard &imageCard : pattern.imageCards) {
        if (imageCard.id.trimmed().isEmpty())
            return false;
    }
    return true;
}

DatabaseWriteResult writePattern(QSqlDatabase &database, const domain::Pattern &pattern)
{
    QSqlQuery patternQuery(database);
    patternQuery.prepare(QStringLiteral(
            "INSERT INTO patterns(id, name, status, raw_text, created_at, updated_at) "
            "VALUES(?, ?, ?, ?, ?, ?) "
            "ON CONFLICT(id) DO UPDATE SET name = excluded.name, status = excluded.status, "
            "raw_text = excluded.raw_text, updated_at = excluded.updated_at"));
    patternQuery.addBindValue(pattern.id);
    patternQuery.addBindValue(pattern.name);
    patternQuery.addBindValue(statusToString(pattern.status));
    patternQuery.addBindValue(pattern.rawText);
    patternQuery.addBindValue(pattern.createdAt);
    patternQuery.addBindValue(pattern.updatedAt);
    if (!patternQuery.exec())
        return queryFailure(database, patternQuery);

    QSqlQuery deleteRounds(database);
    deleteRounds.prepare(QStringLiteral("DELETE FROM rounds WHERE pattern_id = ?"));
    deleteRounds.addBindValue(pattern.id);
    if (!deleteRounds.exec())
        return queryFailure(database, deleteRounds);

    QSqlQuery deleteCards(database);
    deleteCards.prepare(QStringLiteral("DELETE FROM pattern_image_cards WHERE pattern_id = ?"));
    deleteCards.addBindValue(pattern.id);
    if (!deleteCards.exec())
        return queryFailure(database, deleteCards);

    for (qsizetype roundIndex = 0; roundIndex < pattern.rounds.size(); ++roundIndex) {
        const domain::Round &round = pattern.rounds.at(roundIndex);
        QSqlQuery roundQuery(database);
        roundQuery.prepare(QStringLiteral(
                "INSERT INTO rounds(id, pattern_id, label, sort_order, source_text) "
                "VALUES(?, ?, ?, ?, ?)"));
        roundQuery.addBindValue(round.id);
        roundQuery.addBindValue(pattern.id);
        roundQuery.addBindValue(round.label);
        roundQuery.addBindValue(roundIndex);
        roundQuery.addBindValue(round.sourceText);
        if (!roundQuery.exec())
            return queryFailure(database, roundQuery);

        for (qsizetype stepIndex = 0; stepIndex < round.steps.size(); ++stepIndex) {
            const domain::Step &step = round.steps.at(stepIndex);
            QSqlQuery stepQuery(database);
            stepQuery.prepare(QStringLiteral(
                    "INSERT INTO steps(id, round_id, instruction, sort_order, repeat_total) "
                    "VALUES(?, ?, ?, ?, ?)"));
            stepQuery.addBindValue(step.id);
            stepQuery.addBindValue(round.id);
            stepQuery.addBindValue(step.instruction);
            stepQuery.addBindValue(stepIndex);
            stepQuery.addBindValue(step.repeatTotal);
            if (!stepQuery.exec())
                return queryFailure(database, stepQuery);
        }
    }

    for (qsizetype index = 0; index < pattern.imageCards.size(); ++index) {
        const domain::ImageCard &imageCard = pattern.imageCards.at(index);
        QSqlQuery cardQuery(database);
        cardQuery.prepare(QStringLiteral(
                "INSERT INTO pattern_image_cards("
                "id, pattern_id, asset_key, sort_order, created_at) VALUES(?, ?, ?, ?, ?)"));
        cardQuery.addBindValue(imageCard.id);
        cardQuery.addBindValue(pattern.id);
        cardQuery.addBindValue(imageCard.localAssetKey);
        cardQuery.addBindValue(index);
        cardQuery.addBindValue(imageCard.createdAt);
        if (!cardQuery.exec())
            return queryFailure(database, cardQuery);
    }
    return DatabaseWriteResult::succeeded();
}

DatabaseValueResult<domain::Pattern> loadPattern(QSqlDatabase &database,
                                                 const QString &patternId)
{
    QSqlQuery patternQuery(database);
    patternQuery.prepare(QStringLiteral(
            "SELECT id, name, status, raw_text, created_at, updated_at "
            "FROM patterns WHERE id = ?"));
    patternQuery.addBindValue(patternId);
    if (!patternQuery.exec()) {
        return DatabaseValueResult<domain::Pattern>::failed(DatabaseErrorCode::Query,
                                                            patternQuery.lastError().text());
    }
    if (!patternQuery.next()) {
        return DatabaseValueResult<domain::Pattern>::failed(DatabaseErrorCode::NotFound,
                                                            QStringLiteral("Pattern 不存在"));
    }

    domain::Pattern pattern;
    pattern.id = patternQuery.value(0).toString();
    pattern.name = patternQuery.value(1).toString();
    if (!statusFromString(patternQuery.value(2).toString(), pattern.status)) {
        return DatabaseValueResult<domain::Pattern>::failed(DatabaseErrorCode::InvalidData,
                                                            QStringLiteral("Pattern 状态无效"));
    }
    pattern.rawText = patternQuery.value(3).toString();
    pattern.createdAt = patternQuery.value(4).toLongLong();
    pattern.updatedAt = patternQuery.value(5).toLongLong();

    QHash<QString, qsizetype> roundIndexes;
    QSqlQuery roundQuery(database);
    roundQuery.prepare(QStringLiteral(
            "SELECT id, label, source_text FROM rounds "
            "WHERE pattern_id = ? ORDER BY sort_order"));
    roundQuery.addBindValue(patternId);
    if (!roundQuery.exec()) {
        return DatabaseValueResult<domain::Pattern>::failed(DatabaseErrorCode::Query,
                                                            roundQuery.lastError().text());
    }
    while (roundQuery.next()) {
        domain::Round round;
        round.id = roundQuery.value(0).toString();
        round.label = roundQuery.value(1).toString();
        round.sourceText = roundQuery.value(2).toString();
        roundIndexes.insert(round.id, pattern.rounds.size());
        pattern.rounds.append(std::move(round));
    }

    QSqlQuery stepQuery(database);
    stepQuery.prepare(QStringLiteral(
            "SELECT steps.round_id, steps.id, steps.instruction, steps.repeat_total "
            "FROM steps JOIN rounds ON rounds.id = steps.round_id "
            "WHERE rounds.pattern_id = ? ORDER BY rounds.sort_order, steps.sort_order"));
    stepQuery.addBindValue(patternId);
    if (!stepQuery.exec()) {
        return DatabaseValueResult<domain::Pattern>::failed(DatabaseErrorCode::Query,
                                                            stepQuery.lastError().text());
    }
    while (stepQuery.next()) {
        const QString roundId = stepQuery.value(0).toString();
        if (!roundIndexes.contains(roundId)) {
            return DatabaseValueResult<domain::Pattern>::failed(
                    DatabaseErrorCode::InvalidData, QStringLiteral("Step 引用了未知 Round"));
        }
        pattern.rounds[roundIndexes.value(roundId)].steps.append(
                {stepQuery.value(1).toString(),
                 stepQuery.value(2).toString(),
                 stepQuery.value(3).toInt()});
    }

    QSqlQuery cardQuery(database);
    cardQuery.prepare(QStringLiteral(
            "SELECT id, asset_key, created_at FROM pattern_image_cards "
            "WHERE pattern_id = ? ORDER BY sort_order"));
    cardQuery.addBindValue(patternId);
    if (!cardQuery.exec()) {
        return DatabaseValueResult<domain::Pattern>::failed(DatabaseErrorCode::Query,
                                                            cardQuery.lastError().text());
    }
    while (cardQuery.next()) {
        pattern.imageCards.append({cardQuery.value(0).toString(),
                                   cardQuery.value(1).toString(),
                                   cardQuery.value(2).toLongLong()});
    }
    return DatabaseValueResult<domain::Pattern>::succeeded(std::move(pattern));
}

} // namespace

DatabaseWriteResult PatternRepository::save(const domain::Pattern &pattern) const
{
    const domain::ValidationResult validation = pattern.status == domain::PatternStatus::Ready
            ? domain::PatternValidator::validateForProject(pattern)
            : domain::PatternValidator::validateForSave(pattern);
    if (!validation.isValid() || !hasPersistenceIds(pattern)
        || pattern.createdAt < 0 || pattern.updatedAt < pattern.createdAt) {
        const QString detail = validation.isValid() ? QStringLiteral("持久化标识或时间无效")
                                                    : validation.issues().first().path;
        return DatabaseWriteResult::failed(DatabaseErrorCode::InvalidData, detail);
    }

    ScopedDatabaseConnection connection;
    if (!connection.isOpen()) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::Connection,
                                           connection.errorText());
    }
    if (!connection.database().transaction()) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::Transaction,
                                           connection.database().lastError().text());
    }

    DatabaseWriteResult result = writePattern(connection.database(), pattern);
    if (!result.success)
        return result;
    if (!connection.database().commit()) {
        connection.database().rollback();
        return DatabaseWriteResult::failed(DatabaseErrorCode::Transaction,
                                           connection.database().lastError().text());
    }
    return DatabaseWriteResult::succeeded();
}

DatabaseValueResult<domain::Pattern> PatternRepository::load(const QString &patternId) const
{
    ScopedDatabaseConnection connection;
    if (!connection.isOpen()) {
        return DatabaseValueResult<domain::Pattern>::failed(DatabaseErrorCode::Connection,
                                                            connection.errorText());
    }
    return loadPattern(connection.database(), patternId);
}

DatabaseValueResult<QList<domain::Pattern>> PatternRepository::loadAll() const
{
    ScopedDatabaseConnection connection;
    if (!connection.isOpen()) {
        return DatabaseValueResult<QList<domain::Pattern>>::failed(
                DatabaseErrorCode::Connection, connection.errorText());
    }

    QSqlQuery query(connection.database());
    if (!query.exec(QStringLiteral("SELECT id FROM patterns ORDER BY updated_at DESC"))) {
        return DatabaseValueResult<QList<domain::Pattern>>::failed(DatabaseErrorCode::Query,
                                                                   query.lastError().text());
    }
    QStringList ids;
    while (query.next())
        ids.append(query.value(0).toString());
    query.finish();

    QList<domain::Pattern> patterns;
    patterns.reserve(ids.size());
    for (const QString &id : ids) {
        DatabaseValueResult<domain::Pattern> result = loadPattern(connection.database(), id);
        if (!result.isSuccess()) {
            return DatabaseValueResult<QList<domain::Pattern>>::failed(result.error.code,
                                                                       result.error.message);
        }
        patterns.append(std::move(*result.value));
    }
    return DatabaseValueResult<QList<domain::Pattern>>::succeeded(std::move(patterns));
}

DatabaseWriteResult PatternRepository::remove(const QString &patternId) const
{
    ScopedDatabaseConnection connection;
    if (!connection.isOpen()) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::Connection,
                                           connection.errorText());
    }

    QSqlQuery query(connection.database());
    query.prepare(QStringLiteral("DELETE FROM patterns WHERE id = ?"));
    query.addBindValue(patternId);
    if (!query.exec())
        return DatabaseWriteResult::failed(DatabaseErrorCode::Query, query.lastError().text());
    if (query.numRowsAffected() != 1) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::NotFound,
                                           QStringLiteral("Pattern 不存在"));
    }
    return DatabaseWriteResult::succeeded();
}

} // namespace gz::database
