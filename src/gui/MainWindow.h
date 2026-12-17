#pragma once

#include <QMainWindow>

#include "ContactBook.h"

class QLineEdit;
class QPushButton;
class QTableView;

namespace pbgui {

class ContactFilterProxy;
class ContactTableModel;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    // storageInfo — текст для строки состояния (где лежат данные).
    MainWindow(pb::ContactBook* book, const QString& storageInfo, QWidget* parent = nullptr);

    // Для автотестов.
    ContactTableModel* sourceModel() const { return model_; }
    ContactFilterProxy* proxyModel() const { return proxy_; }

private slots:
    void addContact();
    void editSelected();
    void deleteSelected();
    void updateButtons();

private:
    int selectedContactId() const;
    void selectContact(int id);
    void showError(const QString& title, const QString& text);

    pb::ContactBook* book_;
    ContactTableModel* model_;
    ContactFilterProxy* proxy_;
    QTableView* view_;
    QList<QLineEdit*> searchEdits_;
    QPushButton* editButton_;
    QPushButton* deleteButton_;
};

}  // namespace pbgui
