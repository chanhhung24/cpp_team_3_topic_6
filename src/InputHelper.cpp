#include "finance/InputHelper.h"

#include "finance/Date.h"

#include <cctype>
#include <stdexcept>

namespace finance {

InputHelper::InputHelper(std::istream& in, std::ostream& out)
    : in_(in), out_(out) {}

std::string InputHelper::trim(const std::string& str) {
    std::size_t start = 0;
    while (start < str.size() && std::isspace(static_cast<unsigned char>(str[start]))) {
        ++start;
    }
    std::size_t end = str.size();
    while (end > start && std::isspace(static_cast<unsigned char>(str[end - 1]))) {
        --end;
    }
    return str.substr(start, end - start);
}

bool InputHelper::parseStrictLongLong(const std::string& text, long long& outValue) {
    if (text.empty()) {
        return false;
    }
    try {
        std::size_t idx = 0;
        long long val = std::stoll(text, &idx, 10);
        if (idx != text.size()) {
            return false;
        }
        outValue = val;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool InputHelper::isValidDateString(const std::string& text) {
    try {
        Date::parse(text);
        return true;
    } catch (const std::invalid_argument&) {
        return false;
    }
}

std::optional<std::string> InputHelper::readText(const std::string& prompt, const std::string& fieldName) {
    while (true) {
        out_ << prompt;
        std::string line;
        if (!std::getline(in_, line)) {
            return std::nullopt;
        }
        std::string cleaned = trim(line);
        try {
            validateText(cleaned, fieldName);
            return cleaned;
        } catch (const std::exception& ex) {
            out_ << "Dữ liệu không hợp lệ: " << ex.what() << "\n";
        }
    }
}

InputStatus InputHelper::readOptionalText(const std::string& prompt, std::string& outValue) {
    out_ << prompt;
    std::string line;
    if (!std::getline(in_, line)) {
        return InputStatus::Eof;
    }
    std::string cleaned = trim(line);
    if (cleaned.empty()) {
        outValue.clear();
        return InputStatus::Empty;
    }
    outValue = cleaned;
    return InputStatus::Ok;
}

std::optional<long long> InputHelper::readInt(
    const std::string& prompt,
    long long minVal,
    long long maxVal) {
    while (true) {
        out_ << prompt;
        std::string line;
        if (!std::getline(in_, line)) {
            return std::nullopt;
        }
        std::string cleaned = trim(line);
        long long value = 0;
        if (!parseStrictLongLong(cleaned, value)) {
            out_ << "Vui lòng nhập số nguyên.\n";
            continue;
        }
        if (value < minVal || value > maxVal) {
            out_ << "Số phải nằm trong khoảng [" << minVal << " .. " << maxVal << "]. Vui lòng nhập lại.\n";
            continue;
        }
        return value;
    }
}

InputStatus InputHelper::readOptionalInt(
    const std::string& prompt,
    std::optional<long long>& outValue,
    long long minVal,
    long long maxVal) {
    while (true) {
        out_ << prompt;
        std::string line;
        if (!std::getline(in_, line)) {
            return InputStatus::Eof;
        }
        std::string cleaned = trim(line);
        if (cleaned.empty()) {
            outValue = std::nullopt;
            return InputStatus::Empty;
        }
        long long value = 0;
        if (!parseStrictLongLong(cleaned, value)) {
            out_ << "Nhập số nguyên hoặc nhấn Enter để bỏ qua.\n";
            continue;
        }
        if (value < minVal || value > maxVal) {
            out_ << "Số phải nằm trong khoảng [" << minVal << " .. " << maxVal << "]. Vui lòng nhập lại.\n";
            continue;
        }
        outValue = value;
        return InputStatus::Ok;
    }
}

std::optional<Money> InputHelper::readMoney(
    const std::string& prompt,
    Money minVal,
    Money maxVal) {
    return readInt(prompt, minVal, maxVal);
}

InputStatus InputHelper::readOptionalMoney(
    const std::string& prompt,
    std::optional<Money>& outValue,
    Money minVal,
    Money maxVal) {
    return readOptionalInt(prompt, outValue, minVal, maxVal);
}

std::optional<std::string> InputHelper::readDateString(const std::string& prompt) {
    while (true) {
        out_ << prompt;
        std::string line;
        if (!std::getline(in_, line)) {
            return std::nullopt;
        }
        std::string cleaned = trim(line);
        if (!isValidDateString(cleaned)) {
            out_ << "Ngày không hợp lệ. Dùng YYYY-MM-DD, ví dụ 2026-12-11.\n";
            continue;
        }
        return cleaned;
    }
}

InputStatus InputHelper::readOptionalDateString(const std::string& prompt, std::optional<std::string>& outValue) {
    while (true) {
        out_ << prompt;
        std::string line;
        if (!std::getline(in_, line)) {
            return InputStatus::Eof;
        }
        std::string cleaned = trim(line);
        if (cleaned.empty()) {
            outValue = std::nullopt;
            return InputStatus::Empty;
        }
        if (!isValidDateString(cleaned)) {
            out_ << "Ngày không hợp lệ. Dùng YYYY-MM-DD hoặc nhấn Enter để bỏ qua.\n";
            continue;
        }
        outValue = cleaned;
        return InputStatus::Ok;
    }
}

std::optional<std::size_t> InputHelper::readMenuChoice(
    const std::string& title,
    const std::vector<std::string>& options,
    bool allowZeroBack,
    const std::string& zeroLabel) {
    if (options.empty() && !allowZeroBack) {
        return std::nullopt;
    }

    out_ << "\n=== " << title << " ===\n";
    for (std::size_t i = 0; i < options.size(); ++i) {
        out_ << "  " << (i + 1) << ". " << options[i] << "\n";
    }
    if (allowZeroBack) {
        out_ << "  0. " << zeroLabel << "\n";
    }

    long long minChoice = allowZeroBack ? 0 : 1;
    long long maxChoice = static_cast<long long>(options.size());
    std::optional<long long> choice = readInt("Chọn mục: ", minChoice, maxChoice);
    if (!choice.has_value()) {
        return std::nullopt;
    }
    return static_cast<std::size_t>(*choice);
}

} // namespace finance
