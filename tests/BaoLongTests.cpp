#include "finance/FinanceManager.h"
#include "finance/RecurringExpense.h"
#include "finance/RecurringScheduler.h"

#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>

namespace {
using namespace finance;

void check(bool result, const char* message) {
    if (!result) throw std::runtime_error(message);
}

template <typename Exception, typename Action>
void expectException(Action action, const char* message) {
    try {
        action();
    } catch (const Exception&) {
        return;
    }
    throw std::runtime_error(message);
}

void testValidation() {
    FinanceManager manager;
    RecurringScheduler scheduler;
    const Id account = manager.addAccount("Tien mat", AccountType::Cash, 0);
    const Date start(2026, 1, 31);
    expectException<std::invalid_argument>([&] {
        scheduler.addRule(manager, 99, 10, "Nhà ở", "Tien nha", start);
    }, "Unknown account must be rejected");
    expectException<std::invalid_argument>([&] {
        scheduler.addRule(manager, account, 0, "Nhà ở", "Tien nha", start);
    }, "Zero amount must be rejected");
    expectException<std::invalid_argument>([&] {
        scheduler.addRule(manager, account, 10, "Lương", "Tien nha", start);
    }, "Income category must be rejected");
    expectException<std::invalid_argument>([&] {
        scheduler.addRule(manager, account, 10, "Nhà ở", " ", start);
    }, "Blank description must be rejected");
    expectException<std::invalid_argument>([&] {
        RecurringExpense(1, start, 10, account, "Nhà ở", "Tien nha", 0, "2026-01");
    }, "Invalid source must be rejected");
    expectException<std::invalid_argument>([&] {
        RecurringExpense(1, start, 10, account, "Nhà ở", "Tien nha", 1, "2026-02");
    }, "Period must match the transaction date");
    check(scheduler.rules().empty() && scheduler.nextRuleId() == 1, "Invalid input must not consume a rule ID");
}

void testCalendarAndRepeatedRuns() {
    FinanceManager manager;
    RecurringScheduler scheduler;
    const Id cash = manager.addAccount("Tien mat", AccountType::Cash, 0);
    const Id bank = manager.addAccount("Ngan hang", AccountType::Bank, 0);
    const Id first = scheduler.addRule(manager, cash, 10, "Nhà ở", "Tien nha", Date(2023, 12, 31));
    const Id second = scheduler.addRule(manager, bank, 20, "Đi lại", "Tien xe", Date(2024, 1, 30));
    check(manager.balance(cash) == 0 && manager.balance(bank) == 0, "Rules should not affect balances before simulation");
    check(scheduler.simulate(manager, Date(2023, 12, 30)) == 0, "No transaction before the start");
    check(scheduler.simulate(manager, Date(2024, 3, 30)) == 6, "Generate through the selected day");
    const auto& items = manager.transactions();
    const std::vector<Date> expected{Date(2023, 12, 31), Date(2024, 1, 31), Date(2024, 2, 29),
                                     Date(2024, 1, 30), Date(2024, 2, 29), Date(2024, 3, 30)};
    for (std::size_t i = 0; i < expected.size(); ++i) {
        const auto& item = *items.at(i);
        check(item.id() == static_cast<Id>(i + 1) && item.date() == expected[i] &&
              item.ruleId() == (i < 3 ? first : second) && item.period() == expected[i].monthKey() &&
              item.type() == "RecurringExpense" && item.signedAmount() == (i < 3 ? -10 : -20),
              "Entries must match rule, month and ID order");
    }
    check(scheduler.simulate(manager, Date(2024, 3, 30)) == 0, "Same target must be idempotent");
    check(scheduler.simulate(manager, Date(2024, 1, 30)) == 0, "Earlier target must not alter the ledger");
    check(scheduler.simulate(manager, Date(2024, 3, 31)) == 1 && items.back()->id() == 7,
          "A later run adds only the missing due period");
    check(manager.balance(cash) == -40 && manager.balance(bank) == -60, "Both balances must include only issued expenses");
    const RecurringRule day29(1, cash, 1, "Nhà ở", "Tien nha", Date(2025, 1, 29));
    check(day29.dueDate(2025, 2) == Date(2025, 2, 28) &&
          day29.dueDate(2025, 3) == Date(2025, 3, 29), "Restore the original day after clamping");
}

void testExistingLedgerAndLastYear() {
    FinanceManager manager;
    RecurringScheduler scheduler;
    const Id account = manager.addAccount("Tien mat", AccountType::Cash, 0);
    const Date due(9999, 12, 31);
    // A pre-existing ledger item must prevent duplication even on a fresh scheduler.
    std::vector<std::unique_ptr<Transaction>> existing;
    existing.push_back(std::make_unique<RecurringExpense>(1, due, 10, account, "Nhà ở", "Tien nha", 1, "9999-12"));
    manager.recordRecurringBatch(std::move(existing));
    scheduler.addRule(manager, account, 10, "Nhà ở", "Tien nha", due);
    scheduler.addRule(manager, account, 20, "Nhà ở", "Tien nha", due);
    check(scheduler.simulate(manager, due) == 1 && manager.nextTransactionId() == 3 &&
          manager.transactions().back()->ruleId() == 2, "Deduplicate by rule and period at the maximum supported date");
}

void testAtomicOverflow() {
    FinanceManager manager;
    RecurringScheduler scheduler;
    const Id account = manager.addAccount("Tien mat", AccountType::Cash, std::numeric_limits<Money>::min() + 10);
    manager.record(std::make_unique<Expense>(1, Date(2026, 1, 1), 1, account, "Khác", "Chi thu cong"));
    const Date start(2026, 1, 31);
    scheduler.addRule(manager, account, 5, "Nhà ở", "Tien nha", start);
    expectException<std::overflow_error>([&] {
        scheduler.simulate(manager, Date(2026, 2, 28));
    }, "Second expense must overflow");
    check(manager.transactions().size() == 1 && manager.nextTransactionId() == 2 &&
          manager.balance(account) == std::numeric_limits<Money>::min() + 9,
          "Overflow must preserve the ledger, balance and ID");
    check(scheduler.simulate(manager, start) == 1 && manager.transactions().back()->id() == 2,
          "A failed batch does not reserve its periods or IDs");
    check(manager.undoLastManualTransaction() && manager.transactions().size() == 1 &&
          manager.transactions().front()->type() == "RecurringExpense",
          "Recurring entries must not replace manual undo history");
}

void testManyPeriods() {
    FinanceManager manager;
    RecurringScheduler scheduler;
    const Id account = manager.addAccount("Tien mat", AccountType::Cash, 0);
    scheduler.addRule(manager, account, 5, "Nhà ở", "Tien nha", Date(2020, 1, 31));
    check(scheduler.simulate(manager, Date(2029, 12, 31)) == 120 &&
          manager.balance(account) == -600, "Generate 120 monthly installments");
}
}

int main() {
    try {
        testValidation();
        testCalendarAndRepeatedRuns();
        testExistingLedgerAndLastYear();
        testAtomicOverflow();
        testManyPeriods();
        std::cout << "All recurring expense tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
