#pragma once

#include <ostream>
#include <string>
#include <vector>

#include "finance/FinanceManager.h"
#include "finance/Types.h"

namespace finance {

struct MonthlySummary {
    int month = 1; // 1..12
    Money income = 0;
    Money expense = 0; // non-negative total expense in that month
};

struct BudgetReportRow {
    std::string category;
    std::string period;
    Money limit = 0;
    Money spent = 0;
};

class ReportService {
public:
    ReportService() = default;

    // Print all accounts with individual balances; safe against total overflow
    void printAccountsTable(std::ostream& out, const FinanceManager& manager) const;

    // Print transaction history table and summary totals
    void printTransactionsTable(std::ostream& out, const FinanceManager& manager) const;

    // Print budget table showing WITHIN vs EXCEEDED status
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