#pragma once

#include "finance/Types.h"

#include <memory>
#include <string>
#include <vector>

namespace finance {

class Transaction;
enum class AccountType { Cash, Bank, EWallet };
std::string accountTypeName(AccountType type);
AccountType parseAccountType(const std::string& text);

class Account {
public:
    Account(Id id, std::string name, AccountType type, Money openingBalance);
    Id id() const { return id_; }
    const std::string& name() const { return name_; }
    AccountType type() const { return type_; }
    Money openingBalance() const { return openingBalance_; }
    Money balance(const std::vector<std::unique_ptr<Transaction>>& transactions) const;

private:
    Id id_;
    std::string name_;
    AccountType type_;
    Money openingBalance_;
};

} // namespace finance
