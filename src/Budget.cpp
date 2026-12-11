
#include "finance/Budget.h"

#include <stdexcept>

namespace finance {

Budget::Budget(
    const std::string& category,
    const std::string& month,
    Money limit
) : category_(category), month_(month), limit_(limit) {

    if (category.empty()) {
        throw std::invalid_argument("Budget category cannot be empty");
    }

    if (month.empty()) {
        throw std::invalid_argument("Budget month cannot be empty");
    }

    if (limit <= 0) {
        throw std::invalid_argument("Budget limit must be positive");
    }
}

const std::string& Budget::category() const {
    return category_;
}

const std::string& Budget::month() const {
    return month_;
}

Money Budget::limit() const {
    return limit_;
}

BudgetStatus Budget::status(Money spent) const {
    if (spent < 0) {
        throw std::invalid_argument("Spent cannot be negative");
    }

    if (spent < limit_) {
        return BudgetStatus::Below;
    }

    if (spent == limit_) {
        return BudgetStatus::Reached;
    }

    return BudgetStatus::Exceeded;
}

Money Budget::remaining(Money spent) const {
    if (spent < 0) {
        throw std::invalid_argument("Spent cannot be negative");
    }

    return limit_ - spent;
}

} // namespace finance
