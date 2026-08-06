#include "application/textpatternparser.h"

#include <QRegularExpression>
#include <QSet>
#include <QUuid>

#include <limits>
#include <utility>

namespace gz::application {
namespace {

QString createId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QRegularExpression roundMarkerExpression()
{
    const QString pattern = QStringLiteral(
            R"((?<![\p{L}\p{N}_])[Rr]\s*([1-9][0-9]*)(?![\p{Latin}\p{N}_])\s*[:\x{FF1A}]?\s*)");
    return QRegularExpression(pattern, QRegularExpression::UseUnicodePropertiesOption);
}

struct Marker
{
    int number = 0;
    qsizetype start = 0;
    qsizetype contentStart = 0;
};

} // namespace

TextPatternParser::TextPatternParser(IdGenerator idGenerator)
    : m_idGenerator(idGenerator ? std::move(idGenerator) : IdGenerator(createId))
{
}

TextPatternParseResult TextPatternParser::parse(const QString &text) const
{
    TextPatternParseResult result;
    if (text.trimmed().isEmpty()) {
        result.issues.append({TextParseIssueCode::EmptyInput});
        return result;
    }

    QList<Marker> markers;
    auto iterator = roundMarkerExpression().globalMatch(text);
    while (iterator.hasNext()) {
        const QRegularExpressionMatch match = iterator.next();
        bool ok = false;
        const qlonglong number = match.captured(1).toLongLong(&ok);
        if (!ok || number > std::numeric_limits<int>::max()) {
            continue;
        }
        markers.append({static_cast<int>(number),
                        match.capturedStart(),
                        match.capturedEnd()});
    }

    if (markers.isEmpty()) {
        result.issues.append({TextParseIssueCode::NoRoundMarker});
        return result;
    }

    QSet<int> seenNumbers;
    QSet<QString> seenIds;
    int previousNumber = 0;
    for (qsizetype index = 0; index < markers.size(); ++index) {
        const Marker &marker = markers.at(index);
        if (seenNumbers.contains(marker.number)) {
            result.issues.append({TextParseIssueCode::DuplicateRoundNumber,
                                  marker.number,
                                  marker.start});
        } else if (index > 0 && marker.number < previousNumber) {
            result.issues.append({TextParseIssueCode::NonIncreasingRoundNumber,
                                  marker.number,
                                  marker.start});
        }
        seenNumbers.insert(marker.number);
        previousNumber = marker.number;

        const qsizetype end = index + 1 < markers.size()
                ? markers.at(index + 1).start : text.size();
        const QString sourceText = text.mid(marker.start, end - marker.start).trimmed();
        const QString instruction = text.mid(marker.contentStart,
                                             end - marker.contentStart).trimmed();
        if (instruction.isEmpty()) {
            result.issues.append({TextParseIssueCode::EmptyRoundContent,
                                  marker.number,
                                  marker.start});
        }

        const QString roundId = m_idGenerator();
        const QString stepId = m_idGenerator();
        if (roundId.isEmpty() || stepId.isEmpty() || roundId == stepId
                || seenIds.contains(roundId) || seenIds.contains(stepId)) {
            result.rounds.clear();
            result.issues.append({TextParseIssueCode::IdentifierGenerationFailed,
                                  marker.number,
                                  marker.start});
            return result;
        }
        seenIds.insert(roundId);
        seenIds.insert(stepId);
        result.rounds.append({roundId,
                              QStringLiteral("R%1").arg(marker.number),
                              sourceText,
                              {{stepId, instruction, 1}}});
    }
    return result;
}

} // namespace gz::application
