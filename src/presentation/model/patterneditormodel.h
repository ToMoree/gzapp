#pragma once

#include "application/patternservice.h"

#include <QString>
#include <QStringList>
#include <QUrl>

#include <functional>
#include <optional>

namespace gz::application { class PatternImageService; }

namespace gz::presentation {

enum class PatternEditorOutcome
{
    NewPattern,
    Loaded,
    Changed,
    Saved,
    Failed,
};

struct PatternEditorResult
{
    PatternEditorOutcome outcome = PatternEditorOutcome::Failed;
    database::DatabaseError error;
    domain::ValidationResult validation;

    [[nodiscard]] bool isSuccess() const noexcept
    {
        return outcome != PatternEditorOutcome::Failed && !error.isError();
    }
};

class PatternEditorModel
{
public:
    using IdGenerator = std::function<QString()>;

    explicit PatternEditorModel(application::PatternService &service,
                                IdGenerator idGenerator = {},
                                application::PatternImageService *imageService = nullptr);

    [[nodiscard]] bool hasPattern() const noexcept;
    [[nodiscard]] bool isDirty() const noexcept;
    [[nodiscard]] const domain::Pattern *pattern() const noexcept;
    [[nodiscard]] domain::ValidationResult draftValidation() const;
    [[nodiscard]] domain::ValidationResult readyValidation() const;
    [[nodiscard]] QUrl exampleImageUrl() const;

    [[nodiscard]] PatternEditorResult newPattern();
    [[nodiscard]] PatternEditorResult replaceWithDraft(domain::Pattern pattern);
    [[nodiscard]] PatternEditorResult load(const QString &patternId);
    [[nodiscard]] PatternEditorResult setName(QString name);
    [[nodiscard]] PatternEditorResult setRawText(QString rawText);
    [[nodiscard]] PatternEditorResult setHookSize(QString hookSize);
    [[nodiscard]] PatternEditorResult setYarnName(QString yarnName);
    [[nodiscard]] PatternEditorResult setYarnColors(QStringList yarnColors);
    [[nodiscard]] PatternEditorResult setNotes(QString notes);
    [[nodiscard]] PatternEditorResult setExampleImage(const QUrl &sourceUrl);
    [[nodiscard]] PatternEditorResult clearExampleImage();

    [[nodiscard]] PatternEditorResult addRound(QString label = {},
                                               QString sourceText = {});
    [[nodiscard]] PatternEditorResult updateRound(int roundIndex,
                                                  QString label,
                                                  QString sourceText);
    [[nodiscard]] PatternEditorResult moveRound(int fromIndex, int toIndex);
    [[nodiscard]] PatternEditorResult removeRound(int roundIndex);

    [[nodiscard]] PatternEditorResult addStep(int roundIndex,
                                              QString instruction = {},
                                              int repeatTotal = 1);
    [[nodiscard]] PatternEditorResult updateStep(int roundIndex,
                                                 int stepIndex,
                                                 QString instruction,
                                                 int repeatTotal);
    [[nodiscard]] PatternEditorResult moveStep(int roundIndex,
                                               int fromIndex,
                                               int toIndex);
    [[nodiscard]] PatternEditorResult removeStep(int roundIndex, int stepIndex);

    [[nodiscard]] PatternEditorResult saveDraft();
    [[nodiscard]] PatternEditorResult saveReady();

private:
    [[nodiscard]] PatternEditorResult save(domain::PatternStatus status);
    [[nodiscard]] PatternEditorResult changed();
    [[nodiscard]] PatternEditorResult invalid(QString message) const;
    [[nodiscard]] QString nextRoundId() const;
    [[nodiscard]] QString nextStepId() const;
    [[nodiscard]] bool validRoundIndex(int roundIndex) const noexcept;
    [[nodiscard]] bool validStepIndex(int roundIndex, int stepIndex) const noexcept;
    void cleanupDetachedAssets();

    application::PatternService &m_service;
    application::PatternImageService *m_imageService = nullptr;
    IdGenerator m_idGenerator;
    std::optional<domain::Pattern> m_pattern;
    bool m_isDirty = false;
    QStringList m_pendingAssetCleanup;
};

} // namespace gz::presentation
