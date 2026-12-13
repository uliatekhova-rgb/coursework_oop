#include "ContactBook.h"

#include <algorithm>

#include "Utf8.h"
#include "Validation.h"

namespace pb {

ContactBook::ContactBook(std::unique_ptr<IContactStorage> storage) : storage_(std::move(storage)) {}

void ContactBook::load() {
    contacts_ = storage_->load();
    nextId_ = 1;
    for (const auto& c : contacts_) nextId_ = std::max(nextId_, c.id + 1);
}

const Contact* ContactBook::find(int id) const {
    for (const auto& c : contacts_) {
        if (c.id == id) return &c;
    }
    return nullptr;
}

OperationResult ContactBook::add(Contact contact) {
    OperationResult r;
    r.errors = validation::validateContact(contact, Date::today());
    if (!r.ok()) return r;
    contact.id = nextId_;
    r.id = contact.id;
    auto backup = contacts_;
    contacts_.push_back(std::move(contact));
    persistOrRollback(backup);
    ++nextId_;
    return r;
}

OperationResult ContactBook::update(int id, Contact contact) {
    OperationResult r;
    auto it = std::find_if(contacts_.begin(), contacts_.end(), [id](const Contact& c) { return c.id == id; });
    if (it == contacts_.end()) {
        r.errors.push_back("Контакт с id " + std::to_string(id) + " не найден");
        return r;
    }
    r.errors = validation::validateContact(contact, Date::today());
    if (!r.ok()) return r;
    contact.id = id;
    r.id = id;
    auto backup = contacts_;
    *it = std::move(contact);
    persistOrRollback(backup);
    return r;
}

bool ContactBook::remove(int id) {
    auto it = std::find_if(contacts_.begin(), contacts_.end(), [id](const Contact& c) { return c.id == id; });
    if (it == contacts_.end()) return false;
    auto backup = contacts_;
    contacts_.erase(it);
    persistOrRollback(backup);
    return true;
}

std::vector<Contact> ContactBook::sorted(Field field, bool ascending) const {
    std::vector<Contact> result = contacts_;
    auto key = [field](const Contact& c) {
        if (field == Field::BirthDate) {
            return c.birthDate ? c.birthDate->toIso() : std::string();  // пустые даты — в начало
        }
        return toLowerUtf8(fieldText(c, field));
    };
    std::stable_sort(result.begin(), result.end(), [&](const Contact& a, const Contact& b) {
        return ascending ? key(a) < key(b) : key(b) < key(a);
    });
    return result;
}

bool ContactBook::matches(const Contact& c, const SearchCriteria& criteria) {
    for (const auto& [field, needle] : criteria) {
        std::string n = toLowerUtf8(trim(needle));
        if (n.empty()) continue;  // пустое поле поиска не ограничивает выборку
        if (toLowerUtf8(fieldText(c, field)).find(n) == std::string::npos) return false;
    }
    return true;
}

std::vector<Contact> ContactBook::search(const SearchCriteria& criteria) const {
    std::vector<Contact> result;
    for (const auto& c : contacts_) {
        if (matches(c, criteria)) result.push_back(c);
    }
    return result;
}

// Если запись в хранилище не удалась, возвращаем список в прежнее состояние и пробрасываем ошибку,
// чтобы данные в памяти не расходились с сохранёнными.
void ContactBook::persistOrRollback(const std::vector<Contact>& backup) {
    try {
        storage_->save(contacts_);
    } catch (...) {
        contacts_ = backup;
        throw;
    }
}

}  // namespace pb
