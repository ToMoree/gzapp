#pragma once

#include <QSortFilterProxyModel>
#include <QString>

namespace gz::presentation {

class PatternSummaryListModel;

class PatternLibraryFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT

    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText
                       NOTIFY searchTextChanged FINAL)
    Q_PROPERTY(int filterIndex READ filterIndex WRITE setFilterIndex
                       NOTIFY filterIndexChanged FINAL)
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged FINAL)
    Q_PROPERTY(int allCount READ allCount NOTIFY countsChanged FINAL)
    Q_PROPERTY(int inProgressCount READ inProgressCount NOTIFY countsChanged FINAL)
    Q_PROPERTY(int completedCount READ completedCount NOTIFY countsChanged FINAL)

public:
    enum class Filter
    {
        All = 0,
        InProgress,
        Completed,
    };
    Q_ENUM(Filter)

    explicit PatternLibraryFilterModel(PatternSummaryListModel &sourceModel,
                                       QObject *parent = nullptr);

    [[nodiscard]] QString searchText() const;
    [[nodiscard]] int filterIndex() const noexcept;
    [[nodiscard]] int allCount() const noexcept;
    [[nodiscard]] int inProgressCount() const noexcept;
    [[nodiscard]] int completedCount() const noexcept;

    void setSearchText(QString searchText);
    void setFilterIndex(int filterIndex);

signals:
    void searchTextChanged();
    void filterIndexChanged();
    void countChanged();
    void countsChanged();

protected:
    [[nodiscard]] bool filterAcceptsRow(int sourceRow,
                                        const QModelIndex &sourceParent) const override;

private:
    [[nodiscard]] int countMatchingRole(int role) const noexcept;
    void refreshFilter();

    QString m_searchText;
    Filter m_filter = Filter::All;
};

} // namespace gz::presentation
