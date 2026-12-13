#pragma once

#include <string>
#include <vector>

#include "Contact.h"

namespace pb::validation {

// Результат проверки одного поля: нормализованное значение (без лишних пробелов)
// либо текст ошибки.
struct Result {
    bool ok = false;
    std::string value;
    std::string error;
};

// Фамилия / имя / отчество. Только буквы, цифры, дефис, пробел;
// начинается с буквы, не начинается и не заканчивается дефисом.
// label — название поля для сообщения об ошибке.
Result validateName(const std::string& raw, const std::string& label);

// Телефон в одном из шести форматов (см. docs/ARCHITECTURE.md).
Result validatePhone(const std::string& raw);

// Email: латинские буквы и цифры @ домен из латинских букв и цифр (метки через точку).
// Пробелы вокруг и внутри символа @ удаляются.
Result validateEmail(const std::string& raw);

// Дата рождения "ДД.ММ.ГГГГ": месяц 1-12, день 1..число дней в месяце
// (с учётом високосных лет), строго раньше `today`.
struct DateResult {
    bool ok = false;
    Date value;
    std::string error;
};
DateResult validateBirthDate(const std::string& raw, const Date& today);

// Адрес — произвольный текст, удаляются только крайние пробелы.
std::string normalizeAddress(const std::string& raw);

// Проверка и нормализация контакта целиком. Обязательные поля:
// имя, фамилия, email, минимум один телефон. Отчество, адрес и дата рождения необязательны,
// но если заполнены — проверяются.
// Возвращает список ошибок (пустой — всё в порядке). Контакт `c` при этом
// заменяется нормализованными значениями.
std::vector<std::string> validateContact(Contact& c, const Date& today);

}  // namespace pb::validation
