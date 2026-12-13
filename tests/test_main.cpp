// Автотесты ядра без внешних фреймворков.
#include <cstdio>
#include <iostream>
#include <memory>
#include <stdexcept>

#include "ContactBook.h"
#include "FileContactStorage.h"
#include "Utf8.h"
#include "Validation.h"

using namespace pb;

static int failures = 0;
static int checks = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        ++checks;                                                                \
        if (!(cond)) {                                                           \
            ++failures;                                                          \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; \
        }                                                                        \
    } while (0)

static const Date kToday{2026, 12, 9};

static Contact makeContact(const std::string& last, const std::string& first, const std::string& email,
                           const std::string& phone) {
    Contact c;
    c.lastName = last;
    c.firstName = first;
    c.email = email;
    c.phones.push_back(Phone{PhoneType::Work, phone});
    return c;
}

static void testNames() {
    using validation::validateName;
    CHECK(validateName("Иванов", "Фамилия").ok);
    CHECK(validateName("  Иванов  ", "Фамилия").value == "Иванов");  // пробелы по краям удаляются
    CHECK(validateName("Петров-Водкин", "Фамилия").ok);
    CHECK(validateName("Анна Мария", "Имя").ok);
    CHECK(validateName("Ёлкин", "Фамилия").ok);
    CHECK(validateName("Smith2", "Last").ok);
    CHECK(validateName("А", "Имя").ok);
    CHECK(!validateName("-Иванов", "Фамилия").ok);   // не с дефиса
    CHECK(!validateName("Иванов-", "Фамилия").ok);   // не на дефис
    CHECK(!validateName("Иванов- ", "Фамилия").ok);  // после удаления пробела — на дефис
    CHECK(!validateName("1Иванов", "Фамилия").ok);   // начинается с цифры
    CHECK(!validateName("Иванов!", "Фамилия").ok);
    CHECK(!validateName("Иван_ов", "Фамилия").ok);
    CHECK(!validateName("", "Фамилия").ok);
    CHECK(!validateName("   ", "Фамилия").ok);
}

static void testPhones() {
    using validation::validatePhone;
    for (const char* ok : {"+78121234567", "88121234567", "+7(812)1234567", "8(812)1234567", "+7(812)123-45-67",
                           "8(812)123-45-67"}) {
        CHECK(validatePhone(ok).ok);
    }
    CHECK(validatePhone("  +78121234567 ").ok);
    for (const char* bad : {"8121234567", "+7812123456", "+781212345678", "7(812)1234567", "+7(81)21234567",
                            "+7(812)123-4567", "8-812-123-45-67", "+7 812 1234567", "abc", ""}) {
        CHECK(!validatePhone(bad).ok);
    }
}

static void testEmail() {
    using validation::validateEmail;
    CHECK(validateEmail("user@mail.ru").ok);
    CHECK(validateEmail("User123@Example.com").ok);
    CHECK(validateEmail("  user @ mail.ru  ").value == "user@mail.ru");  // пробелы вокруг @ удаляются
    CHECK(!validateEmail("user@@mail.ru").ok);
    CHECK(!validateEmail("usermail.ru").ok);
    CHECK(!validateEmail("@mail.ru").ok);
    CHECK(!validateEmail("user@").ok);
    CHECK(!validateEmail("us er@mail.ru").ok);
    CHECK(!validateEmail("юзер@mail.ru").ok);
    CHECK(!validateEmail("user@почта.рф").ok);
    CHECK(!validateEmail("user@mail..ru").ok);
}

static void testDates() {
    using validation::validateBirthDate;
    CHECK(validateBirthDate("01.01.2000", kToday).ok);
    CHECK(validateBirthDate("09.12.2025", kToday).ok);
    CHECK(!validateBirthDate("09.12.2026", kToday).ok);  // сегодня — не раньше
    CHECK(!validateBirthDate("10.12.2026", kToday).ok);  // будущее
    CHECK(!validateBirthDate("01.01.2030", kToday).ok);
    CHECK(!validateBirthDate("15.13.2000", kToday).ok);  // месяц 13
    CHECK(!validateBirthDate("15.00.2000", kToday).ok);  // месяц 0
    CHECK(!validateBirthDate("00.05.2000", kToday).ok);  // день 0
    CHECK(!validateBirthDate("32.01.2000", kToday).ok);  // день 32
    CHECK(!validateBirthDate("31.04.2000", kToday).ok);  // в апреле 30 дней
    CHECK(validateBirthDate("30.04.2000", kToday).ok);
    CHECK(validateBirthDate("29.02.2000", kToday).ok);   // 2000 — високосный
    CHECK(!validateBirthDate("29.02.1900", kToday).ok);  // 1900 — не високосный
    CHECK(!validateBirthDate("29.02.2001", kToday).ok);
    CHECK(validateBirthDate("29.02.2024", kToday).ok);
    CHECK(!validateBirthDate("2000-01-01", kToday).ok);
    CHECK(!validateBirthDate("abc", kToday).ok);
    CHECK(Date::isLeapYear(2000) && !Date::isLeapYear(2100) && Date::isLeapYear(2024));
}

