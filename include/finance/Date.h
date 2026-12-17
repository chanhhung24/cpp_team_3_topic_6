#pragma once

#include <string>

namespace finance {

class Date {
public:
    static constexpr int kMinYear = 1900;
    static constexpr int kMaxYear = 9999;

    Date(int year, int month, int day);

    static Date parse(const std::string& text);
    static bool isLeapYear(int year);
    static int daysInMonth(int year, int month);
    static void validateMonth(const std::string& text);

    int year() const { return year_; }
    int month() const { return month_; }
    int day() const { return day_; }
    std::string str() const;
    std::string monthKey() const;

    bool operator<(const Date& other) const;
    bool operator==(const Date& other) const;
    bool operator!=(const Date& other) const { return !(*this == other); }
    bool operator<=(const Date& other) const { return !(other < *this); }

private:
    int year_;
    int month_;
    int day_;
};

}
