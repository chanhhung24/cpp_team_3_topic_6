#include "finance/FinanceManager.h"

#include <algorithm>
#include <set>
#include <stdexcept>
#include <utility>

namespace finance {

Id FinanceManager::addAccount(std::string name, AccountType type, Money openingBalance) {
    const Id next = checkedAdd(nextAccountId_, 1);
    Account value(nextAccountId_, std::move(name), type, openingBalance);
    accounts_.emplace(value.id(), value);
    nextAccountId_ = next;
    return value.id();
}

const Account& FinanceManager::account(Id id) const {
    const auto found = accounts_.find(id);
    if (found == accounts_.end()) throw std::invalid_argument("Không tìm thấy tài khoản.");
    return found->second;
}

Money FinanceManager::balance(Id accountId) const {
    return account(accountId).balance(transactions_);
}

Money FinanceManager::totalBalance() const {
    Money total = 0;
    for (const auto& item : accounts_) total = checkedAdd(total, balance(item.first));
    return total;
}

void FinanceManager::validateEntry(const Transaction& transaction) const {
    if (transaction.id() <= 0 || transaction.amount() <= 0) {
        throw std::invalid_argument("ID và số tiền giao dịch phải dương.");
    }
    static_cast<void>(account(transaction.accountId()));
    const auto type = transaction.type();
    if (type != "Income" && type != "Expense" && type != "RecurringExpense") {
        throw std::invalid_argument("Loại giao dịch không được hỗ trợ.");
    }
    const Money expected = type == "Income" ? transaction.amount() : -transaction.amount();
    if (transaction.signedAmount() != expected) {
        throw std::invalid_argument("Dấu/số tiền giao dịch không khớp loại.");
    }
}

void FinanceManager::record(std::unique_ptr<Transaction> transaction) {
    if (!transaction) throw std::invalid_argument("Giao dịch không được rỗng.");
    validateEntry(*transaction);
    if (transaction->type() == "RecurringExpense") {
        throw std::invalid_argument("Ghi giao dịch định kỳ qua recordRecurringBatch.");
    }
    if (transaction->id() != nextTransactionId_) {
        throw std::invalid_argument("ID giao dịch phải lấy từ nextTransactionId().");
    }
    const Id next = checkedAdd(nextTransactionId_, 1);
    static_cast<void>(checkedAdd(balance(transaction->accountId()), transaction->signedAmount()));
    const Id id = transaction->id();
    transactions_.push_back(std::move(transaction));
    try {
        undoHistory_.push(id);
    } catch (...) {
        transactions_.pop_back();
        throw;
    }
    nextTransactionId_ = next;
}

void FinanceManager::recordRecurringBatch(std::vector<std::unique_ptr<Transaction>> transactions) {
    // Only financial ledger work: scheduling, dates and duplicate periods belong
    // to Bao Long. Validate the entire batch before mutating any core state.
    Id next = nextTransactionId_;
    std::map<Id, Money> balances;
    for (const auto& item : transactions) {
        if (!item) throw std::invalid_argument("Giao dịch không được rỗng.");
        validateEntry(*item);
        if (item->type() != "RecurringExpense" || item->id() != next) {
            throw std::invalid_argument("Đợt định kỳ sai loại hoặc thứ tự ID.");
        }
        next = checkedAdd(next, 1);
        const Id accountId = item->accountId();
        if (balances.find(accountId) == balances.end()) balances.emplace(accountId, balance(accountId));
        balances.at(accountId) = checkedAdd(balances.at(accountId), item->signedAmount());
    }
    if (transactions.size() > transactions_.max_size() - transactions_.size()) {
        throw std::length_error("Quá nhiều giao dịch.");
    }
    transactions_.reserve(transactions_.size() + transactions.size());
    for (auto& item : transactions) transactions_.push_back(std::move(item));
    nextTransactionId_ = next;
}

bool FinanceManager::undoLastManualTransaction() {
    if (undoHistory_.empty()) return false;
    const auto found = std::find_if(transactions_.begin(), transactions_.end(), [this](const auto& item) {
        return item->id() == undoHistory_.top();
    });
    if (found == transactions_.end()) throw std::logic_error("Lịch sử hoàn tác không hợp lệ.");
    const Id accountId = (*found)->accountId();
    Money result = account(accountId).openingBalance();
    for (const auto& item : transactions_) {
        if (item.get() != found->get() && item->accountId() == accountId) {
            result = checkedAdd(result, item->signedAmount());
        }
    }
    transactions_.erase(found);
    undoHistory_.pop();
    return true;
}

void FinanceManager::validateState() const {
    if (nextAccountId_ <= 0 || nextTransactionId_ <= 0) {
        throw std::invalid_argument("Bộ cấp ID không hợp lệ.");
    }
    for (const auto& item : accounts_) {
        if (item.first != item.second.id() || item.first >= nextAccountId_) {
            throw std::invalid_argument("ID tài khoản không hợp lệ.");
        }
        static_cast<void>(balance(item.first));
    }
    std::set<Id> ids;
    for (const auto& item : transactions_) {
        if (!item) throw std::invalid_argument("Giao dịch rỗng trong trạng thái.");
        validateEntry(*item);
        if (item->id() >= nextTransactionId_ || !ids.insert(item->id()).second) {
            throw std::invalid_argument("ID giao dịch trùng hoặc bộ cấp ID bị lùi.");
        }
    }
}

} // namespace finance
