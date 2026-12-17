
#pragma once

#include "finance/Types.h"

#include <string>

namespace finance {

enum class BudgetStatus {
    Below,
    Reached,
    Exceeded
};

class Budget {
private:
    std::string category_;
    std::string month_;
    Money limit_;

public:
    Budget(
        const std::string& category,
        const std::string& month,
        Money limit
    );

    const std::string& category() const;
    const std::string& month() const;
    Money limit() const;

    BudgetStatus status(Money spent) const;
    Money remaining(Money spent) const;
};

} // namespace finance
