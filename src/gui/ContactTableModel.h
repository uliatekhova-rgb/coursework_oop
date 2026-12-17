#pragma once

#include <vector>

#include <QAbstractTableModel>

#include "Contact.h"
#include "ContactBook.h"

namespace pbgui {

// Табличная модель поверх ContactBook для QTableView.
// Столбцы — поля Contact (порядок задаёт columns()).
class ContactTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum Roles {
        SortRole = Qt::UserRole,       // значение для сортировки (даты — в формате ГГГГ-ММ-ДД)
        ContactIdRole = Qt::UserRole + 1
    };

    explicit ContactTableModel(pb::ContactBook* book, QObject* parent = nullptr);

    static const std::vector<pb::Field>& columns();

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    // Перечитать данные из ContactBook (после добавления, изменения или удаления).
    void reload();

private:
    pb::ContactBook* book_;
};

}  // namespace pbgui
