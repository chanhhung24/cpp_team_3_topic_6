#pragma once

#include "finance/Date.h"
#include "finance/Types.h"

#include <string>

namespace finance {

class RecurringRule {
public:
    RecurringRule(Id id, Id accountId, Money amount, std::string category,
                  std::string description, Date startDate);

    Id id() const { return id_; }
    Id accountId() const { return accountId_; }
    Money amount() const { return amount_; }
    const std::string& category() const { return category_; }
    const std::string& description() const { return description_; }
    const Date& startDate() const { return startDate_; }
    Date dueDate(int year, int month) const;

private:
    Id id_;
    Id accountId_;
    Money amount_;
    std::string category_;
    std::string description_;
    Date startDate_;
};

}
