#pragma once

#include "finance/TransactionModels.h"

namespace finance {

class RecurringExpense final : public Expense {
public:
    RecurringExpense(Id id, Date date, Money amount, Id accountId, std::string category,
                     std::string description, Id ruleId, std::string period);

    std::string type() const override { return "RecurringExpense"; }
    Id ruleId() const override { return ruleId_; }
    std::string period() const override { return period_; }

private:
    Id ruleId_;
    std::string period_;
};

}
