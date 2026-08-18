#include "domain/patternsnapshotjson.h"

#include "domain/patternvalidator.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

#include <cmath>
#include <limits>
#include <utility>

namespace gz::domain {
namespace {

SnapshotJsonResult failure(SnapshotJsonError error, const QString &detail)
{
    return {std::nullopt, error, detail};
}

bool readObject(const QJsonObject &parent,
                const QString &key,
                const QString &path,
                QJsonObject &value,
                SnapshotJsonResult &result)
{
    if (!parent.contains(key)) {
        result = failure(SnapshotJsonError::MissingField, path);
        return false;
    }
    if (!parent.value(key).isObject()) {
        result = failure(SnapshotJsonError::InvalidFieldType, path);
        return false;
    }
    value = parent.value(key).toObject();
    return true;
}

bool readArray(const QJsonObject &parent,
               const QString &key,
               const QString &path,
               QJsonArray &value,
               SnapshotJsonResult &result)
{
    if (!parent.contains(key)) {
        result = failure(SnapshotJsonError::MissingField, path);
        return false;
    }
    if (!parent.value(key).isArray()) {
        result = failure(SnapshotJsonError::InvalidFieldType, path);
        return false;
    }
    value = parent.value(key).toArray();
    return true;
}

bool readString(const QJsonObject &parent,
                const QString &key,
                const QString &path,
                QString &value,
                SnapshotJsonResult &result)
{
    if (!parent.contains(key)) {
        result = failure(SnapshotJsonError::MissingField, path);
        return false;
    }
    if (!parent.value(key).isString()) {
        result = failure(SnapshotJsonError::InvalidFieldType, path);
        return false;
    }
    value = parent.value(key).toString();
    return true;
}

bool readInteger(const QJsonObject &parent,
                 const QString &key,
                 const QString &path,
                 int &value,
                 SnapshotJsonResult &result)
{
    if (!parent.contains(key)) {
        result = failure(SnapshotJsonError::MissingField, path);
        return false;
    }

    const QJsonValue jsonValue = parent.value(key);
    if (!jsonValue.isDouble()) {
        result = failure(SnapshotJsonError::InvalidFieldType, path);
        return false;
    }

    const double number = jsonValue.toDouble();
    if (!std::isfinite(number) || std::floor(number) != number
        || number < std::numeric_limits<int>::min()
        || number > std::numeric_limits<int>::max()) {
        result = failure(SnapshotJsonError::InvalidFieldType, path);
        return false;
    }

    value = static_cast<int>(number);
    return true;
}

bool readOptionalInteger64(const QJsonObject &parent,
                           const QString &key,
                           const QString &path,
                           qint64 &value,
                           SnapshotJsonResult &result)
{
    if (!parent.contains(key))
        return true;

    const QJsonValue jsonValue = parent.value(key);
    const double number = jsonValue.toDouble(std::numeric_limits<double>::quiet_NaN());
    constexpr double kMaxExactJsonInteger = 9'007'199'254'740'991.0;
    if (!jsonValue.isDouble() || !std::isfinite(number) || std::floor(number) != number
        || number < -kMaxExactJsonInteger || number > kMaxExactJsonInteger) {
        result = failure(SnapshotJsonError::InvalidFieldType, path);
        return false;
    }
    value = static_cast<qint64>(number);
    return true;
}

QJsonArray stringListToJson(const QStringList &values)
{
    QJsonArray result;
    for (const QString &value : values)
        result.append(value);
    return result;
}

bool readStringArray(const QJsonObject &parent,
                     const QString &key,
                     const QString &path,
                     QStringList &values,
                     SnapshotJsonResult &result)
{
    QJsonArray array;
    if (!readArray(parent, key, path, array, result))
        return false;
    for (qsizetype index = 0; index < array.size(); ++index) {
        if (!array.at(index).isString()) {
            result = failure(SnapshotJsonError::InvalidFieldType,
                             path + QStringLiteral("[%1]").arg(index));
            return false;
        }
        values.append(array.at(index).toString());
    }
    return true;
}

QJsonObject stepToJson(const Step &step)
{
    return {
            {QStringLiteral("id"), step.id},
            {QStringLiteral("instruction"), step.instruction},
            {QStringLiteral("repeatTotal"), step.repeatTotal},
    };
}

QJsonObject roundToJson(const Round &round)
{
    QJsonArray steps;
    for (const Step &step : round.steps)
        steps.append(stepToJson(step));

    return {
            {QStringLiteral("id"), round.id},
            {QStringLiteral("label"), round.label},
            {QStringLiteral("sourceText"), round.sourceText},
            {QStringLiteral("steps"), steps},
    };
}

QJsonObject imageCardToJson(const ImageCard &imageCard)
{
    return {
            {QStringLiteral("id"), imageCard.id},
            {QStringLiteral("assetKey"), imageCard.localAssetKey},
            {QStringLiteral("createdAt"), imageCard.createdAt},
    };
}

bool readStep(const QJsonValue &value,
              qsizetype roundIndex,
              qsizetype stepIndex,
              Step &step,
              SnapshotJsonResult &result)
{
    const QString path = QStringLiteral("pattern.rounds[%1].steps[%2]")
                                 .arg(roundIndex)
                                 .arg(stepIndex);
    if (!value.isObject()) {
        result = failure(SnapshotJsonError::InvalidFieldType, path);
        return false;
    }

    const QJsonObject object = value.toObject();
    return readString(object, QStringLiteral("id"), path + QStringLiteral(".id"), step.id, result)
            && readString(object,
                          QStringLiteral("instruction"),
                          path + QStringLiteral(".instruction"),
                          step.instruction,
                          result)
            && readInteger(object,
                           QStringLiteral("repeatTotal"),
                           path + QStringLiteral(".repeatTotal"),
                           step.repeatTotal,
                           result);
}

bool readRound(const QJsonValue &value,
               qsizetype roundIndex,
               Round &round,
               SnapshotJsonResult &result)
{
    const QString path = QStringLiteral("pattern.rounds[%1]").arg(roundIndex);
    if (!value.isObject()) {
        result = failure(SnapshotJsonError::InvalidFieldType, path);
        return false;
    }

    const QJsonObject object = value.toObject();
    QJsonArray steps;
    if (!readString(object, QStringLiteral("id"), path + QStringLiteral(".id"), round.id, result)
        || !readString(object,
                       QStringLiteral("label"),
                       path + QStringLiteral(".label"),
                       round.label,
                       result)
        || (object.contains(QStringLiteral("sourceText"))
            && !readString(object,
                           QStringLiteral("sourceText"),
                           path + QStringLiteral(".sourceText"),
                           round.sourceText,
                           result))
        || !readArray(object,
                      QStringLiteral("steps"),
                      path + QStringLiteral(".steps"),
                      steps,
                      result)) {
        return false;
    }

    round.steps.reserve(steps.size());
    for (qsizetype stepIndex = 0; stepIndex < steps.size(); ++stepIndex) {
        Step step;
        if (!readStep(steps.at(stepIndex), roundIndex, stepIndex, step, result))
            return false;
        round.steps.append(std::move(step));
    }
    return true;
}

bool readImageCard(const QJsonValue &value,
                   qsizetype index,
                   ImageCard &imageCard,
                   SnapshotJsonResult &result)
{
    const QString path = QStringLiteral("pattern.imageCards[%1]").arg(index);
    if (!value.isObject()) {
        result = failure(SnapshotJsonError::InvalidFieldType, path);
        return false;
    }

    const QJsonObject object = value.toObject();
    return readString(object,
                      QStringLiteral("id"),
                      path + QStringLiteral(".id"),
                      imageCard.id,
                      result)
            && readString(object,
                          QStringLiteral("assetKey"),
                          path + QStringLiteral(".assetKey"),
                          imageCard.localAssetKey,
                          result)
            && readOptionalInteger64(object,
                                     QStringLiteral("createdAt"),
                                     path + QStringLiteral(".createdAt"),
                                     imageCard.createdAt,
                                     result);
}

} // namespace

bool SnapshotJsonResult::isSuccess() const noexcept
{
    return error == SnapshotJsonError::None && snapshot.has_value();
}

QString PatternSnapshotJson::serialize(const PatternSnapshot &snapshot)
{
    QJsonArray rounds;
    for (const Round &round : snapshot.rounds)
        rounds.append(roundToJson(round));

    QJsonArray imageCards;
    for (const ImageCard &imageCard : snapshot.imageCards)
        imageCards.append(imageCardToJson(imageCard));

    const QJsonObject patternObject{
            {QStringLiteral("id"), snapshot.patternId},
            {QStringLiteral("name"), snapshot.name},
            {QStringLiteral("hookSize"), snapshot.hookSize},
            {QStringLiteral("yarnName"), snapshot.yarnName},
            {QStringLiteral("yarnColors"), stringListToJson(snapshot.yarnColors)},
            {QStringLiteral("notes"), snapshot.notes},
            {QStringLiteral("rounds"), rounds},
            {QStringLiteral("imageCards"), imageCards},
    };
    const QJsonObject root{
            {QStringLiteral("schemaVersion"), snapshot.schemaVersion},
            {QStringLiteral("pattern"), patternObject},
    };

    return QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact));
}

