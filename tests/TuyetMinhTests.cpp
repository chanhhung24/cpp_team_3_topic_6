#include "finance/BudgetService.h"
#include "finance/FinanceManager.h"
#include "finance/TransactionModels.h"

#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>

namespace {
using namespace finance;

void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename Action>
void rejects(Action action, const std::string& message) {
    bool rejected = false;

    try {
        action();
    } catch (const std::invalid_argument&) {
        rejected = true;
    }

    check(rejected, message);
}

void testBudgetCalculations() {
    Budget budget("Ăn uống", "2026-12", 100);

    check(budget.limit() == 100, "Budget limit is incorrect");

    check(budget.remaining(0) == 100, "Remaining at 0 is incorrect");
    check(budget.remaining(99) == 1, "Remaining at 99 is incorrect");
    check(budget.remaining(100) == 0, "Remaining at 100 is incorrect");
    check(budget.remaining(101) == -1, "Remaining at 101 is incorrect");

    check(budget.status(0) == BudgetStatus::Below, "Status at 0 is incorrect");
    check(budget.status(99) == BudgetStatus::Below, "Status at 99 is incorrect");
    check(budget.status(100) == BudgetStatus::Reached, "Status at 100 is incorrect");
    check(budget.status(101) == BudgetStatus::Exceeded, "Status at 101 is incorrect");
}

void testInvalidSpent() {
    Budget budget("Ăn uống", "2026-12", 100);

    bool statusRejected = false;
    try {
        budget.status(-1);
    } catch (const std::invalid_argument&) {
        statusRejected = true;
    }
    check(statusRejected, "Negative spent should be rejected by status");

    bool remainingRejected = false;
    try {
        budget.remaining(-1);
    } catch (const std::invalid_argument&) {
        remainingRejected = true;
    }
    check(remainingRejected, "Negative spent should be rejected by remaining");
}

void testBudgetValidation() {
    FinanceManager manager;
    BudgetService service;
    rejects([] { Budget("Lương", "2026-12", 100); }, "Income category must be rejected");
    rejects([] { Budget("Không tồn tại", "2026-12", 100); }, "Unknown category must be rejected");
    rejects([] { Budget("Ăn uống", "2026-99", 100); }, "Invalid month must be rejected");
    rejects([] { Budget("Ăn uống", "2026-12", 0); }, "Zero limit must be rejected");
    rejects([&] { service.setBudget("Ăn uống", "2026-1", 100); }, "Reject a noncanonical month");
    rejects([&] { service.spent(manager, "Lương", "2026-12"); }, "Reject income category in spent");
    rejects([&] { service.spent(manager, "Ăn uống", "2026-99"); }, "Reject invalid month in spent");
    check(service.budgets().empty(), "An invalid budget must not be inserted");
}

void testBudgetService() {
    FinanceManager manager;
    BudgetService service;
    const Id cash = manager.addAccount("Cash", AccountType::Cash, 0);
    const Id bank = manager.addAccount("Bank", AccountType::Bank, 0);
    auto expense = [&](Id account, Date date, Money amount, const std::string& category) {
        manager.record(std::make_unique<Expense>(
            manager.nextTransactionId(), date, amount, account, category, "Chi"));
    };
    expense(cash, Date(2026, 12, 1), 100, "Ăn uống");
    expense(bank, Date(2026, 12, 31), 200, "Ăn uống");
    expense(cash, Date(2027, 1, 1), 50, "Ăn uống");
    expense(bank, Date(2026, 12, 2), 40, "Khác");
    manager.record(std::make_unique<Income>(
        manager.nextTransactionId(), Date(2026, 12, 2), 500, bank, "Khác", "Thu"));
    check(service.spent(manager, "Ăn uống", "2026-12") == 300, "Sum both accounts in the requested month");
    check(service.spent(manager, "Ăn uống", "2027-01") == 50, "Separate December and January");
    check(service.spent(manager, "Khác", "2026-12") == 40, "Income does not count as spending");

    service.setBudget("Ăn uống", "2026-12", 100);
    service.setBudget("Ăn uống", "2026-12", 300);
    service.setBudget("Ăn uống", "2027-01", 200);
    check(service.budgets().size() == 2 && service.budgets().front().limit() == 300,
          "Update the same category and month without duplicating it");
    check(service.budgets().front().status(service.spent(manager, "Ăn uống", "2026-12")) ==
          BudgetStatus::Reached, "Spending equal to the limit reaches the budget");
    expense(bank, Date(2026, 12, 3), 25, "Ăn uống");
    check(service.spent(manager, "Ăn uống", "2026-12") == 325, "New expense updates spending");
    check(manager.undoLastManualTransaction() && service.spent(manager, "Ăn uống", "2026-12") == 300,
          "Undo removes the expense from spending");
}

void testSpendingOverflow() {
    FinanceManager manager;
    BudgetService service;
    const Id a = manager.addAccount("A", AccountType::Cash, 0);
    const Id b = manager.addAccount("B", AccountType::Cash, 0);
    manager.record(std::make_unique<Expense>(1, Date(2026, 12, 1),
        std::numeric_limits<Money>::max(), a, "Ăn uống", "Chi"));
    manager.record(std::make_unique<Expense>(2, Date(2026, 12, 2), 1, b, "Ăn uống", "Chi"));
    try {
        service.spent(manager, "Ăn uống", "2026-12");
    } catch (const std::overflow_error&) {
        return;
    }
    throw std::runtime_error("Spending across accounts must detect overflow");
}

} // namespace

int main() {
    try {
        testBudgetCalculations();
        testInvalidSpent();
        testBudgetValidation();
        testBudgetService();
        testSpendingOverflow();

        std::cout << "All Tuyet Minh Budget tests passed!\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Test failed: " << error.what() << '\n';
        return 1;
    }
}
