#pragma once

#include <QDialog>

#include "Contact.h"

class QCheckBox;
class QDateEdit;
class QLineEdit;
class QTableWidget;

namespace pbgui {

// Диалог создания и редактирования контакта.
// При нажатии «OK» данные проверяются (pb::validation::validateContact);
// если есть ошибки, они показываются, а диалог остаётся открытым.
class ContactDialog : public QDialog {
    Q_OBJECT
public:
    // existing == nullptr — создание нового контакта.
    explicit ContactDialog(QWidget* parent = nullptr, const pb::Contact* existing = nullptr);

    // Проверенный и нормализованный контакт (после accept()).
    const pb::Contact& contact() const { return result_; }

    void accept() override;

private slots:
    void addPhoneRow(pb::PhoneType type = pb::PhoneType::Work, const QString& number = QString());
    void removeSelectedPhone();

private:
    pb::Contact collect() const;

    QLineEdit* lastName_;
    QLineEdit* firstName_;
    QLineEdit* patronymic_;
    QLineEdit* address_;
    QCheckBox* hasBirth_;
    QDateEdit* birth_;
    QLineEdit* email_;
    QTableWidget* phones_;
    pb::Contact result_;
};

}  // namespace pbgui
