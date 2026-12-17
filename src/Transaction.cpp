#include "finance/TransactionModels.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace finance {

const std::vector<std::string>& incomeCategories() {
    static const std::vector<std::string> categories = {"Lương", "Khác"};
    return categories;
}

const std::vector<std::string>& expenseCategories() {
    static const std::vector<std::string> categories = {
        "Ăn uống", "Đi lại", "Nhà ở", "Học tập", "Giải trí", "Khác"
    };
    return categories;
}

bool isCategory(const std::string& category, bool income) {
    const auto& list = income ? incomeCategories() : expenseCategories();
    return std::find(list.begin(), list.end(), category) != list.end();
}

TransactionRecord::TransactionRecord(Id id, Date date, Money amount, Id accountId, std::string category,
                                     std::string description, bool income)
    : id_(id), date_(date), amount_(amount), accountId_(accountId),
      category_(std::move(category)), description_(std::move(description)) {
    if (id_ <= 0) throw std::invalid_argument("ID giao dịch phải dương.");
    if (accountId_ <= 0) throw std::invalid_argument("ID tài khoản phải dương.");
    if (amount_ <= 0) throw std::invalid_argument("Số tiền giao dịch phải dương.");
    if (!isCategory(category_, income)) {
        throw std::invalid_argument(income ? "Danh mục thu không hợp lệ." : "Danh mục chi không hợp lệ.");
    }
    validateText(description_, "Mô tả");
}

Income::Income(Id id, Date date, Money amount, Id accountId, std::string category, std::string description)
    : TransactionRecord(id, date, amount, accountId, std::move(category), std::move(description), true) {}

Expense::Expense(Id id, Date date, Money amount, Id accountId, std::string category, std::string description)
    : TransactionRecord(id, date, amount, accountId, std::move(category), std::move(description), false) {}

}
