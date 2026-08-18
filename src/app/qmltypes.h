#pragma once

#include "presentation/viewmodel/homeviewmodel.h"
#include "presentation/viewmodel/completionhistoryviewmodel.h"
#include "presentation/viewmodel/imagerecognitionviewmodel.h"
#include "presentation/viewmodel/patterneditorviewmodel.h"
#include "presentation/viewmodel/projectexecutionviewmodel.h"
#include "presentation/viewmodel/textimportviewmodel.h"

#include <QQmlEngine>

struct HomeViewModelForeign
{
    Q_GADGET
    QML_FOREIGN(gz::presentation::HomeViewModel)
    QML_ANONYMOUS
};

struct CompletionHistoryViewModelForeign
{
    Q_GADGET
    QML_FOREIGN(gz::presentation::CompletionHistoryViewModel)
    QML_ANONYMOUS
};

struct ImageRecognitionViewModelForeign
{
    Q_GADGET
    QML_FOREIGN(gz::presentation::ImageRecognitionViewModel)
    QML_ANONYMOUS
};

struct PatternEditorViewModelForeign
{
    Q_GADGET
    QML_FOREIGN(gz::presentation::PatternEditorViewModel)
    QML_ANONYMOUS
};

struct TextImportViewModelForeign
{
    Q_GADGET
    QML_FOREIGN(gz::presentation::TextImportViewModel)
    QML_ANONYMOUS
};

struct ProjectExecutionViewModelForeign
{
    Q_GADGET
    QML_FOREIGN(gz::presentation::ProjectExecutionViewModel)
    QML_ANONYMOUS
};
