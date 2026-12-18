#include "finance/TransactionQuery.h"

#include "finance/TransactionModels.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace finance {

std::vector<const Transaction*> FinanceManager::queryTransactions(const TransactionFilter& filter) const {
    return TransactionQuery::query(*this, filter);
}

TransactionFilter::TransactionFilter(std::optional<Date> from, std::optional<Date> to,
                                     std::optional<std::string> category, std::optional<Id> accountId)
    : from_(std::move(from)), to_(std::move(to)), category_(std::move(category)), accountId_(accountId) {
    if (from_ && to_ && *to_ < *from_) {
        throw std::invalid_argument("Ngày bắt đầu phải trước hoặc bằng ngày kết thúc.");
    }
    if (category_ && !isCategory(*category_, true) && !isCategory(*category_, false)) {
        throw std::invalid_argument("Danh mục lọc không hợp lệ.");
    }
    if (accountId_ && *accountId_ <= 0) {
        throw std::invalid_argument("ID tài khoản lọc phải dương.");
    }
}

bool TransactionFilter::matches(const Transaction& transaction) const {
    if (accountId_ && transaction.accountId() != *accountId_) return false;
    if (category_ && transaction.category() != *category_) return false;
    if (from_ && transaction.date() < *from_) return false;
    if (to_ && *to_ < transaction.date()) return false;
    return true;
}

std::vector<const Transaction*> TransactionQuery::query(const FinanceManager& manager,
                                                        const TransactionFilter& filter) {
    if (filter.accountId()) static_cast<void>(manager.account(*filter.accountId()));
    std::vector<const Transaction*> result;
    for (const auto& item : manager.transactions()) {
        if (filter.matches(*item)) result.push_back(item.get());
    }
    std::sort(result.begin(), result.end(), [](const Transaction* left, const Transaction* right) {
        if (left->date() == right->date()) return left->id() < right->id();
        return left->date() < right->date();
    });
    return result;
}

} // namespace finance
