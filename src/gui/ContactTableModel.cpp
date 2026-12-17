#include "ContactTableModel.h"

namespace pbgui {

ContactTableModel::ContactTableModel(pb::ContactBook* book, QObject* parent) : QAbstractTableModel(parent), book_(book) {}

const std::vector<pb::Field>& ContactTableModel::columns() {
    static const std::vector<pb::Field> cols = {pb::Field::LastName, pb::Field::FirstName, pb::Field::Patronymic,
                                                pb::Field::BirthDate, pb::Field::Email,     pb::Field::Phones,
                                                pb::Field::Address};
    return cols;
}

int ContactTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(book_->contacts().size());
}

int ContactTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(columns().size());
}

QVariant ContactTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= rowCount() || index.column() < 0 ||
        index.column() >= columnCount())
        return {};
    const pb::Contact& c = book_->contacts()[static_cast<size_t>(index.row())];
    const pb::Field f = columns()[static_cast<size_t>(index.column())];

    switch (role) {
        case Qt::DisplayRole:
        case Qt::ToolTipRole:
            return QString::fromUtf8(pb::fieldText(c, f).c_str());
        case SortRole:
            if (f == pb::Field::BirthDate) return QString::fromUtf8((c.birthDate ? c.birthDate->toIso() : std::string()).c_str());
            return QString::fromUtf8(pb::fieldText(c, f).c_str());
        case ContactIdRole:
            return c.id;
        default:
            return {};
    }
}

QVariant ContactTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole || section < 0 || section >= columnCount()) return {};
    return QString::fromUtf8(pb::fieldLabel(columns()[static_cast<size_t>(section)]).c_str());
}

void ContactTableModel::reload() {
    beginResetModel();
    endResetModel();
}

}  // namespace pbgui
