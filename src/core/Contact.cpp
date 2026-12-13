#include "Contact.h"

namespace pb {

std::string phoneTypeToKey(PhoneType t) {
    switch (t) {
        case PhoneType::Work: return "work";
        case PhoneType::Home: return "home";
        case PhoneType::Service: return "service";
    }
    return "work";
}

std::string phoneTypeToLabel(PhoneType t) {
    switch (t) {
        case PhoneType::Work: return "рабочий";
        case PhoneType::Home: return "домашний";
        case PhoneType::Service: return "служебный";
    }
    return "рабочий";
}

std::optional<PhoneType> phoneTypeFromKey(const std::string& key) {
    if (key == "work") return PhoneType::Work;
    if (key == "home") return PhoneType::Home;
    if (key == "service") return PhoneType::Service;
    return std::nullopt;
}

std::string fieldLabel(Field f) {
    switch (f) {
        case Field::LastName: return "Фамилия";
        case Field::FirstName: return "Имя";
        case Field::Patronymic: return "Отчество";
        case Field::Address: return "Адрес";
        case Field::BirthDate: return "Дата рождения";
        case Field::Email: return "Email";
        case Field::Phones: return "Телефоны";
    }
    return {};
}

std::string fieldText(const Contact& c, Field f) {
    switch (f) {
        case Field::LastName: return c.lastName;
        case Field::FirstName: return c.firstName;
        case Field::Patronymic: return c.patronymic;
        case Field::Address: return c.address;
        case Field::BirthDate: return c.birthDate ? c.birthDate->toString() : std::string();
        case Field::Email: return c.email;
        case Field::Phones: {
            std::string s;
            for (const auto& p : c.phones) {
                if (!s.empty()) s += ", ";
                s += p.number;
            }
            return s;
        }
    }
    return {};
}

}  // namespace pb
