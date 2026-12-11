
#include "finance/Budget.h"

#include <iostream>
#include <stdexcept>

using namespace finance;

void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void rejects(void (*action)(), const std::string& message) {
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

int main() {
    try {
        testBudgetCalculations();
        testInvalidSpent();

        std::cout << "All Tuyet Minh Budget tests passed!\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Test failed: " << error.what() << '\n';
        return 1;
    }
}
