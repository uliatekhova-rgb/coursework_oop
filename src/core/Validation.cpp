#include "Validation.h"

#include <regex>

#include "Utf8.h"

namespace pb::validation {

namespace {

// Латиница и кириллица (А-я, Ё, ё).
#define PB_LETTER L"A-Za-zА-яЁё"

// Начинается с буквы; дальше буквы, цифры, дефис, пробел; последний символ не дефис и не пробел.
const std::wregex& nameRegex() {
    static const std::wregex re(L"^[" PB_LETTER L"](?:[" PB_LETTER L"0-9 \\-]*[" PB_LETTER L"0-9])?$");
    return re;
}

const std::wregex& phoneRegex() {
    static const std::wregex re(L"^(?:\\+7|8)(?:\\d{10}|\\(\\d{3}\\)\\d{7}|\\(\\d{3}\\)\\d{3}-\\d{2}-\\d{2})$");
    return re;
}

const std::wregex& emailRegex() {
    static const std::wregex re(L"^[A-Za-z0-9]+@[A-Za-z0-9]+(?:\\.[A-Za-z0-9]+)*$");
    return re;
}

const std::wregex& dateRegex() {
    static const std::wregex re(L"^(\\d{1,2})\\.(\\d{1,2})\\.(\\d{4})$");
    return re;
}

Result fail(const std::string& msg) {
    Result r;
    r.ok = false;
    r.error = msg;
    return r;
}

Result success(const std::string& value) {
    Result r;
    r.ok = true;
    r.value = value;
    return r;
}

}  // namespace

Result validateName(const std::string& raw, const std::string& label) {
    std::string v = trim(raw);
    if (v.empty()) return fail(label + ": поле не может быть пустым");
    if (!std::regex_match(utf8ToWide(v), nameRegex())) {
        return fail(label + ": допустимы буквы, цифры, дефис и пробел; значение должно начинаться с буквы и не должно "
                            "заканчиваться дефисом");
    }
    return success(v);
}

Result validatePhone(const std::string& raw) {
    std::string v = trim(raw);
    if (v.empty()) return fail("Телефон: поле не может быть пустым");
    if (!std::regex_match(utf8ToWide(v), phoneRegex())) {
        return fail("Телефон: ожидается формат +78121234567, 88121234567, +7(812)1234567, 8(812)1234567, "
                    "+7(812)123-45-67 или 8(812)123-45-67");
    }
    return success(v);
}

Result validateEmail(const std::string& raw) {
    std::string v = trim(raw);
    if (v.empty()) return fail("Email: поле не может быть пустым");
    // Убираем пробелы вокруг символа @.
    auto at = v.find('@');
    if (at != std::string::npos) {
        v = trim(v.substr(0, at)) + "@" + trim(v.substr(at + 1));
    }
    if (!std::regex_match(utf8ToWide(v), emailRegex())) {
        return fail("Email: ожидается вид user@domain.ru (латинские буквы и цифры, один символ @)");
    }
    return success(v);
}

DateResult validateBirthDate(const std::string& raw, const Date& today) {
    DateResult r;
    std::wstring w = utf8ToWide(trim(raw));
    std::wsmatch m;
    if (!std::regex_match(w, m, dateRegex())) {
        r.error = "Дата рождения: ожидается формат ДД.ММ.ГГГГ";
        return r;
    }
    Date d{std::stoi(m[3].str()), std::stoi(m[2].str()), std::stoi(m[1].str())};
    if (d.month < 1 || d.month > 12) {
        r.error = "Дата рождения: месяц должен быть от 1 до 12";
        return r;
    }
    int maxDay = Date::daysInMonth(d.year, d.month);
    if (d.day < 1 || d.day > maxDay) {
        r.error = "Дата рождения: в этом месяце дней от 1 до " + std::to_string(maxDay);
        return r;
    }
    if (!(d < today)) {
        r.error = "Дата рождения: должна быть раньше текущей даты";
        return r;
    }
    r.ok = true;
    r.value = d;
    return r;
}

std::string normalizeAddress(const std::string& raw) {
    return trim(raw);
}

std::vector<std::string> validateContact(Contact& c, const Date& today) {
    std::vector<std::string> errors;

    auto name = [&](std::string& field, const std::string& label, bool required) {
        if (!required && trim(field).empty()) {
            field.clear();
            return;
        }
        Result r = validateName(field, label);
        if (r.ok) field = r.value;
        else errors.push_back(r.error);
    };
    name(c.lastName, "Фамилия", true);
    name(c.firstName, "Имя", true);
    name(c.patronymic, "Отчество", false);

    Result e = validateEmail(c.email);
    if (e.ok) c.email = e.value;
    else errors.push_back(e.error);

    c.address = normalizeAddress(c.address);

    if (c.phones.empty()) {
        errors.push_back("Телефон: нужен хотя бы один номер");
    }
    for (auto& p : c.phones) {
        Result r = validatePhone(p.number);
        if (r.ok) p.number = r.value;
        else errors.push_back(r.error);
    }

    if (c.birthDate) {
        // Дату уже проверили при разборе; повторно сверяем с текущей.
        if (c.birthDate->month < 1 || c.birthDate->month > 12 || c.birthDate->day < 1 ||
            c.birthDate->day > Date::daysInMonth(c.birthDate->year, c.birthDate->month)) {
            errors.push_back("Дата рождения: некорректная дата");
        } else if (!(*c.birthDate < today)) {
            errors.push_back("Дата рождения: должна быть раньше текущей даты");
        }
    }
    return errors;
}

}  // namespace pb::validation
