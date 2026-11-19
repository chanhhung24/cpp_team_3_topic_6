#include "finance/Account.h"
#include "finance/Transaction.h"

#include <stdexcept>
#include <utility>

namespace finance {

std::string accountTypeName(AccountType type) {
    switch (type) {
    case AccountType::Cash: return "Cash";
    case AccountType::Bank: return "Bank";
    case AccountType::EWallet: return "E-Wallet";
    }
    throw std::invalid_argument("Loại tài khoản không hợp lệ.");
}

AccountType parseAccountType(const std::string& text) {
    if (text == "Cash") return AccountType::Cash;
    if (text == "Bank") return AccountType::Bank;
    if (text == "E-Wallet") return AccountType::EWallet;
    throw std::invalid_argument("Loại tài khoản phải là Cash, Bank hoặc E-Wallet.");
}

Account::Account(Id id, std::string name, AccountType type, Money openingBalance)
    : id_(id), name_(std::move(name)), type_(type), openingBalance_(openingBalance) {
    if (id <= 0) throw std::invalid_argument("ID tài khoản phải dương.");
    validateText(name_, "Tên tài khoản");
    static_cast<void>(accountTypeName(type_));
}

Money Account::balance(const std::vector<std::unique_ptr<Transaction>>& transactions) const {
    Money result = openingBalance_;
    for (const auto& entry : transactions) {
        if (entry->accountId() == id_) result = checkedAdd(result, entry->signedAmount());
    }
    return result;
}

} // namespace finance
