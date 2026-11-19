#pragma once

#include "finance/Types.h"

#include <string>

namespace finance {

class Date;

// Shared interface only. Minh Huy implements real transaction/date classes;
// Bao Long implements RecurringExpense. The core does not depend on their data layout.
class Transaction {
public:
    virtual ~Transaction() = default;
    virtual Id id() const = 0;
    virtual Id accountId() const = 0;
    virtual Money amount() const = 0;
    virtual Money signedAmount() const = 0;
    virtual std::string type() const = 0;
    virtual const Date& date() const = 0;
    virtual const std::string& category() const = 0;
    virtual const std::string& description() const = 0;
    virtual Id ruleId() const { return 0; }
    virtual std::string period() const { return ""; }
};

} // namespace finance
