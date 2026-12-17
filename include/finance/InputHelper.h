#pragma once

#include <iostream>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include "finance/Types.h"

namespace finance {

enum class InputStatus {
    Ok,
    Empty,
    Eof
};

class InputHelper {
public:
    explicit InputHelper(std::istream& in = std::cin, std::ostream& out = std::cout);

    // Read required non-empty text (validates via validateText, retries on invalid, nullopt on EOF)
    std::optional<std::string> readText(const std::string& prompt, const std::string& fieldName = "Input");

    // Read optional text (Enter returns InputStatus::Empty for skippable filters)
    InputStatus readOptionalText(const std::string& prompt, std::string& outValue);

    // Read integer within [minVal, maxVal] (retries on invalid/out-of-range, nullopt on EOF)
    std::optional<long long> readInt(
        const std::string& prompt,
        long long minVal = std::numeric_limits<long long>::min(),
        long long maxVal = std::numeric_limits<long long>::max());

    // Read optional integer (Enter returns InputStatus::Empty without losing previous valid filters)
    InputStatus readOptionalInt(
        const std::string& prompt,
        std::optional<long long>& outValue,
        long long minVal = std::numeric_limits<long long>::min(),
        long long maxVal = std::numeric_limits<long long>::max());

    // Read monetary amount as integer Money (no float/double)
    std::optional<Money> readMoney(
        const std::string& prompt,
        Money minVal = 0,
        Money maxVal = std::numeric_limits<Money>::max());

    InputStatus readOptionalMoney(
        const std::string& prompt,
        std::optional<Money>& outValue,
        Money minVal = 0,
        Money maxVal = std::numeric_limits<Money>::max());

    // Read date string in YYYY-MM-DD format (to be passed to Minh Huy's Date module when merged)
    std::optional<std::string> readDateString(const std::string& prompt);
    InputStatus readOptionalDateString(const std::string& prompt, std::optional<std::string>& outValue);

    // Display numbered options and read user choice
    std::optional<std::size_t> readMenuChoice(
        const std::string& title,
        const std::vector<std::string>& options,
        bool allowZeroBack = true,
        const std::string& zeroLabel = "Back / Exit");

    static std::string trim(const std::string& str);
    static bool isValidDateString(const std::string& text);

private:
    std::istream& in_;
    std::ostream& out_;

    static bool parseStrictLongLong(const std::string& text, long long& outValue);
};

} // namespace finance