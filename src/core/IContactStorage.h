#pragma once

#include <vector>

#include "Contact.h"

namespace pb {

// Абстрактное хранилище контактов. Реализации: файл, PostgreSQL.
class IContactStorage {
public:
    virtual ~IContactStorage() = default;

    // Читает все контакты. Если данных ещё нет — возвращает пустой список.
    // При ошибке бросает std::runtime_error.
    virtual std::vector<Contact> load() = 0;

    // Полностью заменяет сохранённые данные переданным списком.
    // При ошибке бросает std::runtime_error.
    virtual void save(const std::vector<Contact>& contacts) = 0;
};

}  // namespace pb
