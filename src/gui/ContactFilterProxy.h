#pragma once

#include <QMap>
#include <QSortFilterProxyModel>

namespace pbgui {

// Сортировка по столбцу и поиск по нескольким полям: строка показывается,
// если для КАЖДОГО непустого фильтра значение в соответствующем столбце
// содержит введённый текст (регистр не учитывается).
class ContactFilterProxy : public QSortFilterProxyModel {
    Q_OBJECT
public:
    explicit ContactFilterProxy(QObject* parent = nullptr);

    void setColumnFilter(int column, const QString& text);
    void clearFilters();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

private:
    QMap<int, QString> filters_;
};

}  // namespace pbgui
