#include "FileContactStorage.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include "Validation.h"

namespace pb {

namespace {

const char* kHeader = "#phonebook v1";

std::string escape(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '\t': out += "\\t"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            default: out += c;
        }
    }
    return out;
}

std::string unescape(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            ++i;
            switch (s[i]) {
                case 't': out += '\t'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                default: out += s[i];
            }
        } else {
            out += s[i];
        }
    }
    return out;
}

std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> parts;
    size_t start = 0;
    while (true) {
        size_t pos = line.find('\t', start);
        if (pos == std::string::npos) {
            parts.push_back(line.substr(start));
            break;
        }
        parts.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }
    return parts;
}

}  // namespace

FileContactStorage::FileContactStorage(std::string path) : path_(std::move(path)) {}

std::string FileContactStorage::serialize(const Contact& c) {
    // Телефоны: "work=+78121234567;home=..." — после экранирования ';' и '=' не могут встретиться
    // в проверенных номерах, поэтому дополнительная защита не нужна.
    std::string phones;
    for (const auto& p : c.phones) {
        if (!phones.empty()) phones += ';';
        phones += phoneTypeToKey(p.type) + "=" + p.number;
    }
    std::ostringstream os;
    os << c.id << '\t' << escape(c.lastName) << '\t' << escape(c.firstName) << '\t' << escape(c.patronymic) << '\t'
       << escape(c.address) << '\t' << (c.birthDate ? c.birthDate->toString() : std::string()) << '\t'
       << escape(c.email) << '\t' << escape(phones);
    return os.str();
}

bool FileContactStorage::deserialize(const std::string& line, Contact& out) {
    auto f = splitTabs(line);
    if (f.size() != 8) return false;
    Contact c;
    try {
        c.id = std::stoi(f[0]);
    } catch (...) {
        return false;
    }
    c.lastName = unescape(f[1]);
    c.firstName = unescape(f[2]);
    c.patronymic = unescape(f[3]);
    c.address = unescape(f[4]);
    if (!f[5].empty()) {
        // Дата в файле уже была проверена при сохранении; здесь только разбор формата.
        auto r = validation::validateBirthDate(f[5], Date{9999, 12, 31});
        if (!r.ok) return false;
        c.birthDate = r.value;
    }
    c.email = unescape(f[6]);
    std::string phones = unescape(f[7]);
    size_t start = 0;
    while (start < phones.size()) {
        size_t end = phones.find(';', start);
        if (end == std::string::npos) end = phones.size();
        std::string item = phones.substr(start, end - start);
        auto eq = item.find('=');
        if (eq == std::string::npos) return false;
        auto type = phoneTypeFromKey(item.substr(0, eq));
        if (!type) return false;
        c.phones.push_back(Phone{*type, item.substr(eq + 1)});
        start = end + 1;
    }
    out = std::move(c);
    return true;
}

std::vector<Contact> FileContactStorage::load() {
    std::ifstream in(path_, std::ios::binary);
    if (!in) return {};  // файла ещё нет — справочник пуст

    std::vector<Contact> result;
    std::string line;
    size_t lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        Contact c;
        if (!deserialize(line, c)) {
            throw std::runtime_error("Файл " + path_ + ": некорректная строка " + std::to_string(lineNo));
        }
        result.push_back(std::move(c));
    }
    return result;
}

void FileContactStorage::save(const std::vector<Contact>& contacts) {
    const std::string tmp = path_ + ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) throw std::runtime_error("Не удалось открыть файл для записи: " + tmp);
        out << kHeader << '\n';
        for (const auto& c : contacts) out << serialize(c) << '\n';
        out.flush();
        if (!out) throw std::runtime_error("Ошибка записи файла: " + tmp);
    }
    std::remove(path_.c_str());  // на Windows rename не перезаписывает существующий файл
    if (std::rename(tmp.c_str(), path_.c_str()) != 0) {
        throw std::runtime_error("Не удалось заменить файл: " + path_);
    }
}

}  // namespace pb
