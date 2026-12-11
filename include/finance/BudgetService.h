
#pragma once

#include "finance/Budget.h"

#include <string>
#include <vector>

namespace finance {

class FinanceManager;
class FinanceStorage;

class BudgetService {
public:
    void setBudget(
        const std::string& category,
        const std::string& month,
        Money limit
    );

    const std::vector<Budget>& budgets() const;

    Money spent(
        const FinanceManager& manager,
        const std::string& category,
        const std::string& month
    ) const;

private:
    friend class FinanceStorage;

    std::vector<Budget> budgets_;
};

} // namespace finance
