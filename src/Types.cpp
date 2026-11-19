#include "finance/Types.h"

#include <limits>
#include <stdexcept>

namespace finance {

Money checkedAdd(Money left, Money right) {
    if ((right > 0 && left > std::numeric_limits<Money>::max() - right) ||
        (right < 0 && left < std::numeric_limits<Money>::min() - right)) {
        throw std::overflow_error("Tổng tiền hoặc ID vượt phạm vi long long.");
    }
    return left + right;
}

void validateText(const std::string& text, const std::string& field) {
    if (text.empty() || text.find_first_not_of(" \t") == std::string::npos ||
        text.find_first_of("\r\n") != std::string::npos || text.find('\0') != std::string::npos) {
        throw std::invalid_argument(field + " phải có nội dung trên một dòng.");
    }
}

} // namespace finance
