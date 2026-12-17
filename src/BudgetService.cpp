#include "finance/BudgetService.h"

#include "finance/FinanceManager.h"
#include "finance/TransactionModels.h"
#include "finance/Date.h"

#include <stdexcept>

namespace finance {

void BudgetService::setBudget(
    const std::string& category,
    const std::string& month,
    Money limit
) {
    Budget newBudget(category, month, limit);

    for (Budget& budget : budgets_) {
        if (budget.category() == category &&
            budget.month() == month) {
            budget = newBudget;
            return;
        }
    }

    budgets_.push_back(newBudget);
}

const std::vector<Budget>& BudgetService::budgets() const {
    return budgets_;
}

Money BudgetService::spent(
    const FinanceManager& manager,
    const std::string& category,
    const std::string& month
) const {
    if (!isCategory(category, false)) {
        throw std::invalid_argument("Danh mục ngân sách phải là danh mục chi.");
    }
    Date::validateMonth(month);
    Money total = 0;

    for (const auto& transaction : manager.transactions()) {
        if (!transaction) {
            continue;
        }

        if (transaction->category() != category) {
            continue;
        }

        if (transaction->signedAmount() >= 0) {
            continue;
        }

        if (transaction->date().monthKey() != month) {
            continue;
        }

        total = checkedAdd(total, transaction->amount());
    }

    return total;
}

} // namespace finance
