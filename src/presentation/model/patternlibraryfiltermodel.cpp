#include "presentation/model/patternlibraryfiltermodel.h"

#include "presentation/model/patternsummarylistmodel.h"

#include <QAbstractItemModel>
#include <QModelIndex>

#include <utility>

namespace gz::presentation {

PatternLibraryFilterModel::PatternLibraryFilterModel(
    PatternSummaryListModel &sourceModel,
    QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
    setSourceModel(&sourceModel);

    connect(&sourceModel, &QAbstractItemModel::modelReset, this, [this] {
        emit countsChanged();
        emit countChanged();
    });
    connect(this, &QAbstractItemModel::modelReset,
            this, &PatternLibraryFilterModel::countChanged);
    connect(this, &QAbstractItemModel::rowsInserted,
            this, &PatternLibraryFilterModel::countChanged);
    connect(this, &QAbstractItemModel::rowsRemoved,
            this, &PatternLibraryFilterModel::countChanged);
}

QString PatternLibraryFilterModel::searchText() const
{
    return m_searchText;
}

int PatternLibraryFilterModel::filterIndex() const noexcept
{
    return static_cast<int>(m_filter);
}

int PatternLibraryFilterModel::allCount() const noexcept
{
    return sourceModel() ? sourceModel()->rowCount() : 0;
}

int PatternLibraryFilterModel::inProgressCount() const noexcept
{
    return countMatchingRole(PatternSummaryListModel::InProgressRole);
}

int PatternLibraryFilterModel::completedCount() const noexcept
{
    return countMatchingRole(PatternSummaryListModel::CompletionCountRole);
}

void PatternLibraryFilterModel::setSearchText(QString searchText)
{
    searchText = searchText.trimmed();
    if (m_searchText == searchText) {
        return;
    }
    m_searchText = std::move(searchText);
    emit searchTextChanged();
    refreshFilter();
}

void PatternLibraryFilterModel::setFilterIndex(int filterIndex)
{
    if (filterIndex < static_cast<int>(Filter::All)
        || filterIndex > static_cast<int>(Filter::Completed)) {
        return;
    }
    const Filter filter = static_cast<Filter>(filterIndex);
    if (m_filter == filter) {
        return;
    }
    m_filter = filter;
    emit filterIndexChanged();
    refreshFilter();
}

bool PatternLibraryFilterModel::filterAcceptsRow(
    int sourceRow,
    const QModelIndex &sourceParent) const
{
    if (!sourceModel()) {
        return false;
    }
    const QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
    if (!index.isValid()) {
        return false;
    }

    if (m_filter == Filter::InProgress
        && !index.data(PatternSummaryListModel::InProgressRole).toBool()) {
        return false;
    }
    if (m_filter == Filter::Completed
        && index.data(PatternSummaryListModel::CompletionCountRole).toInt() <= 0) {
        return false;
    }
    if (m_searchText.isEmpty()) {
        return true;
    }

    const QString name = index.data(PatternSummaryListModel::NameRole).toString();
    const QString stitchText =
        index.data(PatternSummaryListModel::StitchTextRole).toString();
    return name.contains(m_searchText, Qt::CaseInsensitive)
        || stitchText.contains(m_searchText, Qt::CaseInsensitive);
}

int PatternLibraryFilterModel::countMatchingRole(int role) const noexcept
{
    if (!sourceModel()) {
        return 0;
    }
    int count = 0;
    for (int row = 0; row < sourceModel()->rowCount(); ++row) {
        const QVariant value = sourceModel()->index(row, 0).data(role);
        if ((role == PatternSummaryListModel::CompletionCountRole && value.toInt() > 0)
            || (role != PatternSummaryListModel::CompletionCountRole && value.toBool())) {
            ++count;
        }
    }
    return count;
}

void PatternLibraryFilterModel::refreshFilter()
{
    beginFilterChange();
    endFilterChange(Direction::Rows);
    emit countChanged();
}

} // namespace gz::presentation
