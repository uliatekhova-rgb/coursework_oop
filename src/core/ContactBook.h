#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "Contact.h"
#include "IContactStorage.h"

namespace pb {

// Критерии поиска: поле -> подстрока. Контакт подходит, если подходят ВСЕ критерии
// (поиск по нескольким полям сразу), регистр не учитывается.
using SearchCriteria = std::map<Field, std::string>;

// Результат операции изменения: пустой список ошибок означает успех.
struct OperationResult {
    std::vector<std::string> errors;
    int id = 0;  // id добавленного/изменённого контакта
    bool ok() const { return errors.empty(); }
};

// Бизнес-логика справочника. Хранит контакты в памяти, проверяет данные
// и после каждого изменения записывает их через IContactStorage.
class ContactBook {
public:
    explicit ContactBook(std::unique_ptr<IContactStorage> storage);

    // Загружает контакты из хранилища (бросает std::runtime_error при ошибке).
    void load();

    const std::vector<Contact>& contacts() const { return contacts_; }
    const Contact* find(int id) const;

    // Проверяет контакт (см. validation::validateContact), присваивает id и сохраняет.
    OperationResult add(Contact contact);
    // Заменяет контакт с данным id. Проверка та же.
    OperationResult update(int id, Contact contact);
    // Удаляет контакт; false, если такого id нет.
    bool remove(int id);

    // Копия списка, отсортированная по полю (без учёта регистра; даты — по календарю).
    std::vector<Contact> sorted(Field field, bool ascending = true) const;
    // Контакты, подходящие под все критерии.
    std::vector<Contact> search(const SearchCriteria& criteria) const;

    static bool matches(const Contact& c, const SearchCriteria& criteria);

private:
    void persistOrRollback(const std::vector<Contact>& backup);

    std::unique_ptr<IContactStorage> storage_;
    std::vector<Contact> contacts_;
    int nextId_ = 1;
};

}  // namespace pb