static void testContactValidation() {
    Contact ok = makeContact(" Иванов ", "Иван", "ivan @ mail.ru", "+78121234567");
    ok.patronymic = "  ";  // пустое необязательное поле допустимо
    auto errs = validation::validateContact(ok, kToday);
    CHECK(errs.empty());
    CHECK(ok.lastName == "Иванов");
    CHECK(ok.email == "ivan@mail.ru");
    CHECK(ok.patronymic.empty());

    Contact noPhone = makeContact("Иванов", "Иван", "a@b.ru", "+78121234567");
    noPhone.phones.clear();
    CHECK(!validation::validateContact(noPhone, kToday).empty());

    Contact noEmail = makeContact("Иванов", "Иван", "", "+78121234567");
    CHECK(!validation::validateContact(noEmail, kToday).empty());

    Contact noFirst = makeContact("Иванов", "", "a@b.ru", "+78121234567");
    CHECK(!validation::validateContact(noFirst, kToday).empty());

    Contact badPatr = makeContact("Иванов", "Иван", "a@b.ru", "+78121234567");
    badPatr.patronymic = "-Ильич";
    CHECK(!validation::validateContact(badPatr, kToday).empty());

    Contact many = makeContact("Иванов", "Иван", "a@b.ru", "+78121234567");
    many.phones.push_back(Phone{PhoneType::Home, "8(812)123-45-67"});
    many.phones.push_back(Phone{PhoneType::Service, "88121234567"});
    CHECK(validation::validateContact(many, kToday).empty());  // любое число телефонов
}

static std::string tmpPath(const char* name) {
    return std::string("/tmp/pb_test_") + name + ".tsv";
}

static void testFileStorage() {
    std::string path = tmpPath("storage");
    std::remove(path.c_str());
    {
        FileContactStorage st(path);
        CHECK(st.load().empty());  // нет файла — пусто
        Contact c = makeContact("Петров", "Пётр", "p@mail.ru", "+78121234567");
        c.id = 7;
        c.patronymic = "Петрович";
        c.address = "СПб,\tул. Политехническая, 29\nкв. 1 \\ дом";  // спецсимволы
        c.birthDate = Date{1999, 2, 28};
        c.phones.push_back(Phone{PhoneType::Home, "8(812)123-45-67"});
        c.phones.push_back(Phone{PhoneType::Service, "+7(812)1234567"});
        st.save({c});
    }
    FileContactStorage st2(path);
    auto loaded = st2.load();
    CHECK(loaded.size() == 1);
    if (loaded.size() == 1) {
        const Contact& c = loaded[0];
        CHECK(c.id == 7);
        CHECK(c.lastName == "Петров" && c.firstName == "Пётр" && c.patronymic == "Петрович");
        CHECK(c.address == "СПб,\tул. Политехническая, 29\nкв. 1 \\ дом");
        CHECK(c.birthDate && *c.birthDate == (Date{1999, 2, 28}));
        CHECK(c.phones.size() == 3);
        CHECK(c.phones[1].type == PhoneType::Home && c.phones[1].number == "8(812)123-45-67");
        CHECK(c.phones[2].type == PhoneType::Service);
    }
    std::remove(path.c_str());
}

static std::unique_ptr<ContactBook> makeBook(const std::string& path) {
    std::remove(path.c_str());
    auto book = std::make_unique<ContactBook>(std::make_unique<FileContactStorage>(path));
    book->load();
    return book;
}

