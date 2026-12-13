#pragma once

#include <optional>
#include <string>
#include <vector>

#include "Date.h"

namespace pb {

enum class PhoneType { Work, Home, Service };

std::string phoneTypeToKey(PhoneType t);      // "work" | "home" | "service"
std::string phoneTypeToLabel(PhoneType t);    // "рабочий" | "домашний" | "служебный"
std::optional<PhoneType> phoneTypeFromKey(const std::string& key);

struct Phone {
    PhoneType type = PhoneType::Work;
    std::string number;

    bool operator==(const Phone& o) const { return type == o.type && number == o.number; }
};

// Все строки хранятся в UTF-8.
struct Contact {
    int id = 0;
    std::string firstName;
    std::string lastName;
    std::string patronymic;
    std::string address;
    std::optional<Date> birthDate;
    std::string email;
    std::vector<Phone> phones;
};

// Поля, по которым можно сортировать и искать.
enum class Field { LastName, FirstName, Patronymic, Address, BirthDate, Email, Phones };

std::string fieldLabel(Field f);
// Текстовое представление поля (для таблицы, поиска и сортировки).
std::string fieldText(const Contact& c, Field f);

}  // namespace pb
