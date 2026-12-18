#pragma once

#include "finance/BudgetService.h"
#include "finance/FinanceStorage.h"
#include "finance/InputHelper.h"
#include "finance/RecurringScheduler.h"
#include "finance/ReportService.h"

#include <filesystem>
#include <iosfwd>
#include <optional>
#include <string>

namespace finance {

class ConsoleApp {
public:
    ConsoleApp(std::istream& input, std::ostream& output, std::filesystem::path statePath,
               bool asciiMode = false);
    int run();

private:
    bool save();
    void saveChange();
    bool confirmExit();

    void addAccount();
    void addTransaction(bool income);
    void setBudget();
    void showBudgets() const;
    void addRecurringRule();
    void simulateRecurring();
    void printYear();
    void exportTransactions();
    void warnIfOverBudget(const Budget& budget) const;

    Id readAccount();
    std::optional<Id> readOptionalAccount();
    std::optional<Date> readOptionalDate(const std::string& prompt);
    TransactionFilter readFilter();

    FinanceManager manager_;
    BudgetService budgets_;
    RecurringScheduler scheduler_;
    FinanceStorage storage_;
    InputHelper input_;
    ReportService report_;
    std::ostream& output_;
    bool asciiMode_;
    bool dirty_ = false;
};

} // namespace finance
