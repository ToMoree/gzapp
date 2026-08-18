#include "database/sp_call/patternrepository.h"

#include "database/base/deleter.h"
#include "database/base/inserter.h"
#include "database/base/query.h"
#include "database/base/transactioncontext.h"
#include "domain/patternvalidator.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>


namespace gz::database {
namespace {

QString statusToString(domain::PatternStatus status)
{
    return status == domain::PatternStatus::Ready ? QStringLiteral("ready")
                                                  : QStringLiteral("draft");
}

bool statusFromString(const QString& text, domain::PatternStatus& status)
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

bool hasPersistenceIds(const domain::Pattern& pattern)
{
    if (pattern.id.trimmed().isEmpty()) {
        return false;
    }
    for (const domain::Round& round : pattern.rounds) {
        if (round.id.trimmed().isEmpty()) {
            return false;
        }
        for (const domain::Step& step : round.steps) {
            if (step.id.trimmed().isEmpty()) {
                return false;
            }
        }
    }
    for (const domain::ImageCard& imageCard : pattern.imageCards) {
        if (imageCard.id.trimmed().isEmpty()) {
            return false;
        }
    }
    return true;
}

QString yarnColorsToJson(const QStringList &colors)
{
    QJsonArray values;
    for (const QString &color : colors)
        values.append(color);
    return QString::fromUtf8(QJsonDocument(values).toJson(QJsonDocument::Compact));
}

bool yarnColorsFromJson(const QString &json, QStringList &colors)
{
    const QJsonDocument document = QJsonDocument::fromJson(json.toUtf8());
    if (!document.isArray())
        return false;
    for (const QJsonValue &value : document.array()) {
        if (!value.isString())
            return false;
        colors.append(value.toString());
    }
    return true;
}

DatabaseWriteResult queryFailure(const Query& query)
{
    return DatabaseWriteResult::failed(query.error().code, query.error().message);
}

DatabaseWriteResult writePattern(TransactionContext& transaction,
                                 const domain::Pattern& pattern)
{
    Query patternQuery(transaction, QStringLiteral("patterns"), QStringLiteral("id"));
    const auto upserted = patternQuery.execute({QStringLiteral(
        "INSERT INTO patterns(id, name, status, raw_text, hook_size, yarn_name, "
        "yarn_colors_json, notes, created_at, updated_at) "
        "VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?) "
        "ON CONFLICT(id) DO UPDATE SET name = excluded.name, status = excluded.status, "
        "raw_text = excluded.raw_text, hook_size = excluded.hook_size, "
        "yarn_name = excluded.yarn_name, yarn_colors_json = excluded.yarn_colors_json, "
        "notes = excluded.notes, updated_at = excluded.updated_at"),
        {pattern.id, pattern.name, statusToString(pattern.status), pattern.rawText,
         pattern.hookSize, pattern.yarnName, yarnColorsToJson(pattern.yarnColors),
         pattern.notes, pattern.createdAt, pattern.updatedAt}});
    if (!upserted.success) {
        return DatabaseWriteResult::failed(upserted.error.code, upserted.error.message);
    }

    Query roundQuery(transaction, QStringLiteral("rounds"), QStringLiteral("id"));
    (void)roundQuery.delete_(OP::EQ(QStringLiteral("pattern_id"), pattern.id)).perform();
    if (roundQuery.hasError()) {
        return queryFailure(roundQuery);
    }

    Query cardQuery(transaction, QStringLiteral("pattern_image_cards"), QStringLiteral("id"));
    (void)cardQuery.delete_(OP::EQ(QStringLiteral("pattern_id"), pattern.id)).perform();
    if (cardQuery.hasError()) {
        return queryFailure(cardQuery);
    }

    Query stepQuery(transaction, QStringLiteral("steps"), QStringLiteral("id"));
    for (qsizetype roundIndex = 0; roundIndex < pattern.rounds.size(); ++roundIndex) {
        const domain::Round& round = pattern.rounds.at(roundIndex);
        const auto roundKeys = std::move(roundQuery.insert({
            QStringLiteral("id"), QStringLiteral("pattern_id"), QStringLiteral("label"),
            QStringLiteral("sort_order"), QStringLiteral("source_text")}))
                                   .values({round.id, pattern.id, round.label,
                                            roundIndex, round.sourceText})
                                   .perform();
        if (roundQuery.hasError() || roundKeys.size() != 1) {
            return queryFailure(roundQuery);
        }

        for (qsizetype stepIndex = 0; stepIndex < round.steps.size(); ++stepIndex) {
            const domain::Step& step = round.steps.at(stepIndex);
            const auto stepKeys = std::move(stepQuery.insert({
                QStringLiteral("id"), QStringLiteral("round_id"),
                QStringLiteral("instruction"), QStringLiteral("sort_order"),
                QStringLiteral("repeat_total")}))
                                      .values({step.id, round.id, step.instruction,
                                               stepIndex, step.repeatTotal})
                                      .perform();
            if (stepQuery.hasError() || stepKeys.size() != 1) {
                return queryFailure(stepQuery);
            }
        }
    }

    for (qsizetype index = 0; index < pattern.imageCards.size(); ++index) {
        const domain::ImageCard& imageCard = pattern.imageCards.at(index);
        const auto cardKeys = std::move(cardQuery.insert({
            QStringLiteral("id"), QStringLiteral("pattern_id"),
            QStringLiteral("asset_key"), QStringLiteral("sort_order"),
            QStringLiteral("created_at")}))
                                  .values({imageCard.id, pattern.id, imageCard.localAssetKey,
                                           index, imageCard.createdAt})
                                  .perform();
        if (cardQuery.hasError() || cardKeys.size() != 1) {
            return queryFailure(cardQuery);
        }
    }
    return DatabaseWriteResult::succeeded(upserted.rowsAffected);
}

DatabaseValueResult<domain::Pattern> loadPattern(Query& query, const QString& patternId)
{
    const auto patternResult = query.execute({QStringLiteral(
        "SELECT id, name, status, raw_text, hook_size, yarn_name, yarn_colors_json, notes, "
        "created_at, updated_at FROM patterns WHERE id = ?"), {patternId}});
    if (!patternResult.success) {
        return DatabaseValueResult<domain::Pattern>::failed(patternResult.error.code,
                                                            patternResult.error.message);
    }
    if (patternResult.rows.isEmpty()) {
        return DatabaseValueResult<domain::Pattern>::failed(DatabaseErrorCode::NotFound,
                                                            QStringLiteral("Pattern 不存在"));
    }

    const QVariantMap& patternRow = patternResult.rows.first();
    domain::Pattern pattern;
    pattern.id = patternRow.value(QStringLiteral("id")).toString();
    pattern.name = patternRow.value(QStringLiteral("name")).toString();
    if (!statusFromString(patternRow.value(QStringLiteral("status")).toString(),
                          pattern.status)) {
        return DatabaseValueResult<domain::Pattern>::failed(DatabaseErrorCode::InvalidData,
                                                            QStringLiteral("Pattern 状态无效"));
    }
    pattern.rawText = patternRow.value(QStringLiteral("raw_text")).toString();
    pattern.hookSize = patternRow.value(QStringLiteral("hook_size")).toString();
    pattern.yarnName = patternRow.value(QStringLiteral("yarn_name")).toString();
    if (!yarnColorsFromJson(
            patternRow.value(QStringLiteral("yarn_colors_json")).toString(),
            pattern.yarnColors)) {
        return DatabaseValueResult<domain::Pattern>::failed(
            DatabaseErrorCode::InvalidData, QStringLiteral("线色数据无效"));
    }
    pattern.notes = patternRow.value(QStringLiteral("notes")).toString();
    pattern.createdAt = patternRow.value(QStringLiteral("created_at")).toLongLong();
    pattern.updatedAt = patternRow.value(QStringLiteral("updated_at")).toLongLong();

    const auto rounds = query.execute({QStringLiteral(
        "SELECT id, label, source_text FROM rounds "
        "WHERE pattern_id = ? ORDER BY sort_order"), {patternId}});
    if (!rounds.success) {
        return DatabaseValueResult<domain::Pattern>::failed(rounds.error.code,
                                                            rounds.error.message);
    }
    QHash<QString, qsizetype> roundIndexes;
    for (const QVariantMap& row : rounds.rows) {
        domain::Round round;
        round.id = row.value(QStringLiteral("id")).toString();
        round.label = row.value(QStringLiteral("label")).toString();
        round.sourceText = row.value(QStringLiteral("source_text")).toString();
        roundIndexes.insert(round.id, pattern.rounds.size());
        pattern.rounds.append(std::move(round));
    }

    const auto steps = query.execute({QStringLiteral(
        "SELECT steps.round_id, steps.id, steps.instruction, steps.repeat_total "
        "FROM steps JOIN rounds ON rounds.id = steps.round_id "
        "WHERE rounds.pattern_id = ? ORDER BY rounds.sort_order, steps.sort_order"),
        {patternId}});
    if (!steps.success) {
        return DatabaseValueResult<domain::Pattern>::failed(steps.error.code,
                                                            steps.error.message);
    }
    for (const QVariantMap& row : steps.rows) {
        const QString roundId = row.value(QStringLiteral("round_id")).toString();
        if (!roundIndexes.contains(roundId)) {
            return DatabaseValueResult<domain::Pattern>::failed(
                DatabaseErrorCode::InvalidData, QStringLiteral("Step 引用了未知 Round"));
        }
        pattern.rounds[roundIndexes.value(roundId)].steps.append(
            {row.value(QStringLiteral("id")).toString(),
             row.value(QStringLiteral("instruction")).toString(),
             row.value(QStringLiteral("repeat_total")).toInt()});
    }

    const auto cards = query.execute({QStringLiteral(
        "SELECT id, asset_key, created_at FROM pattern_image_cards "
        "WHERE pattern_id = ? ORDER BY sort_order"), {patternId}});
    if (!cards.success) {
        return DatabaseValueResult<domain::Pattern>::failed(cards.error.code,
                                                            cards.error.message);
    }
    for (const QVariantMap& row : cards.rows) {
        pattern.imageCards.append({row.value(QStringLiteral("id")).toString(),
                                   row.value(QStringLiteral("asset_key")).toString(),
                                   row.value(QStringLiteral("created_at")).toLongLong()});
    }
    return DatabaseValueResult<domain::Pattern>::succeeded(std::move(pattern));
}

} // namespace

DatabaseWriteResult PatternRepository::save(const domain::Pattern& pattern) const
{
    if (!pattern.id.trimmed().isEmpty()) {
        Query guard(QStringLiteral("projects"), QStringLiteral("id"));
        const auto unfinished = guard.execute({QStringLiteral(
            "SELECT 1 AS found FROM projects WHERE source_pattern_id = ? LIMIT 1"),
            {pattern.id}});
        if (!unfinished.success) {
            return DatabaseWriteResult::failed(unfinished.error.code, unfinished.error.message);
        }
        if (!unfinished.rows.isEmpty()) {
            return DatabaseWriteResult::failed(
                DatabaseErrorCode::Conflict,
                QStringLiteral("图解有未完成制作，需先完成或放弃"));
        }
    }
    const domain::ValidationResult validation = pattern.status == domain::PatternStatus::Ready
        ? domain::PatternValidator::validateForProject(pattern)
        : domain::PatternValidator::validateForSave(pattern);
    if (!validation.isValid() || !hasPersistenceIds(pattern)
        || pattern.createdAt < 0 || pattern.updatedAt < pattern.createdAt) {
        const QString detail = validation.isValid()
            ? QStringLiteral("持久化标识或时间无效")
            : validation.issues().first().path;
        return DatabaseWriteResult::failed(DatabaseErrorCode::InvalidData, detail);
    }

    TransactionContext transaction;
    if (!transaction.isActive()) {
        return DatabaseWriteResult::failed(transaction.error().code,
                                           transaction.error().message);
    }
    const DatabaseWriteResult written = writePattern(transaction, pattern);
    if (!written.success) {
        return written;
    }
    const auto committed = transaction.commit();
    return committed.success ? written : committed;
}

DatabaseValueResult<domain::Pattern> PatternRepository::load(const QString& patternId) const
{
    Query query(QStringLiteral("patterns"), QStringLiteral("id"));
    return loadPattern(query, patternId);
}

DatabaseValueResult<QList<domain::Pattern>> PatternRepository::loadAll() const
{
    Query query(QStringLiteral("patterns"), QStringLiteral("id"));
    const auto idsResult = query.execute(
        {QStringLiteral("SELECT id FROM patterns ORDER BY updated_at DESC"), {}});
    if (!idsResult.success) {
        return DatabaseValueResult<QList<domain::Pattern>>::failed(idsResult.error.code,
                                                                   idsResult.error.message);
    }

    QList<domain::Pattern> patterns;
    patterns.reserve(idsResult.rows.size());
    for (const QVariantMap& row : idsResult.rows) {
        auto result = loadPattern(query, row.value(QStringLiteral("id")).toString());
        if (!result.isSuccess()) {
            return DatabaseValueResult<QList<domain::Pattern>>::failed(result.error.code,
                                                                       result.error.message);
        }
        patterns.append(std::move(*result.value));
    }
    return DatabaseValueResult<QList<domain::Pattern>>::succeeded(std::move(patterns));
}

DatabaseWriteResult PatternRepository::remove(const QString& patternId) const
{
    Query query(QStringLiteral("projects"), QStringLiteral("id"));
    const auto unfinished = query.execute({QStringLiteral(
        "SELECT 1 AS found FROM projects WHERE source_pattern_id = ? LIMIT 1"), {patternId}});
    if (!unfinished.success) return DatabaseWriteResult::failed(unfinished.error.code, unfinished.error.message);
    if (!unfinished.rows.isEmpty()) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::Conflict,
                                           QStringLiteral("图解有未完成制作，需先完成或放弃"));
    }

    Query removeQuery(QStringLiteral("patterns"), QStringLiteral("id"));
    const bool removed = removeQuery.delete_(OP::EQ(QStringLiteral("id"), patternId)).perform();
    if (removeQuery.hasError()) {
        return queryFailure(removeQuery);
    }
    if (!removed) {
        return DatabaseWriteResult::failed(DatabaseErrorCode::NotFound,
                                           QStringLiteral("Pattern 不存在"));
    }
    return DatabaseWriteResult::succeeded(removeQuery.rowsAffected());
}

} // namespace gz::database
