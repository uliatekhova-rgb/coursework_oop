#include "PostgresContactStorage.h"

#include <atomic>
#include <cstdio>
#include <stdexcept>
#include <unordered_map>

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace pbgui {

namespace {

std::runtime_error sqlError(const QString& what, const QSqlError& e) {
    return std::runtime_error((what + QStringLiteral(": ") + e.text()).toStdString());
}

void run(QSqlQuery& q, const QString& sql) {
    if (!q.exec(sql)) throw sqlError(QStringLiteral("Ошибка SQL"), q.lastError());
}

QString fromUtf8(const std::string& s) {
    return QString::fromUtf8(s.data(), static_cast<int>(s.size()));
}

std::string toUtf8(const QString& s) {
    const QByteArray b = s.toUtf8();
    return std::string(b.constData(), static_cast<size_t>(b.size()));
}

}  // namespace

PostgresContactStorage::PostgresContactStorage(PostgresParams params) : params_(std::move(params)) {
    static std::atomic<int> counter{0};
    connectionName_ = QStringLiteral("phonebook_pg_%1").arg(++counter);
}

PostgresContactStorage::~PostgresContactStorage() {
    {
        QSqlDatabase db = QSqlDatabase::database(connectionName_, false);
        if (db.isValid() && db.isOpen()) db.close();
    }
    QSqlDatabase::removeDatabase(connectionName_);
}

QSqlDatabase PostgresContactStorage::open() {
    QSqlDatabase db = QSqlDatabase::contains(connectionName_) ? QSqlDatabase::database(connectionName_, false)
                                                               : QSqlDatabase::addDatabase(QStringLiteral("QPSQL"), connectionName_);
    if (!db.isOpen()) {
        db.setHostName(params_.host);
        db.setPort(params_.port);
        db.setDatabaseName(params_.database);
        db.setUserName(params_.user);
        db.setPassword(params_.password);
        if (!db.open()) throw sqlError(QStringLiteral("Не удалось подключиться к PostgreSQL"), db.lastError());
        ensureSchema(db);
    }
    return db;
}

void PostgresContactStorage::ensureSchema(QSqlDatabase& db) {
    QSqlQuery q(db);
    run(q, QStringLiteral("CREATE TABLE IF NOT EXISTS contacts ("
                          "id INTEGER PRIMARY KEY,"
                          "last_name TEXT NOT NULL,"
                          "first_name TEXT NOT NULL,"
                          "patronymic TEXT NOT NULL DEFAULT '',"
                          "address TEXT NOT NULL DEFAULT '',"
                          "birth_date DATE,"
                          "email TEXT NOT NULL)"));
    run(q, QStringLiteral("CREATE TABLE IF NOT EXISTS phones ("
                          "id SERIAL PRIMARY KEY,"
                          "contact_id INTEGER NOT NULL REFERENCES contacts(id) ON DELETE CASCADE,"
                          "phone_type TEXT NOT NULL CHECK (phone_type IN ('work','home','service')),"
                          "number TEXT NOT NULL)"));
    run(q, QStringLiteral("CREATE INDEX IF NOT EXISTS phones_contact_idx ON phones(contact_id)"));
}

std::vector<pb::Contact> PostgresContactStorage::load() {
    QSqlDatabase db = open();
    std::vector<pb::Contact> result;
    std::unordered_map<int, size_t> index;

    QSqlQuery q(db);
    run(q, QStringLiteral("SELECT id, last_name, first_name, patronymic, address, "
                          "to_char(birth_date, 'YYYY-MM-DD'), email FROM contacts ORDER BY id"));
    while (q.next()) {
        pb::Contact c;
        c.id = q.value(0).toInt();
        c.lastName = toUtf8(q.value(1).toString());
        c.firstName = toUtf8(q.value(2).toString());
        c.patronymic = toUtf8(q.value(3).toString());
        c.address = toUtf8(q.value(4).toString());
        const QString birth = q.value(5).toString();
        if (!birth.isEmpty()) {
            pb::Date d;
            if (std::sscanf(birth.toLatin1().constData(), "%d-%d-%d", &d.year, &d.month, &d.day) == 3) c.birthDate = d;
        }
        c.email = toUtf8(q.value(6).toString());
        index[c.id] = result.size();
        result.push_back(std::move(c));
    }

    QSqlQuery p(db);
    run(p, QStringLiteral("SELECT contact_id, phone_type, number FROM phones ORDER BY id"));
    while (p.next()) {
        auto it = index.find(p.value(0).toInt());
        if (it == index.end()) continue;
        auto type = pb::phoneTypeFromKey(toUtf8(p.value(1).toString()));
        if (!type) continue;
        result[it->second].phones.push_back(pb::Phone{*type, toUtf8(p.value(2).toString())});
    }
    return result;
}

void PostgresContactStorage::save(const std::vector<pb::Contact>& contacts) {
    QSqlDatabase db = open();
    if (!db.transaction()) throw sqlError(QStringLiteral("Не удалось начать транзакцию"), db.lastError());
    try {
        QSqlQuery q(db);
        run(q, QStringLiteral("DELETE FROM phones"));
        run(q, QStringLiteral("DELETE FROM contacts"));

        QSqlQuery insContact(db);
        insContact.prepare(QStringLiteral("INSERT INTO contacts (id, last_name, first_name, patronymic, address, birth_date, email) "
                                          "VALUES (?, ?, ?, ?, ?, CAST(? AS date), ?)"));
        QSqlQuery insPhone(db);
        insPhone.prepare(QStringLiteral("INSERT INTO phones (contact_id, phone_type, number) VALUES (?, ?, ?)"));

        for (const pb::Contact& c : contacts) {
            insContact.addBindValue(c.id);
            insContact.addBindValue(fromUtf8(c.lastName));
            insContact.addBindValue(fromUtf8(c.firstName));
            insContact.addBindValue(fromUtf8(c.patronymic));
            insContact.addBindValue(fromUtf8(c.address));
            insContact.addBindValue(c.birthDate ? QVariant(fromUtf8(c.birthDate->toIso())) : QVariant());  // NULL
            insContact.addBindValue(fromUtf8(c.email));
            if (!insContact.exec()) throw sqlError(QStringLiteral("Ошибка записи контакта"), insContact.lastError());

            for (const pb::Phone& ph : c.phones) {
                insPhone.addBindValue(c.id);
                insPhone.addBindValue(fromUtf8(pb::phoneTypeToKey(ph.type)));
                insPhone.addBindValue(fromUtf8(ph.number));
                if (!insPhone.exec()) throw sqlError(QStringLiteral("Ошибка записи телефона"), insPhone.lastError());
            }
        }
        if (!db.commit()) throw sqlError(QStringLiteral("Не удалось подтвердить транзакцию"), db.lastError());
    } catch (...) {
        db.rollback();
        throw;
    }
}

}  // namespace pbgui
