#pragma once

#include "finance/Date.h"
#include "finance/Transaction.h"
#include "finance/Types.h"

#include <string>
#include <vector>

namespace finance {

const std::vector<std::string>& incomeCategories();
const std::vector<std::string>& expenseCategories();
bool isCategory(const std::string& category, bool income);

class TransactionRecord : public Transaction {
public:
    Id id() const override { return id_; }
    Id accountId() const override { return accountId_; }
    Money amount() const override { return amount_; }
    const Date& date() const override { return date_; }
    const std::string& category() const override { return category_; }
    const std::string& description() const override { return description_; }

protected:
    TransactionRecord(Id id, Date date, Money amount, Id accountId, std::string category,
                      std::string description, bool income);

private:
    Id id_;
    Date date_;
    Money amount_;
    Id accountId_;
    std::string category_;
    std::string description_;
};

class Income final : public TransactionRecord {
public:
    Income(Id id, Date date, Money amount, Id accountId, std::string category, std::string description);
    Money signedAmount() const override { return amount(); }
    std::string type() const override { return "Income"; }
};
.
class Expense : public TransactionRecord {
public:
    Expense(Id id, Date date, Money amount, Id accountId, std::string category, std::string description);
    Money signedAmount() const override { return -amount(); }
    std::string type() const override { return "Expense"; }
};

}
