#pragma once

#include <ostream>
#include <string>
#include <vector>

#include "finance/FinanceManager.h"
#include "finance/Types.h"

namespace finance {

enum class BudgetReportStatus {
    Below,
    Reached,
    Exceeded
};

class MonthlySummary {
public:
    MonthlySummary() = default;
    MonthlySummary(int month, Money income, Money expense);

    int month() const noexcept { return month_; }
    Money income() const noexcept { return income_; }
    Money expense() const noexcept { return expense_; }

private:
    int month_ = 1;       // 1..12
    Money income_ = 0;    // non-negative total income in that month
    Money expense_ = 0;   // non-negative total expense in that month
};

class BudgetReportRow {
public:
    BudgetReportRow() = default;
    BudgetReportRow(std::string category, std::string period, Money limit, Money spent);

    const std::string& category() const noexcept { return category_; }
    const std::string& period() const noexcept { return period_; }
    Money limit() const noexcept { return limit_; }
    Money spent() const noexcept { return spent_; }

    BudgetReportStatus status() const noexcept;
    Money remaining() const;

private:
    std::string category_;
    std::string period_;
    Money limit_ = 0;
    Money spent_ = 0;
};

class ReportService {
public:
    ReportService() = default;

    // Print all accounts with individual balances; safe against total overflow
    void printAccountsTable(std::ostream& out, const FinanceManager& manager) const;

    // Print transaction history table and summary totals
    void printTransactionsTable(std::ostream& out, const FinanceManager& manager) const;

    void printTransactionsTable(std::ostream& out, const std::vector<const Transaction*>& transactions) const;

    // Print budget table showing BELOW, REACHED, and EXCEEDED statuses
    void printBudgetTable(std::ostream& out, const std::vector<BudgetReportRow>& budgets) const;

    // Print annual summary and 12-month expense ASCII/UTF-8 bar chart (max bar width <= 30)
    void printAnnualReport(
        std::ostream& out,
        int year,
        const std::vector<MonthlySummary>& monthlyData,
        bool asciiMode = false) const;

    static int computeBarLength(Money value, Money maxValue, int maxWidth = 30);
};

} // namespace finance
