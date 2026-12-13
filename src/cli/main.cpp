// Консольный телефонный справочник (задача 1, без Qt). Данные хранятся в файле.
// Запуск: phonebook_cli [путь_к_файлу]   (по умолчанию contacts.tsv)

#include <iostream>
#include <memory>
#include <sstream>
#include <string>

#include "ContactBook.h"
#include "FileContactStorage.h"
#include "Utf8.h"
#include "Validation.h"

using namespace pb;

namespace {

std::string readLine(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string s;
    if (!std::getline(std::cin, s)) {
        std::cout << "\nВвод завершён.\n";
        std::exit(0);
    }
    return s;
}

// Спрашивает значение, пока оно не пройдёт проверку.
// Если current не пустой, пустой ввод оставляет текущее значение.
std::string askName(const std::string& label, bool required, const std::string& current = "") {
    while (true) {
        std::string suffix = current.empty() ? "" : " [" + current + "]";
        std::string in = readLine(label + suffix + ": ");
        if (trim(in).empty()) {
            if (!current.empty()) return current;
            if (!required) return "";
        }
        auto r = validation::validateName(in, label);
        if (r.ok) return r.value;
        std::cout << "  Ошибка: " << r.error << "\n";
    }
}

std::string askEmail(const std::string& current = "") {
    while (true) {
        std::string suffix = current.empty() ? "" : " [" + current + "]";
        std::string in = readLine("Email" + suffix + ": ");
        if (trim(in).empty() && !current.empty()) return current;
        auto r = validation::validateEmail(in);
        if (r.ok) return r.value;
        std::cout << "  Ошибка: " << r.error << "\n";
    }
}

std::optional<Date> askDate(const std::optional<Date>& current = std::nullopt) {
    while (true) {
        std::string suffix = current ? " [" + current->toString() + "]" : "";
        std::string in = readLine("Дата рождения ДД.ММ.ГГГГ (Enter — пропустить/оставить)" + suffix + ": ");
        if (trim(in).empty()) return current;
        auto r = validation::validateBirthDate(in, Date::today());
        if (r.ok) return r.value;
        std::cout << "  Ошибка: " << r.error << "\n";
    }
}

PhoneType askPhoneType() {
    while (true) {
        std::string in = trim(readLine("  Тип номера (1 — рабочий, 2 — домашний, 3 — служебный): "));
        if (in == "1") return PhoneType::Work;
        if (in == "2") return PhoneType::Home;
        if (in == "3") return PhoneType::Service;
        std::cout << "  Введите 1, 2 или 3\n";
    }
}

Phone askPhone() {
    PhoneType type = askPhoneType();
    while (true) {
        std::string in = readLine("  Номер: ");
        auto r = validation::validatePhone(in);
        if (r.ok) return Phone{type, r.value};
        std::cout << "  Ошибка: " << r.error << "\n";
    }
}

void printContact(const Contact& c) {
    std::cout << "#" << c.id << "  " << c.lastName << " " << c.firstName;
    if (!c.patronymic.empty()) std::cout << " " << c.patronymic;
    std::cout << "\n    email: " << c.email;
    if (c.birthDate) std::cout << "   дата рождения: " << c.birthDate->toString();
    if (!c.address.empty()) std::cout << "\n    адрес: " << c.address;
    for (const auto& p : c.phones) std::cout << "\n    " << phoneTypeToLabel(p.type) << ": " << p.number;
    std::cout << "\n";
}

void printList(const std::vector<Contact>& list) {
    if (list.empty()) {
        std::cout << "(пусто)\n";
        return;
    }
    for (const auto& c : list) printContact(c);
}

void editPhones(std::vector<Phone>& phones) {
    while (true) {
        std::cout << "Телефоны:\n";
        for (size_t i = 0; i < phones.size(); ++i) {
            std::cout << "  " << i + 1 << ") " << phoneTypeToLabel(phones[i].type) << ": " << phones[i].number << "\n";
        }
        std::string cmd = trim(readLine("Телефоны: [a] добавить, [d] удалить, Enter — готово: "));
        if (cmd.empty()) {
            if (phones.empty()) {
                std::cout << "  Нужен хотя бы один номер\n";
                continue;
            }
            return;
        }
        if (cmd == "a") {
            phones.push_back(askPhone());
        } else if (cmd == "d") {
            if (phones.size() <= 1) {
                std::cout << "  Нельзя удалить единственный номер\n";
                continue;
            }
            try {
                size_t n = std::stoul(readLine("  Номер строки для удаления: "));
                if (n >= 1 && n <= phones.size()) phones.erase(phones.begin() + (n - 1));
                else std::cout << "  Нет такой строки\n";
            } catch (...) {
                std::cout << "  Нужно число\n";
            }
        }
    }
}

int askId() {
    try {
        return std::stoi(readLine("id контакта: "));
    } catch (...) {
        return -1;
    }
}

void report(const OperationResult& r) {
    if (r.ok()) {
        std::cout << "Сохранено (id " << r.id << ").\n";
        return;
    }
    std::cout << "Не сохранено:\n";
    for (const auto& e : r.errors) std::cout << "  - " << e << "\n";
}

void addContact(ContactBook& book) {
    Contact c;
    c.lastName = askName("Фамилия", true);
    c.firstName = askName("Имя", true);
    c.patronymic = askName("Отчество (Enter — пропустить)", false);
    c.address = trim(readLine("Адрес (Enter — пропустить): "));
    c.birthDate = askDate();
    c.email = askEmail();
    std::cout << "Первый номер телефона:\n";
    c.phones.push_back(askPhone());
    std::cout << "Можно добавить ещё номера.\n";
    editPhones(c.phones);
    report(book.add(c));
}

void editContact(ContactBook& book) {
    const Contact* cur = book.find(askId());
    if (!cur) {
        std::cout << "Контакт не найден.\n";
        return;
    }
    Contact c = *cur;
    std::cout << "Enter оставляет текущее значение.\n";
    c.lastName = askName("Фамилия", true, c.lastName);
    c.firstName = askName("Имя", true, c.firstName);
    c.patronymic = askName("Отчество", false, c.patronymic);
    std::string addr = readLine("Адрес [" + c.address + "] (Enter — оставить, '-' — очистить): ");
    if (trim(addr) == "-") c.address.clear();
    else if (!trim(addr).empty()) c.address = trim(addr);
    c.birthDate = askDate(c.birthDate);
    c.email = askEmail(c.email);
    editPhones(c.phones);
    report(book.update(c.id, c));
}

Field askField() {
    std::cout << "Поле: 1 фамилия, 2 имя, 3 отчество, 4 адрес, 5 дата рождения, 6 email, 7 телефон\n";
    static const Field fields[] = {Field::LastName, Field::FirstName, Field::Patronymic, Field::Address,
                                   Field::BirthDate, Field::Email, Field::Phones};
    while (true) {
        std::string in = trim(readLine("Номер поля: "));
        if (in.size() == 1 && in[0] >= '1' && in[0] <= '7') return fields[in[0] - '1'];
        std::cout << "  Введите число от 1 до 7\n";
    }
}

void sortContacts(ContactBook& book) {
    Field f = askField();
    bool asc = trim(readLine("По возрастанию? [Y/n]: ")) != "n";
    printList(book.sorted(f, asc));
}

void searchContacts(ContactBook& book) {
    SearchCriteria criteria;
    std::cout << "Поиск по нескольким полям: вводите поля по одному (Enter — закончить), контакт должен подходить всем.\n";
    while (true) {
        std::string in = trim(readLine("Добавить поле поиска? [y/Enter — искать]: "));
        if (in != "y") break;
        Field f = askField();
        criteria[f] = readLine("Искомая подстрока в поле «" + fieldLabel(f) + "»: ");
    }
    printList(book.search(criteria));
}

}  // namespace

int main(int argc, char** argv) {
    std::string path = argc > 1 ? argv[1] : "contacts.tsv";
    ContactBook book(std::make_unique<FileContactStorage>(path));
    try {
        book.load();
    } catch (const std::exception& e) {
        std::cerr << "Ошибка загрузки: " << e.what() << "\n";
        return 1;
    }
    std::cout << "Телефонный справочник. Файл данных: " << path << "\n";

    while (true) {
        std::cout << "\n1 — список  2 — добавить  3 — изменить  4 — удалить  5 — сортировка  6 — поиск  0 — выход\n";
        std::string cmd = trim(readLine("> "));
        try {
            if (cmd == "1") printList(book.contacts());
            else if (cmd == "2") addContact(book);
            else if (cmd == "3") editContact(book);
            else if (cmd == "4") std::cout << (book.remove(askId()) ? "Удалено.\n" : "Контакт не найден.\n");
            else if (cmd == "5") sortContacts(book);
            else if (cmd == "6") searchContacts(book);
            else if (cmd == "0") return 0;
            else std::cout << "Неизвестная команда\n";
        } catch (const std::exception& e) {
            std::cerr << "Ошибка: " << e.what() << "\n";
        }
    }
}
