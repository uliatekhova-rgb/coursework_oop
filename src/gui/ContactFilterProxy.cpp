#include "ContactFilterProxy.h"

#include "ContactTableModel.h"

namespace pbgui {

ContactFilterProxy::ContactFilterProxy(QObject* parent) : QSortFilterProxyModel(parent) {
    setSortRole(ContactTableModel::SortRole);
    setSortCaseSensitivity(Qt::CaseInsensitive);
    setSortLocaleAware(true);
}

void ContactFilterProxy::setColumnFilter(int column, const QString& text) {
    const QString t = text.trimmed();
    if (t.isEmpty()) filters_.remove(column);
    else filters_[column] = t;
    invalidateFilter();
}

void ContactFilterProxy::clearFilters() {
    filters_.clear();
    invalidateFilter();
}

bool ContactFilterProxy::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const {
    for (auto it = filters_.constBegin(); it != filters_.constEnd(); ++it) {
        const QModelIndex idx = sourceModel()->index(sourceRow, it.key(), sourceParent);
        const QString value = sourceModel()->data(idx, Qt::DisplayRole).toString();
        if (!value.contains(it.value(), Qt::CaseInsensitive)) return false;
    }
    return true;
}

}  // namespace pbgui
