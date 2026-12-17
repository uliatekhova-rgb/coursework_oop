#include "ContactDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "Validation.h"

namespace pbgui {

namespace {
QString q(const std::string& s) {
    return QString::fromUtf8(s.data(), static_cast<int>(s.size()));
}
std::string s(const QString& str) {
    const QByteArray b = str.toUtf8();
    return std::string(b.constData(), static_cast<size_t>(b.size()));
}
}  // namespace

ContactDialog::ContactDialog(QWidget* parent, const pb::Contact* existing) : QDialog(parent) {
    setWindowTitle(existing ? QStringLiteral("Изменить контакт") : QStringLiteral("Новый контакт"));
    setMinimumWidth(480);

    lastName_ = new QLineEdit;
    firstName_ = new QLineEdit;
    patronymic_ = new QLineEdit;
    address_ = new QLineEdit;
    email_ = new QLineEdit;

    hasBirth_ = new QCheckBox(QStringLiteral("указана"));
    birth_ = new QDateEdit;
    birth_->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    birth_->setCalendarPopup(true);  // QDateEdit + QCalendarWidget
    birth_->setMinimumDate(QDate(1900, 1, 1));
    birth_->setMaximumDate(QDate::currentDate().addDays(-1));  // строго раньше сегодняшней даты
    birth_->setDate(QDate(2000, 1, 1));
    birth_->setEnabled(false);
    connect(hasBirth_, &QCheckBox::toggled, birth_, &QWidget::setEnabled);
    auto* birthRow = new QHBoxLayout;
    birthRow->addWidget(birth_);
    birthRow->addWidget(hasBirth_);
    birthRow->addStretch();

    phones_ = new QTableWidget(0, 2);
    phones_->setHorizontalHeaderLabels({QStringLiteral("Тип"), QStringLiteral("Номер")});
    phones_->horizontalHeader()->setStretchLastSection(true);
    phones_->setSelectionBehavior(QAbstractItemView::SelectRows);
    phones_->setSelectionMode(QAbstractItemView::SingleSelection);
    phones_->setMinimumHeight(110);
    auto* addPhone = new QPushButton(QStringLiteral("Добавить номер"));
    auto* delPhone = new QPushButton(QStringLiteral("Удалить номер"));
    connect(addPhone, &QPushButton::clicked, this, [this] { addPhoneRow(); });
    connect(delPhone, &QPushButton::clicked, this, &ContactDialog::removeSelectedPhone);
    auto* phoneButtons = new QHBoxLayout;
    phoneButtons->addWidget(addPhone);
    phoneButtons->addWidget(delPhone);
    phoneButtons->addStretch();
    auto* phoneBox = new QVBoxLayout;
    phoneBox->addWidget(phones_);
    phoneBox->addLayout(phoneButtons);

    lastName_->setPlaceholderText(QStringLiteral("обязательно"));
    firstName_->setPlaceholderText(QStringLiteral("обязательно"));
    email_->setPlaceholderText(QStringLiteral("user@domain.ru, обязательно"));

    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("Фамилия*"), lastName_);
    form->addRow(QStringLiteral("Имя*"), firstName_);
    form->addRow(QStringLiteral("Отчество"), patronymic_);
    form->addRow(QStringLiteral("Адрес"), address_);
    form->addRow(QStringLiteral("Дата рождения"), birthRow);
    form->addRow(QStringLiteral("Email*"), email_);
    form->addRow(QStringLiteral("Телефоны*"), phoneBox);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("Сохранить"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Отмена"));
    connect(buttons, &QDialogButtonBox::accepted, this, &ContactDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);

    if (existing) {
        result_ = *existing;
        lastName_->setText(q(existing->lastName));
        firstName_->setText(q(existing->firstName));
        patronymic_->setText(q(existing->patronymic));
        address_->setText(q(existing->address));
        email_->setText(q(existing->email));
        if (existing->birthDate) {
            hasBirth_->setChecked(true);
            birth_->setDate(QDate(existing->birthDate->year, existing->birthDate->month, existing->birthDate->day));
        }
        for (const auto& p : existing->phones) addPhoneRow(p.type, q(p.number));
    }
    if (phones_->rowCount() == 0) addPhoneRow();
}

void ContactDialog::addPhoneRow(pb::PhoneType type, const QString& number) {
    const int row = phones_->rowCount();
    phones_->insertRow(row);
    auto* combo = new QComboBox;
    for (pb::PhoneType t : {pb::PhoneType::Work, pb::PhoneType::Home, pb::PhoneType::Service})
        combo->addItem(q(pb::phoneTypeToLabel(t)), static_cast<int>(t));
    combo->setCurrentIndex(combo->findData(static_cast<int>(type)));
    phones_->setCellWidget(row, 0, combo);
    phones_->setItem(row, 1, new QTableWidgetItem(number));
    if (number.isEmpty()) phones_->editItem(phones_->item(row, 1));
}

void ContactDialog::removeSelectedPhone() {
    const int row = phones_->currentRow();
    if (row >= 0) phones_->removeRow(row);
}

pb::Contact ContactDialog::collect() const {
    pb::Contact c = result_;  // сохраняем id при редактировании
    c.lastName = s(lastName_->text());
    c.firstName = s(firstName_->text());
    c.patronymic = s(patronymic_->text());
    c.address = s(address_->text());
    c.email = s(email_->text());
    c.birthDate.reset();
    if (hasBirth_->isChecked()) {
        const QDate d = birth_->date();
        c.birthDate = pb::Date{d.year(), d.month(), d.day()};
    }
    c.phones.clear();
    for (int r = 0; r < phones_->rowCount(); ++r) {
        auto* combo = qobject_cast<QComboBox*>(phones_->cellWidget(r, 0));
        const QTableWidgetItem* item = phones_->item(r, 1);
        const QString number = item ? item->text().trimmed() : QString();
        if (number.isEmpty()) continue;  // пустые строки игнорируем
        const auto type = combo ? static_cast<pb::PhoneType>(combo->currentData().toInt()) : pb::PhoneType::Work;
        c.phones.push_back(pb::Phone{type, s(number)});
    }
    return c;
}

void ContactDialog::accept() {
    // Незавершённое редактирование ячейки с номером сохраняем, прежде чем читать данные.
    phones_->setCurrentItem(nullptr);

    pb::Contact c = collect();
    const auto errors = pb::validation::validateContact(c, pb::Date::today());
    if (!errors.empty()) {
        QStringList lines;
        for (const auto& e : errors) lines << QStringLiteral("• ") + q(e);
        QMessageBox::warning(this, QStringLiteral("Проверьте данные"), lines.join(QLatin1Char('\n')));
        return;
    }
    result_ = c;
    QDialog::accept();
}

}  // namespace pbgui
