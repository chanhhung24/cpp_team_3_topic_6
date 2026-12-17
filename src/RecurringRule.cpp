#include "finance/RecurringRule.h"

#include "finance/TransactionModels.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace finance {

RecurringRule::RecurringRule(Id id, Id accountId, Money amount, std::string category,
                             std::string description, Date startDate)
    : id_(id), accountId_(accountId), amount_(amount), category_(std::move(category)),
      description_(std::move(description)), startDate_(startDate) {
    if (id_ <= 0 || accountId_ <= 0 || amount_ <= 0) {
        throw std::invalid_argument("Mã quy tắc, mã tài khoản và số tiền phải dương.");
    }
    if (!isCategory(category_, false)) {
        throw std::invalid_argument("Danh mục chi định kỳ không hợp lệ.");
    }
    validateText(description_, "Mô tả");
}

Date RecurringRule::dueDate(int year, int month) const {
    return Date(year, month, std::min(startDate_.day(), Date::daysInMonth(year, month)));
}

}
