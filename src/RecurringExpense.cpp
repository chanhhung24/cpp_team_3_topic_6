#include "finance/RecurringExpense.h"

#include <stdexcept>
#include <utility>

namespace finance {

RecurringExpense::RecurringExpense(Id id, Date date, Money amount, Id accountId,
                                   std::string category, std::string description,
                                   Id ruleId, std::string period)
    : Expense(id, date, amount, accountId, std::move(category), std::move(description)),
      ruleId_(ruleId), period_(std::move(period)) {
    if (ruleId_ <= 0 || period_ != date.monthKey()) {
        throw std::invalid_argument("Mã quy tắc phải dương và kỳ phải khớp tháng giao dịch.");
    }
}

}
