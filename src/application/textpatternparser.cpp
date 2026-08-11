#include "application/textpatternparser.h"

#include <QRegularExpression>
#include <QSet>
#include <QUuid>

#include <algorithm>
#include <limits>
#include <optional>
#include <utility>

namespace gz::application {
namespace {

constexpr qint64 kMaximumExpandedRounds = 10000;

QString createId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QRegularExpression prefixedRoundMarkerExpression()
{
    const QString pattern = QStringLiteral(
            R"REGEX((?<![\p{L}\p{N}_])(?:RND|R)\s*([1-9][0-9]*))REGEX"
            R"REGEX((?:\s*[-\x{2013}\x{2014}~\x{FF5E}]\s*)REGEX"
            R"REGEX((?:(?:RND|R)\s*)?([1-9][0-9]*))?)REGEX"
            R"REGEX((?![\p{L}\p{N}_])\s*[:\x{FF1A}]?\s*)REGEX");
    const QRegularExpression expression(
            pattern,
            QRegularExpression::CaseInsensitiveOption
                    | QRegularExpression::UseUnicodePropertiesOption);
    Q_ASSERT(expression.isValid());
    return expression;
}

QRegularExpression numberedLineMarkerExpression()
{
    const QString pattern = QStringLiteral(
            R"(^[\t ]*([1-9][0-9]*)\s*[、.\x{FF0E}:\x{FF1A})]\s*)");
    return QRegularExpression(pattern,
                              QRegularExpression::MultilineOption
                                      | QRegularExpression::UseUnicodePropertiesOption);
}

struct Marker
{
    int firstNumber = 0;
    int lastNumber = 0;
    qsizetype start = 0;
    qsizetype contentStart = 0;
};

std::optional<int> capturedNumber(const QRegularExpressionMatch &match,
                                  int group)
{
    if (!match.hasCaptured(group) || match.captured(group).isEmpty()) {
        return std::nullopt;
    }
    bool ok = false;
    const qlonglong number = match.captured(group).toLongLong(&ok);
    if (!ok || number > std::numeric_limits<int>::max()) {
        return std::nullopt;
    }
    return static_cast<int>(number);
}

void appendPrefixedMarkers(const QString &text, QList<Marker> &markers)
{
    auto iterator = prefixedRoundMarkerExpression().globalMatch(text);
    while (iterator.hasNext()) {
        const QRegularExpressionMatch match = iterator.next();
        const std::optional<int> first = capturedNumber(match, 1);
        if (!first.has_value()) {
            continue;
        }
        const std::optional<int> last = capturedNumber(match, 2);
        markers.append({*first,
                        last.value_or(*first),
                        match.capturedStart(),
                        match.capturedEnd()});
    }
}

void appendNumberedLineMarkers(const QString &text, QList<Marker> &markers)
{
    auto iterator = numberedLineMarkerExpression().globalMatch(text);
    while (iterator.hasNext()) {
        const QRegularExpressionMatch match = iterator.next();
        const std::optional<int> number = capturedNumber(match, 1);
        if (!number.has_value()) {
            continue;
        }
        markers.append({*number,
                        *number,
                        match.capturedStart(),
                        match.capturedEnd()});
    }
}

QString normalizeInstruction(QString instruction)
{
    instruction.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    instruction.replace(QChar(u'\r'), QChar(u'\n'));

    const QStringList lines = instruction.split(QChar(u'\n'));
    QString joined;
    const QRegularExpression noSpaceBeforeContinuation(
            QStringLiteral(R"([,，、;；:*×(（]$)"),
            QRegularExpression::CaseInsensitiveOption);
    for (const QString &line : lines) {
        const QString part = line.trimmed();
        if (part.isEmpty()) continue;
        if (!joined.isEmpty() && !noSpaceBeforeContinuation.match(joined).hasMatch()
                && !part.startsWith(QChar(u',')) && !part.startsWith(QChar(u'，'))
                && !part.startsWith(QChar(u')')) && !part.startsWith(QChar(u'）'))) {
            joined.append(QChar(u' '));
        }
        joined.append(part);
    }

    const QRegularExpression countDelimiter(
            QStringLiteral(
                    R"((\d)\s*[\.。．]\s*(?=\d+\s*(?:X|V|A|T|F|K|W|CH|SC|INC|DEC)\b))"),
            QRegularExpression::CaseInsensitiveOption);
    joined.replace(countDelimiter, QStringLiteral("\\1,"));
    return joined;
}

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
    appendPrefixedMarkers(text, markers);
    if (markers.isEmpty()) {
        appendNumberedLineMarkers(text, markers);
    }
    std::sort(markers.begin(), markers.end(), [](const Marker &left, const Marker &right) {
        return left.start < right.start;
    });

    if (markers.isEmpty()) {
        result.issues.append({TextParseIssueCode::NoRoundMarker});
        return result;
    }

    QSet<int> seenNumbers;
    QSet<QString> seenIds;
    int previousNumber = 0;
    for (qsizetype index = 0; index < markers.size(); ++index) {
        const Marker &marker = markers.at(index);
        const qsizetype end = index + 1 < markers.size()
                ? markers.at(index + 1).start : text.size();
        const QString sourceText = text.mid(marker.start, end - marker.start).trimmed();
        const QString instruction = normalizeInstruction(
                text.mid(marker.contentStart, end - marker.contentStart));
        const qint64 expandedCount = static_cast<qint64>(marker.lastNumber)
                - marker.firstNumber + 1;
        if (marker.lastNumber < marker.firstNumber
                || expandedCount > kMaximumExpandedRounds) {
            result.issues.append({TextParseIssueCode::InvalidRoundRange,
                                  marker.firstNumber,
                                  marker.start});
            continue;
        }

        for (int number = marker.firstNumber; number <= marker.lastNumber; ++number) {
            if (seenNumbers.contains(number)) {
                result.issues.append({TextParseIssueCode::DuplicateRoundNumber,
                                      number,
                                      marker.start});
            } else if (!seenNumbers.isEmpty() && number < previousNumber) {
                result.issues.append({TextParseIssueCode::NonIncreasingRoundNumber,
                                      number,
                                      marker.start});
            }
            seenNumbers.insert(number);
            previousNumber = number;

            if (instruction.isEmpty()) {
                result.issues.append({TextParseIssueCode::EmptyRoundContent,
                                      number,
                                      marker.start});
            }

            const QString roundId = m_idGenerator();
            const QString stepId = m_idGenerator();
            if (roundId.isEmpty() || stepId.isEmpty() || roundId == stepId
                    || seenIds.contains(roundId) || seenIds.contains(stepId)) {
                result.rounds.clear();
                result.issues.append({TextParseIssueCode::IdentifierGenerationFailed,
                                      number,
                                      marker.start});
                return result;
            }
            seenIds.insert(roundId);
            seenIds.insert(stepId);
            result.rounds.append({roundId,
                                  QStringLiteral("R%1").arg(number),
                                  sourceText,
                                  {{stepId, instruction, 1}}});

            if (number == std::numeric_limits<int>::max()) {
                break;
            }
        }
    }
    return result;
}

} // namespace gz::application
