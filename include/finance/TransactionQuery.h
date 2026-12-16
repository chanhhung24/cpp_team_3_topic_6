#pragma once

#include "finance/Date.h"
#include "finance/FinanceManager.h"
#include "finance/Transaction.h"
#include "finance/Types.h"

#include <optional>
#include <string>
#include <vector>

namespace finance {

// Every condition is optional; set conditions are combined with AND.
// Date bounds are inclusive. An empty filter matches every transaction.
class TransactionFilter {
public:
    TransactionFilter(std::optional<Date> from = std::nullopt, std::optional<Date> to = std::nullopt,
                      std::optional<std::string> category = std::nullopt,
                      std::optional<Id> accountId = std::nullopt);

    const std::optional<Date>& from() const { return from_; }
    const std::optional<Date>& to() const { return to_; }
    const std::optional<std::string>& category() const { return category_; }
    const std::optional<Id>& accountId() const { return accountId_; }

    bool matches(const Transaction& transaction) const;

private:
    std::optional<Date> from_;
    std::optional<Date> to_;
    std::optional<std::string> category_;
    std::optional<Id> accountId_;
};

class TransactionQuery {
public:
    // Returns matching transactions sorted by date, then ID. Pointers stay owned by
    // the manager and must not be kept across record, undo or load.
    // Throws std::invalid_argument if the filter's account does not exist.
    static std::vector<const Transaction*> query(const FinanceManager& manager,
                                                 const TransactionFilter& filter = {});
};

} // namespace finance
