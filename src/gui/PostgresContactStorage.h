#pragma once

#include <QSqlDatabase>
#include <QString>

#include "AppConfig.h"
#include "IContactStorage.h"

namespace pbgui {

// Хранение контактов в PostgreSQL через QtSql (драйвер QPSQL).
// Таблицы создаются автоматически (см. также docs/schema.sql):
//   contacts(id, last_name, first_name, patronymic, address, birth_date, email)
//   phones(id, contact_id -> contacts, phone_type, number)
class PostgresContactStorage : public pb::IContactStorage {
public:
    explicit PostgresContactStorage(PostgresParams params);
    ~PostgresContactStorage() override;

    std::vector<pb::Contact> load() override;
    void save(const std::vector<pb::Contact>& contacts) override;

private:
    QSqlDatabase open();
    static void ensureSchema(QSqlDatabase& db);

    PostgresParams params_;
    QString connectionName_;
};

}  // namespace pbgui
