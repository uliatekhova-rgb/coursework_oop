#pragma once

#include <string>

namespace pb {

// Простая календарная дата без привязки к часовым поясам.
struct Date {
    int year = 0;
    int month = 0;
    int day = 0;

    static bool isLeapYear(int year);
    static int daysInMonth(int year, int month);
    static Date today();

    bool operator==(const Date& o) const { return year == o.year && month == o.month && day == o.day; }
    bool operator<(const Date& o) const {
        if (year != o.year) return year < o.year;
        if (month != o.month) return month < o.month;
        return day < o.day;
    }

    // "ДД.ММ.ГГГГ"
    std::string toString() const;
    // "ГГГГ-ММ-ДД" (удобно для сортировки и БД)
    std::string toIso() const;
};

}  // namespace pb
