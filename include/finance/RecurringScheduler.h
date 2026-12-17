#pragma once

#include "finance/RecurringRule.h"

#include <cstddef>
#include <map>
#include <string>

namespace finance {

class FinanceManager;
class FinanceStorage;

class RecurringScheduler {
public:
    Id addRule(const FinanceManager& manager, Id accountId, Money amount,
               std::string category, std::string description, Date start);
    std::size_t simulate(FinanceManager& manager, const Date& target);

    const std::map<Id, RecurringRule>& rules() const { return rules_; }
    Id nextRuleId() const { return nextRuleId_; }

private:
    friend class FinanceStorage;
    std::map<Id, RecurringRule> rules_;
    Id nextRuleId_ = 1;
};

}