SnapshotJsonResult PatternSnapshotJson::deserialize(const QString &json)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(json.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError)
        return failure(SnapshotJsonError::InvalidJson, parseError.errorString());
    if (!document.isObject())
        return failure(SnapshotJsonError::RootNotObject, QStringLiteral("$"));

    SnapshotJsonResult result;
    const QJsonObject root = document.object();
    PatternSnapshot snapshot;
    if (!readInteger(root,
                     QStringLiteral("schemaVersion"),
                     QStringLiteral("schemaVersion"),
                     snapshot.schemaVersion,
                     result)) {
        return result;
    }
    const int serializedSchemaVersion = snapshot.schemaVersion;
    if (serializedSchemaVersion != 1
        && serializedSchemaVersion != PatternSnapshot::kCurrentSchemaVersion) {
        return failure(SnapshotJsonError::UnsupportedSchemaVersion,
                       QStringLiteral("schemaVersion"));
    }

    QJsonObject pattern;
    QJsonArray rounds;
    QJsonArray imageCards;
    if (!readObject(root, QStringLiteral("pattern"), QStringLiteral("pattern"), pattern, result)
        || !readString(pattern,
                       QStringLiteral("id"),
                       QStringLiteral("pattern.id"),
                       snapshot.patternId,
                       result)
        || !readString(pattern,
                       QStringLiteral("name"),
                       QStringLiteral("pattern.name"),
                       snapshot.name,
                       result)
        || !readArray(pattern,
                      QStringLiteral("rounds"),
                      QStringLiteral("pattern.rounds"),
                      rounds,
                      result)
        || !readArray(pattern,
                      QStringLiteral("imageCards"),
                      QStringLiteral("pattern.imageCards"),
                      imageCards,
                      result)) {
        return result;
    }

    if (serializedSchemaVersion >= 2
        && (!readString(pattern, QStringLiteral("hookSize"),
                        QStringLiteral("pattern.hookSize"), snapshot.hookSize, result)
            || !readString(pattern, QStringLiteral("yarnName"),
                           QStringLiteral("pattern.yarnName"), snapshot.yarnName, result)
            || !readStringArray(pattern, QStringLiteral("yarnColors"),
                                QStringLiteral("pattern.yarnColors"), snapshot.yarnColors, result)
            || !readString(pattern, QStringLiteral("notes"),
                           QStringLiteral("pattern.notes"), snapshot.notes, result))) {
        return result;
    }

    snapshot.schemaVersion = PatternSnapshot::kCurrentSchemaVersion;
    snapshot.rounds.reserve(rounds.size());
    for (qsizetype index = 0; index < rounds.size(); ++index) {
        Round round;
        if (!readRound(rounds.at(index), index, round, result))
            return result;
        snapshot.rounds.append(std::move(round));
    }

    snapshot.imageCards.reserve(imageCards.size());
    for (qsizetype index = 0; index < imageCards.size(); ++index) {
        ImageCard imageCard;
        if (!readImageCard(imageCards.at(index), index, imageCard, result))
            return result;
        snapshot.imageCards.append(std::move(imageCard));
    }

    const ValidationResult validation = PatternValidator::validateSnapshot(snapshot);
    if (!validation.isValid())
        return failure(SnapshotJsonError::InvalidSnapshot, validation.issues().first().path);

    result.snapshot = std::move(snapshot);
    return result;
}

} // namespace gz::domain
