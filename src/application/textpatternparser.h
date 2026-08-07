#pragma once

#include "domain/round.h"

#include <QList>
#include <QString>

#include <functional>

namespace gz::application {

enum class TextParseIssueCode
{
    EmptyInput,
    NoRoundMarker,
    DuplicateRoundNumber,
    NonIncreasingRoundNumber,
    InvalidRoundRange,
    EmptyRoundContent,
    IdentifierGenerationFailed,
};

struct TextParseIssue
{
    TextParseIssueCode code = TextParseIssueCode::EmptyInput;
    int roundNumber = 0;
    qsizetype offset = -1;

    bool operator==(const TextParseIssue &) const = default;
};

struct TextPatternParseResult
{
    QList<domain::Round> rounds;
    QList<TextParseIssue> issues;

    [[nodiscard]] bool hasCandidates() const noexcept
    {
        return !rounds.isEmpty();
    }
};

class TextPatternParser
{
public:
    using IdGenerator = std::function<QString()>;

    explicit TextPatternParser(IdGenerator idGenerator = {});

    [[nodiscard]] TextPatternParseResult parse(const QString &text) const;

private:
    IdGenerator m_idGenerator;
};

} // namespace gz::application
