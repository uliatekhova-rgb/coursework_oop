#include "MainWindow.h"

#include <stdexcept>

#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QStatusBar>
#include <QTableView>
#include <QVBoxLayout>

#include "ContactDialog.h"
#include "ContactFilterProxy.h"
#include "ContactTableModel.h"

namespace pbgui {

MainWindow::MainWindow(pb::ContactBook* book, const QString& storageInfo, QWidget* parent)
    : QMainWindow(parent), book_(book) {
    setWindowTitle(QStringLiteral("Телефонный справочник"));
    resize(1100, 560);

    model_ = new ContactTableModel(book_, this);
    proxy_ = new ContactFilterProxy(this);
    proxy_->setSourceModel(model_);

    // Поиск по нескольким полям: по одному полю ввода над каждым столбцом.
    auto* searchBox = new QGroupBox(QStringLiteral("Поиск (контакт должен подходить под все заполненные поля)"));
    auto* searchLayout = new QGridLayout(searchBox);
    const auto& cols = ContactTableModel::columns();
    for (int i = 0; i < static_cast<int>(cols.size()); ++i) {
        auto* label = new QLabel(QString::fromUtf8(pb::fieldLabel(cols[static_cast<size_t>(i)]).c_str()));
        auto* edit = new QLineEdit;
        edit->setClearButtonEnabled(true);
        searchEdits_ << edit;
        searchLayout->addWidget(label, 0, i);
        searchLayout->addWidget(edit, 1, i);
        connect(edit, &QLineEdit::textChanged, this, [this, i](const QString& text) { proxy_->setColumnFilter(i, text); });
    }

    view_ = new QTableView;
    view_->setModel(proxy_);
    view_->setSortingEnabled(true);  // сортировка по клику на заголовок столбца
    view_->setSelectionBehavior(QAbstractItemView::SelectRows);
    view_->setSelectionMode(QAbstractItemView::SingleSelection);
    view_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    view_->setAlternatingRowColors(true);
    view_->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    view_->horizontalHeader()->setStretchLastSection(true);
    view_->verticalHeader()->hide();
    view_->sortByColumn(0, Qt::AscendingOrder);
    // Телефонов может быть несколько — колонке нужно больше места, чем остальным.
    for (int i = 0; i < static_cast<int>(cols.size()) - 1; ++i)
        view_->setColumnWidth(i, i == 5 ? 340 : (i == 4 ? 190 : 120));

    auto* addButton = new QPushButton(QStringLiteral("Добавить"));
    editButton_ = new QPushButton(QStringLiteral("Изменить"));
    deleteButton_ = new QPushButton(QStringLiteral("Удалить"));
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(addButton);
    buttons->addWidget(editButton_);
    buttons->addWidget(deleteButton_);
    buttons->addStretch();

    auto* central = new QWidget;
    auto* layout = new QVBoxLayout(central);
    layout->addWidget(searchBox);
    layout->addWidget(view_, 1);
    layout->addLayout(buttons);
    setCentralWidget(central);

    statusBar()->showMessage(storageInfo);

    connect(addButton, &QPushButton::clicked, this, &MainWindow::addContact);
    connect(editButton_, &QPushButton::clicked, this, &MainWindow::editSelected);
    connect(deleteButton_, &QPushButton::clicked, this, &MainWindow::deleteSelected);
    connect(view_, &QTableView::doubleClicked, this, [this](const QModelIndex&) { editSelected(); });
    connect(view_->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this] { updateButtons(); });
    auto* delKey = new QShortcut(QKeySequence::Delete, view_);
    connect(delKey, &QShortcut::activated, this, &MainWindow::deleteSelected);

    updateButtons();
}

int MainWindow::selectedContactId() const {
    const QModelIndexList rows = view_->selectionModel()->selectedRows();
    if (rows.isEmpty()) return -1;
    return proxy_->data(rows.first(), ContactTableModel::ContactIdRole).toInt();
}

void MainWindow::selectContact(int id) {
    for (int r = 0; r < proxy_->rowCount(); ++r) {
        const QModelIndex idx = proxy_->index(r, 0);
        if (proxy_->data(idx, ContactTableModel::ContactIdRole).toInt() == id) {
            view_->selectRow(r);
            view_->scrollTo(idx);
            return;
        }
    }
}

void MainWindow::updateButtons() {
    const bool has = selectedContactId() >= 0;
    editButton_->setEnabled(has);
    deleteButton_->setEnabled(has);
}

void MainWindow::showError(const QString& title, const QString& text) {
    QMessageBox::critical(this, title, text);
}

void MainWindow::addContact() {
    ContactDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted) return;
    try {
        const pb::OperationResult r = book_->add(dlg.contact());
        model_->reload();
        if (!r.ok()) return;  // диалог уже проверил данные; сюда не попадаем
        selectContact(r.id);
    } catch (const std::exception& e) {
        model_->reload();
        showError(QStringLiteral("Не удалось сохранить"), QString::fromUtf8(e.what()));
    }
}

void MainWindow::editSelected() {
    const int id = selectedContactId();
    const pb::Contact* current = id >= 0 ? book_->find(id) : nullptr;
    if (!current) return;
    ContactDialog dlg(this, current);
    if (dlg.exec() != QDialog::Accepted) return;
    try {
        book_->update(id, dlg.contact());
        model_->reload();
        selectContact(id);
    } catch (const std::exception& e) {
        model_->reload();
        showError(QStringLiteral("Не удалось сохранить"), QString::fromUtf8(e.what()));
    }
}

void MainWindow::deleteSelected() {
    const int id = selectedContactId();
    const pb::Contact* c = id >= 0 ? book_->find(id) : nullptr;
    if (!c) return;
    const QString name = QString::fromUtf8((c->lastName + " " + c->firstName).c_str());
    const auto answer = QMessageBox::question(this, QStringLiteral("Удаление"), QStringLiteral("Удалить контакт «%1»?").arg(name));
    if (answer != QMessageBox::Yes) return;
    try {
        book_->remove(id);
        model_->reload();
    } catch (const std::exception& e) {
        model_->reload();
        showError(QStringLiteral("Не удалось удалить"), QString::fromUtf8(e.what()));
    }
}

}  // namespace pbgui
