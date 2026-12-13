#pragma once

#include <string>

namespace pb {

// UTF-8 <-> wstring. Нужны, чтобы регулярные выражения работали с кириллицей.
std::wstring utf8ToWide(const std::string& s);
std::string wideToUtf8(const std::wstring& s);

// Нижний регистр для латиницы и кириллицы (включая Ё).
std::wstring toLowerWide(std::wstring s);
std::string toLowerUtf8(const std::string& s);

// Удаляет пробельные символы в начале и в конце.
std::string trim(const std::string& s);

}  // namespace pb
