#include "finance/Date.h"
#include "finance/FinanceManager.h"
#include "finance/TransactionModels.h"

#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
using namespace finance;

void check(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void rejects(const std::function<void()>& action, const std::string& message) {
    try { action(); }
    catch (const std::invalid_argument&) { return; }
    throw std::runtime_error("Expected invalid_argument: " + message);
}

void dateConstructionAndFormat() {
    const Date date(2024, 3, 5);
    check(date.year() == 2024 && date.month() == 3 && date.day() == 5, "Getters");
    check(date.str() == "2024-03-05", "str pads month/day");
    check(date.monthKey() == "2024-03", "monthKey");
    check(Date(1900, 1, 1).str() == "1900-01-01", "Lower bound");
    check(Date(9999, 12, 31).str() == "9999-12-31", "Upper bound");
}

void dateRejectsInvalidValues() {
    rejects([] { Date(1899, 12, 31); }, "Year below 1900");
    rejects([] { Date(10000, 1, 1); }, "Year above 9999");
    rejects([] { Date(2024, 0, 1); }, "Month 0");
    rejects([] { Date(2024, 13, 1); }, "Month 13");
    rejects([] { Date(2024, 1, 0); }, "Day 0");
    rejects([] { Date(2024, 1, 32); }, "January 32");
    rejects([] { Date(2024, 4, 31); }, "April 31");
    rejects([] { Date(2024, 6, 31); }, "June 31");
    rejects([] { Date(2024, 9, 31); }, "September 31");
    rejects([] { Date(2024, 11, 31); }, "November 31");
    rejects([] { Date(-1, 1, 1); }, "Negative year");
}

void leapYears() {
    check(Date::isLeapYear(2024), "2024 leap");
    check(Date::isLeapYear(2000), "2000 leap (divisible by 400)");
    check(!Date::isLeapYear(1900), "1900 not leap (divisible by 100)");
    check(!Date::isLeapYear(2023), "2023 not leap");
    check(Date::daysInMonth(2024, 2) == 29, "Feb 2024");
    check(Date::daysInMonth(2000, 2) == 29, "Feb 2000");
    check(Date::daysInMonth(1900, 2) == 28, "Feb 1900");
    check(Date::daysInMonth(2023, 2) == 28, "Feb 2023");
    check(Date::daysInMonth(9999, 12) == 31, "Dec 9999");
    check(Date::daysInMonth(2023, 4) == 30, "April");
    check(Date(2024, 2, 29).day() == 29, "Feb 29 leap year accepted");
    check(Date(2000, 2, 29).day() == 29, "Feb 29 2000 accepted");
    rejects([] { Date(2023, 2, 29); }, "Feb 29 non-leap");
    rejects([] { Date(1900, 2, 29); }, "Feb 29 1900");
    rejects([] { Date(2024, 2, 30); }, "Feb 30");
    rejects([] { Date::daysInMonth(2024, 13); }, "daysInMonth month 13");
    rejects([] { Date::daysInMonth(1899, 1); }, "daysInMonth year 1899");
}

void parseStrictFormat() {
    check(Date::parse("2024-02-29") == Date(2024, 2, 29), "Parse leap day");
    check(Date::parse("1900-01-01") == Date(1900, 1, 1), "Parse lower bound");
    check(Date::parse("9999-12-31") == Date(9999, 12, 31), "Parse upper bound");
    check(Date::parse("2023-12-31").str() == "2023-12-31", "Parse/str round trip");
    const std::vector<std::string> invalid = {
        "", "2024-1-05", "2024-01-5", "24-01-05", "2024/01/05", "2024-01-05 ",
        " 2024-01-05", "2024-0a-05", "+024-01-05", "2024-01-0-", "20240105",
        "2024-13-01", "2024-00-10", "2023-02-29", "1899-12-31", "2024-04-31",
        "2024-01-05\n", "2024--1-05"
    };
    for (const auto& text : invalid) {
        rejects([&text] { Date::parse(text); }, "Parse \"" + text + "\"");
    }
}

void monthValidation() {
    Date::validateMonth("2024-01");
    Date::validateMonth("1900-12");
    Date::validateMonth("9999-01");
    const std::vector<std::string> invalid = {
        "", "2024-1", "2024-13", "2024-00", "1899-12", "2024/01", "2024-01-01", "2024-0a", " 2024-01"
    };
    for (const auto& text : invalid) {
        rejects([&text] { Date::validateMonth(text); }, "Month \"" + text + "\"");
    }
}

void comparisons() {
    const Date a(2024, 1, 31);
    const Date b(2024, 2, 1);
    const Date c(2025, 1, 1);
    check(a < b && b < c && a < c, "Ordering across month/year");
    check(!(b < a) && !(a < a), "Strict ordering");
    check(a == Date(2024, 1, 31) && a != b, "Equality");
    check(a <= a && a <= b && !(b <= a), "Less or equal");
    check(Date(2023, 12, 31) < Date(2024, 1, 1), "Year boundary");
    Date copy = a;
    copy = c;
    check(copy == c, "Copy assignment");
}

// ---- MH2: real transaction models ----

static_assert(std::is_abstract<TransactionRecord>::value, "TransactionRecord must stay abstract");
static_assert(std::is_base_of<Transaction, TransactionRecord>::value, "Record implements Transaction");
static_assert(!std::is_final<Expense>::value, "Expense must allow RecurringExpense to derive");
static_assert(std::has_virtual_destructor<Transaction>::value, "Polymorphic delete through Transaction");

const Date kDay(2024, 9, 1);

void categories() {
    check(incomeCategories().size() == 2, "Two income categories");
    check(expenseCategories().size() == 6, "Six expense categories");
    check(isCategory("Lương", true) && isCategory("Khác", true), "Income categories");
    for (const char* name : {"Ăn uống", "Đi lại", "Nhà ở", "Học tập", "Giải trí", "Khác"}) {
        check(isCategory(name, false), std::string("Expense category ") + name);
    }
    check(!isCategory("Lương", false), "Salary is not an expense");
    check(!isCategory("Ăn uống", true), "Food is not income");
    check(!isCategory("", true) && !isCategory("luong", true) && !isCategory("Khác ", false),
          "Exact match only");
}

void modelsStoreDataAndSign() {
    const Income income(1, kDay, 5000000, 2, "Lương", "Lương tháng 9");
    check(income.id() == 1 && income.accountId() == 2 && income.amount() == 5000000, "Income fields");
    check(income.date() == kDay && income.category() == "Lương", "Income date/category");
    check(income.description() == "Lương tháng 9", "Income description");
    check(income.type() == "Income" && income.signedAmount() == 5000000, "Income is positive");
    check(income.ruleId() == 0 && income.period().empty(), "Manual metadata defaults");

    const Expense expense(2, Date(2024, 9, 2), 200000, 2, "Ăn uống", "Ăn trưa");
    check(expense.type() == "Expense" && expense.amount() == 200000, "Expense type/amount");
    check(expense.signedAmount() == -200000, "Expense is negative");
    check(expense.ruleId() == 0 && expense.period().empty(), "Expense metadata defaults");
}

void polymorphismThroughInterface() {
    std::vector<std::unique_ptr<Transaction>> items;
    items.push_back(std::make_unique<Income>(1, kDay, 300, 1, "Khác", "Thu"));
    items.push_back(std::make_unique<Expense>(2, kDay, 100, 1, "Khác", "Chi"));
    Money total = 0;
    for (const auto& item : items) total = checkedAdd(total, item->signedAmount());
    check(total == 200, "Virtual signedAmount through base pointer");
    check(items[0]->type() == "Income" && items[1]->type() == "Expense", "Virtual type");
    check(items[1]->date().str() == "2024-09-01", "Date via interface");
}

void modelsRejectInvalidData() {
    rejects([] { Income(0, kDay, 100, 1, "Lương", "x"); }, "ID 0");
    rejects([] { Income(-1, kDay, 100, 1, "Lương", "x"); }, "Negative ID");
    rejects([] { Income(1, kDay, 100, 0, "Lương", "x"); }, "Account ID 0");
    rejects([] { Income(1, kDay, 0, 1, "Lương", "x"); }, "Amount 0");
    rejects([] { Expense(1, kDay, -5, 1, "Ăn uống", "x"); }, "Negative amount");
    rejects([] { Income(1, kDay, 100, 1, "Ăn uống", "x"); }, "Expense category on income");
    rejects([] { Expense(1, kDay, 100, 1, "Lương", "x"); }, "Income category on expense");
    rejects([] { Expense(1, kDay, 100, 1, "Mua sắm", "x"); }, "Unknown category");
    rejects([] { Expense(1, kDay, 100, 1, "Ăn uống", ""); }, "Empty description");
    rejects([] { Expense(1, kDay, 100, 1, "Ăn uống", "   "); }, "Blank description");
    rejects([] { Expense(1, kDay, 100, 1, "Ăn uống", "a\nb"); }, "Multi-line description");
    rejects([] { Income(1, kDay, 100, 1, "Lương", "a\rb"); }, "Carriage return");
}

void recordIntoCore() {
    FinanceManager manager;
    const Id wallet = manager.addAccount("Ví", AccountType::EWallet, 0);
    manager.record(std::make_unique<Income>(manager.nextTransactionId(), kDay, 5000000, wallet, "Lương", "Lương"));
    manager.record(std::make_unique<Expense>(manager.nextTransactionId(), Date(2024, 9, 3), 200000, wallet,
                                             "Ăn uống", "Ăn tối"));
    check(manager.balance(wallet) == 4800000, "5.000.000 - 200.000 = 4.800.000");
    check(manager.totalBalance() == 4800000, "Total balance");
    check(manager.transactions().size() == 2, "Two records");
    check(manager.transactions()[1]->category() == "Ăn uống", "Manager keeps real model");

    check(manager.undoLastManualTransaction(), "Undo expense");
    check(manager.balance(wallet) == 5000000, "Balance after undo");
    check(manager.nextTransactionId() == 3, "IDs are not reused after undo");
    check(manager.undoLastManualTransaction(), "Undo income");
    check(manager.balance(wallet) == 0 && manager.transactions().empty(), "Back to opening balance");

    rejects([&] { manager.record(std::make_unique<Income>(99, kDay, 100, wallet, "Lương", "x")); },
            "Core rejects wrong ID");
    rejects([&] {
        manager.record(std::make_unique<Expense>(manager.nextTransactionId(), kDay, 100, 42, "Khác", "x"));
    }, "Core rejects unknown account");
}

}

int main() {
    const std::vector<std::pair<std::string, std::function<void()>>> tests = {
        {"date_construct_format", dateConstructionAndFormat},
        {"date_invalid_values", dateRejectsInvalidValues},
        {"date_leap_years", leapYears},
        {"date_parse_strict", parseStrictFormat},
        {"date_validate_month", monthValidation},
        {"date_comparisons", comparisons},
        {"model_categories", categories},
        {"model_fields_and_sign", modelsStoreDataAndSign},
        {"model_polymorphism", polymorphismThroughInterface},
        {"model_invalid_data", modelsRejectInvalidData},
        {"model_record_into_core", recordIntoCore}
    };
    int failures = 0;
    for (const auto& test : tests) {
        try { test.second(); std::cout << "PASS " << test.first << '\n'; }
        catch (const std::exception& error) {
            ++failures;
            std::cerr << "FAIL " << test.first << ": " << error.what() << '\n';
        }
    }
    return failures == 0 ? 0 : 1;
}
