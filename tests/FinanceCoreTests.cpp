#include "finance/FinanceManager.h"

#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
using namespace finance;

void check(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void rejects(const std::function<void()>& action) {
    try { action(); }
    catch (const std::exception&) { return; }
    throw std::runtime_error("Expected an exception");
}

// A ledger test double, not an Income/Expense/RecurringExpense implementation.
// It deliberately has no date/category behavior. Those belong to member modules.
class TestEntry final : public Transaction {
public:
    TestEntry(Id id, Id accountId, Money amount, Money signedAmount, std::string type,
              int* destroyed = nullptr)
        : id_(id), accountId_(accountId), amount_(amount), signedAmount_(signedAmount),
          type_(std::move(type)), destroyed_(destroyed) {}
    ~TestEntry() override { if (destroyed_) ++*destroyed_; }
    Id id() const override { return id_; }
    Id accountId() const override { return accountId_; }
    Money amount() const override { return amount_; }
    Money signedAmount() const override { return signedAmount_; }
    std::string type() const override { return type_; }
    const Date& date() const override { throw std::logic_error("Core must not read dates."); }
    const std::string& category() const override { return text_; }
    const std::string& description() const override { return text_; }

private:
    Id id_;
    Id accountId_;
    Money amount_;
    Money signedAmount_;
    std::string type_;
    std::string text_;
    int* destroyed_;
};

std::unique_ptr<Transaction> entry(Id id, Id accountId, Money amount, const std::string& type) {
    return std::make_unique<TestEntry>(id, accountId, amount, type == "Income" ? amount : -amount, type);
}

void accountBasics() {
    FinanceManager manager;
    const Id cash = manager.addAccount("Tiền mặt", AccountType::Cash, 500000);
    const Id bank = manager.addAccount("Ngân hàng", AccountType::Bank, 1000000);
    const Id wallet = manager.addAccount("Ví", AccountType::EWallet, -100);
    check(cash == 1 && bank == 2 && wallet == 3, "Account IDs");
    check(manager.account(cash).name() == "Tiền mặt", "Account name");
    check(manager.balance(wallet) == -100 && manager.totalBalance() == 1499900, "Opening balances");
    for (const auto& type : {AccountType::Cash, AccountType::Bank, AccountType::EWallet}) {
        check(parseAccountType(accountTypeName(type)) == type, "Account type round trip");
    }
    rejects([&] { manager.addAccount(" \t", AccountType::Cash, 0); });
    rejects([&] { manager.addAccount("a\nb", AccountType::Bank, 0); });
    rejects([&] { manager.addAccount("A", static_cast<AccountType>(99), 0); });
    rejects([&] { static_cast<void>(manager.account(999)); });
    check(manager.addAccount("Next", AccountType::Cash, 0) == 4, "Failed creation keeps next ID");
}

void recordAndUndo() {
    FinanceManager manager;
    const Id a = manager.addAccount("A", AccountType::Cash, 0);
    const Id b = manager.addAccount("B", AccountType::Bank, 10);
    manager.record(entry(manager.nextTransactionId(), a, 5000000, "Income"));
    manager.record(entry(manager.nextTransactionId(), a, 200000, "Expense"));
    check(manager.balance(a) == 4800000 && manager.balance(b) == 10, "Independent balances");
    check(manager.undoLastManualTransaction() && manager.balance(a) == 5000000, "Undo latest");
    check(manager.nextTransactionId() == 3, "Undo does not reuse ID");
    check(manager.undoLastManualTransaction() && !manager.undoLastManualTransaction(), "Undo empty stack");
    manager.record(entry(3, a, 1, "Expense"));
    check(manager.balance(a) == -1, "Negative balance allowed");
}

void rejectInvalidRecords() {
    FinanceManager manager;
    const Id a = manager.addAccount("A", AccountType::Cash, 0);
    rejects([&] { manager.record(nullptr); });
    rejects([&] { manager.record(entry(2, a, 1, "Income")); });
    rejects([&] { manager.record(entry(1, 99, 1, "Expense")); });
    rejects([&] { manager.record(entry(1, a, 0, "Income")); });
    rejects([&] { manager.record(entry(1, a, 1, "Unknown")); });
    rejects([&] { manager.record(entry(1, a, 1, "RecurringExpense")); });
    rejects([&] { manager.record(std::make_unique<TestEntry>(1, a, 5, -4, "Expense")); });
    check(manager.transactions().empty() && manager.nextTransactionId() == 1, "Rejected record preserves state");
}

void batchesAndManualHistory() {
    FinanceManager manager;
    const Id a = manager.addAccount("A", AccountType::Cash, 0);
    manager.record(entry(1, a, 100, "Income"));
    std::vector<std::unique_ptr<Transaction>> batch;
    batch.push_back(entry(2, a, 10, "RecurringExpense"));
    batch.push_back(entry(3, a, 20, "RecurringExpense"));
    manager.recordRecurringBatch(std::move(batch));
    check(manager.balance(a) == 70 && manager.nextTransactionId() == 4, "Batch totals");
    check(manager.undoLastManualTransaction() && manager.balance(a) == -30, "Undo preserves later batch");
    check(manager.transactions().size() == 2 && !manager.undoLastManualTransaction(), "Batch not added to undo stack");
    manager.recordRecurringBatch({});
    check(manager.nextTransactionId() == 4, "Empty batch no-op");
}

void failedBatchesAreAtomic() {
    FinanceManager manager;
    const Id a = manager.addAccount("A", AccountType::Bank, std::numeric_limits<Money>::min() + 100);
    std::vector<std::unique_ptr<Transaction>> batch;
    batch.push_back(entry(1, a, 100, "RecurringExpense"));
    batch.push_back(entry(2, a, 1, "RecurringExpense"));
    rejects([&] { manager.recordRecurringBatch(std::move(batch)); });
    check(manager.transactions().empty() && manager.nextTransactionId() == 1, "Overflow leaves entire batch unapplied");
    std::vector<std::unique_ptr<Transaction>> invalid;
    invalid.push_back(entry(1, a, 1, "RecurringExpense"));
    invalid.push_back(entry(3, a, 1, "RecurringExpense"));
    rejects([&] { manager.recordRecurringBatch(std::move(invalid)); });
    check(manager.transactions().empty() && manager.nextTransactionId() == 1, "Wrong batch ID leaves state untouched");
    std::vector<std::unique_ptr<Transaction>> valid;
    valid.push_back(entry(1, a, 100, "RecurringExpense"));
    manager.recordRecurringBatch(std::move(valid));
    check(manager.balance(a) == std::numeric_limits<Money>::min(), "Retry uses original ID");
}

void overflowAndFailedUndo() {
    FinanceManager manager;
    const Id a = manager.addAccount("A", AccountType::Cash, std::numeric_limits<Money>::max());
    rejects([&] { manager.record(entry(1, a, 1, "Income")); });
    check(manager.transactions().empty() && manager.nextTransactionId() == 1, "Manual overflow preserves state");
    manager.addAccount("B", AccountType::Bank, 1);
    rejects([&] { static_cast<void>(manager.totalBalance()); });
    check(manager.balance(a) == std::numeric_limits<Money>::max(), "Total overflow preserves individual balances");
    FinanceManager undo;
    const Id b = undo.addAccount("B", AccountType::Cash, std::numeric_limits<Money>::min());
    undo.record(entry(1, b, 100, "Income"));
    std::vector<std::unique_ptr<Transaction>> batch;
    batch.push_back(entry(2, b, 100, "RecurringExpense"));
    undo.recordRecurringBatch(std::move(batch));
    rejects([&] { undo.undoLastManualTransaction(); });
    rejects([&] { undo.undoLastManualTransaction(); });
    check(undo.transactions().size() == 2 && undo.nextTransactionId() == 3 &&
          undo.balance(b) == std::numeric_limits<Money>::min(), "Failed undo preserves stack and ledger");
}

void ownedEntriesAreDestroyed() {
    int destroyed = 0;
    {
        FinanceManager manager;
        const Id a = manager.addAccount("A", AccountType::Cash, 0);
        manager.record(std::make_unique<TestEntry>(1, a, 10, 10, "Income", &destroyed));
        manager.record(std::make_unique<TestEntry>(2, a, 1, -1, "Expense", &destroyed));
        manager.undoLastManualTransaction();
        check(destroyed == 1, "Undo destroys owned derived object");
    }
    check(destroyed == 2, "Manager destroys remaining owned derived object");
}

} // namespace

int main() {
    const std::vector<std::pair<std::string, std::function<void()>>> tests = {
        {"accounts", accountBasics}, {"record_and_undo", recordAndUndo},
        {"invalid_records", rejectInvalidRecords}, {"batch_boundary", batchesAndManualHistory},
        {"atomic_batch", failedBatchesAreAtomic}, {"overflow_and_undo", overflowAndFailedUndo},
        {"ownership", ownedEntriesAreDestroyed}
    };
    int failures = 0;
    for (const auto& test : tests) {
        try { test.second(); std::cout << "PASS " << test.first << '\n'; }
        catch (const std::exception& error) {
            ++failures;
            std::cerr << "FAIL " << test.first << ": " << error.what() << '\n';
        }
    }
    return failures == 0 ? 0 : 1;
}