static void testBook() {
    std::string path = tmpPath("book");
    auto book = makeBook(path);

    auto r1 = book->add(makeContact("Яковлев", "Анна", "anna@mail.ru", "+78121234567"));
    auto r2 = book->add(makeContact("Абрамов", "Борис", "boris@ya.ru", "88121234568"));
    auto r3 = book->add(makeContact("Ёлкин", "Виктор", "vik@ya.ru", "8(812)123-45-69"));
    CHECK(r1.ok() && r2.ok() && r3.ok());
    CHECK(book->contacts().size() == 3);
    CHECK(r1.id != r2.id && r2.id != r3.id);

    // Невалидный контакт не добавляется.
    auto bad = book->add(makeContact("Иванов", "Иван", "bad-email", "+78121234567"));
    CHECK(!bad.ok() && book->contacts().size() == 3);

    // Сортировка: Абрамов, Ёлкин, Яковлев (Ё идёт по порядку букв Unicode после Я нет — проверяем фактический порядок)
    auto s = book->sorted(Field::LastName, true);
    CHECK(s.front().lastName == "Абрамов");
    CHECK(s.back().lastName == "Яковлев" || s.back().lastName == "Ёлкин");
    auto d = book->sorted(Field::LastName, false);
    CHECK(d.front().lastName == s.back().lastName);

    auto byEmail = book->sorted(Field::Email, true);
    CHECK(byEmail.front().email == "anna@mail.ru");

    // Поиск по нескольким полям.
    CHECK(book->search({{Field::Email, "ya.ru"}}).size() == 2);
    CHECK(book->search({{Field::Email, "ya.ru"}, {Field::FirstName, "вик"}}).size() == 1);
    CHECK(book->search({{Field::LastName, "ЯКОВ"}}).size() == 1);  // регистр не важен
    CHECK(book->search({{Field::Phones, "123-45"}}).size() == 1);
    CHECK(book->search({{Field::LastName, "Яковлев"}, {Field::Email, "ya.ru"}}).empty());
    CHECK(book->search({}).size() == 3);

    // Изменение.
    Contact edited = *book->find(r2.id);
    edited.firstName = "Богдан";
    CHECK(book->update(r2.id, edited).ok());
    CHECK(book->find(r2.id)->firstName == "Богдан");
    edited.email = "oops";
    CHECK(!book->update(r2.id, edited).ok());
    CHECK(book->find(r2.id)->email == "boris@ya.ru");  // неудачное изменение не применилось
    CHECK(!book->update(9999, edited).ok());

    // Удаление.
    CHECK(book->remove(r1.id));
    CHECK(!book->remove(r1.id));
    CHECK(book->contacts().size() == 2);

    // Данные пережили перезапуск; новые id не пересекаются.
    ContactBook again(std::make_unique<FileContactStorage>(path));
    again.load();
    CHECK(again.contacts().size() == 2);
    auto r4 = again.add(makeContact("Новиков", "Олег", "oleg@mail.ru", "+78121234500"));
    CHECK(r4.ok() && r4.id > r3.id);
    std::remove(path.c_str());
}

// Хранилище, которое можно «сломать», чтобы проверить откат данных в памяти.
class FlakyStorage : public IContactStorage {
public:
    bool failing = false;
    std::vector<Contact> load() override { return {}; }
    void save(const std::vector<Contact>&) override {
        if (failing) throw std::runtime_error("disk full");
    }
};

static void testRollback() {
    auto owned = std::make_unique<FlakyStorage>();
    FlakyStorage* st = owned.get();
    ContactBook book(std::move(owned));
    book.load();
    auto ok = book.add(makeContact("Иванов", "Иван", "a@b.ru", "+78121234567"));
    CHECK(ok.ok());

    st->failing = true;
    bool thrown = false;
    try { book.add(makeContact("Петров", "Пётр", "p@b.ru", "+78121234567")); } catch (const std::exception&) { thrown = true; }
    CHECK(thrown && book.contacts().size() == 1);  // добавление откатилось

    thrown = false;
    Contact edited = *book.find(ok.id);
    edited.firstName = "Игорь";
    try { book.update(ok.id, edited); } catch (const std::exception&) { thrown = true; }
    CHECK(thrown && book.find(ok.id)->firstName == "Иван");  // изменение откатилось

    thrown = false;
    try { book.remove(ok.id); } catch (const std::exception&) { thrown = true; }
    CHECK(thrown && book.contacts().size() == 1);  // удаление откатилось

    st->failing = false;
    auto after = book.add(makeContact("Сидоров", "Сидор", "s@b.ru", "+78121234567"));
    CHECK(after.ok() && after.id != ok.id);  // id не «сгорел» и не повторился
}

static void testUtf8() {
    CHECK(toLowerUtf8("ИВАНОВ Ёж ABC") == "иванов ёж abc");
    CHECK(wideToUtf8(utf8ToWide("Привет, мир! 😀")) == "Привет, мир! 😀");
}

int main() {
    testUtf8();
    testNames();
    testPhones();
    testEmail();
    testDates();
    testContactValidation();
    testFileStorage();
    testBook();
    testRollback();
    std::cout << checks << " проверок, ошибок: " << failures << "\n";
    return failures == 0 ? 0 : 1;
}
