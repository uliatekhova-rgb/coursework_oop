#pragma once

#include <string>

#include "IContactStorage.h"

namespace pb {

// Текстовый файл: одна строка — один контакт, поля через табуляцию.
// Спецсимволы (\\, \t, \n, \r) экранируются. Запись идёт через временный файл,
// чтобы не потерять данные при сбое.
class FileContactStorage : public IContactStorage {
public:
    explicit FileContactStorage(std::string path);

    std::vector<Contact> load() override;
    void save(const std::vector<Contact>& contacts) override;

    // Сериализация одной строки — открыта для тестов.
    static std::string serialize(const Contact& c);
    static bool deserialize(const std::string& line, Contact& out);

private:
    std::string path_;
};

}  // namespace pb
