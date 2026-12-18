#pragma once

#include "finance/Account.h"
#include "finance/Transaction.h"

#include <map>
#include <memory>
#include <stack>
#include <vector>

namespace finance {

class FinanceStorage;
class TransactionFilter;

// Chanh Hung owns the financial ledger and shared integration boundary.
// Category/date validation belongs to real transaction classes, not this class.
class FinanceManager {
public:
    Id addAccount(std::string name, AccountType type, Money openingBalance);
    const Account& account(Id id) const;
    Money balance(Id accountId) const;
    Money totalBalance() const;
    Id nextTransactionId() const { return nextTransactionId_; }
    void record(std::unique_ptr<Transaction> transaction);
    void recordRecurringBatch(std::vector<std::unique_ptr<Transaction>> transactions);
    bool undoLastManualTransaction();
    const std::map<Id, Account>& accounts() const { return accounts_; }
    const std::vector<std::unique_ptr<Transaction>>& transactions() const { return transactions_; }
    // Results are sorted by date and ID. Pointers remain owned by the manager.
    std::vector<const Transaction*> queryTransactions(const TransactionFilter& filter) const;

private:
    friend class FinanceStorage;
    void validateEntry(const Transaction& transaction) const;
    void validateState() const;
    std::map<Id, Account> accounts_;
    std::vector<std::unique_ptr<Transaction>> transactions_;
    std::stack<Id> undoHistory_;
    Id nextAccountId_ = 1;
    Id nextTransactionId_ = 1;
};

} // namespace finance
