#include "finance/Date.h"

#include <cstddef>
#include <stdexcept>

namespace finance {

namespace {

bool isDigit(char value) {
    return value >= '0' && value <= '9';
}

int readNumber(const std::string& text, std::size_t start, std::size_t length) {
    int result = 0;
    for (std::size_t i = start; i < start + length; ++i) {
        if (!isDigit(text[i])) throw std::invalid_argument("Ngày/tháng chỉ được chứa chữ số.");
        result = result * 10 + (text[i] - '0');
    }
    return result;
}

void validateYear(int year) {
    if (year < Date::kMinYear || year > Date::kMaxYear) {
        throw std::invalid_argument("Năm phải nằm trong khoảng 1900–9999.");
    }
}

void validateMonthNumber(int month) {
    if (month < 1 || month > 12) throw std::invalid_argument("Tháng phải từ 1 đến 12.");
}

std::string padded(int value, std::size_t width) {
    std::string text = std::to_string(value);
    if (text.size() < width) text.insert(0, width - text.size(), '0');
    return text;
}

}

Date::Date(int year, int month, int day) : year_(year), month_(month), day_(day) {
    // daysInMonth validates year and month before the day is checked.
    if (day < 1 || day > daysInMonth(year, month)) {
        throw std::invalid_argument("Ngày không tồn tại trong tháng.");
    }
}

Date Date::parse(const std::string& text) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') {
        throw std::invalid_argument("Ngày phải có dạng YYYY-MM-DD.");
    }
    return Date(readNumber(text, 0, 4), readNumber(text, 5, 2), readNumber(text, 8, 2));
}

bool Date::isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int Date::daysInMonth(int year, int month) {
    validateYear(year);
    validateMonthNumber(month);
    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) return 29;
    return days[month - 1];
}

void Date::validateMonth(const std::string& text) {
    if (text.size() != 7 || text[4] != '-') {
        throw std::invalid_argument("Tháng phải có dạng YYYY-MM.");
    }
    validateYear(readNumber(text, 0, 4));
    validateMonthNumber(readNumber(text, 5, 2));
}

std::string Date::str() const {
    return monthKey() + '-' + padded(day_, 2);
}

std::string Date::monthKey() const {
    return padded(year_, 4) + '-' + padded(month_, 2);
}

bool Date::operator<(const Date& other) const {
    if (year_ != other.year_) return year_ < other.year_;
    if (month_ != other.month_) return month_ < other.month_;
    return day_ < other.day_;
}

bool Date::operator==(const Date& other) const {
    return year_ == other.year_ && month_ == other.month_ && day_ == other.day_;
}

}
