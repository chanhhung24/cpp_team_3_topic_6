#include "finance/ReportService.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <iomanip>
#include <limits>
#include <stdexcept>
#include <utility>

namespace finance {

namespace {

class StreamStateGuard {
public:
    explicit StreamStateGuard(std::ostream& stream)
        : stream_(stream), flags_(stream.flags()), fill_(stream.fill()) {}

    ~StreamStateGuard() {
        stream_.flags(flags_);
        stream_.fill(fill_);
    }

    StreamStateGuard(const StreamStateGuard&) = delete;
    StreamStateGuard& operator=(const StreamStateGuard&) = delete;

private:
    std::ostream& stream_;
    std::ios_base::fmtflags flags_;
    char fill_;
};

bool trySafeSubtract(Money left, Money right, Money& outResult) {
    if (right > 0 && left < std::numeric_limits<Money>::min() + right) {
        return false;
    }
    if (right < 0 && left > std::numeric_limits<Money>::max() + right) {
        return false;
    }
    outResult = left - right;
    return true;
}

bool isValidSingleLineText(const std::string& text) {
    if (text.empty()) {
        return false;
    }
    bool hasNonSpace = false;
    for (unsigned char ch : text) {
        if (ch == '\r' || ch == '\n' || ch == '\0') {
            return false;
        }
        if (!std::isspace(ch)) {
            hasNonSpace = true;
        }
    }
    return hasNonSpace;
}

} // namespace

MonthlySummary::MonthlySummary(int month, Money income, Money expense)
    : month_(month), income_(income), expense_(expense) {
    if (month_ < 1 || month_ > 12) {
        throw std::invalid_argument("MonthlySummary month must be between 1 and 12");
    }
    if (income_ < 0) {
        throw std::invalid_argument("MonthlySummary income cannot be negative");
    }
    if (expense_ < 0) {
        throw std::invalid_argument("MonthlySummary expense cannot be negative");
    }
}

BudgetReportRow::BudgetReportRow(std::string category, std::string period, Money limit, Money spent)
    : category_(std::move(category)),
      period_(std::move(period)),
      limit_(limit),
      spent_(spent) {
    if (!isValidSingleLineText(category_)) {
        throw std::invalid_argument("BudgetReportRow category must be non-empty single-line text");
    }
    if (!isValidSingleLineText(period_)) {
        throw std::invalid_argument("BudgetReportRow period must be non-empty single-line text");
    }
    if (limit_ < 0) {
        throw std::invalid_argument("BudgetReportRow limit cannot be negative");
    }
    if (spent_ < 0) {
        throw std::invalid_argument("BudgetReportRow spent cannot be negative");
    }
}

BudgetReportStatus BudgetReportRow::status() const noexcept {
    if (spent_ < limit_) {
        return BudgetReportStatus::Below;
    }
    if (spent_ == limit_) {
        return BudgetReportStatus::Reached;
    }
    return BudgetReportStatus::Exceeded;
}

Money BudgetReportRow::remaining() const {
    Money rem = 0;
    if (!trySafeSubtract(limit_, spent_, rem)) {
        throw std::overflow_error("BudgetReportRow remaining overflow");
    }
    return rem;
}

int ReportService::computeBarLength(Money value, Money maxValue, int maxWidth) {
    if (value <= 0 || maxValue <= 0 || maxWidth <= 0) {
        return 0;
    }
    if (value >= maxValue) {
        return maxWidth;
    }
    if (value <= std::numeric_limits<Money>::max() / maxWidth) {
        return static_cast<int>((value * maxWidth) / maxValue);
    }
    Money divisor = maxValue / maxWidth;
    if (divisor <= 0) {
        return maxWidth;
    }
    Money scaled = value / divisor;
    return static_cast<int>(std::min<Money>(maxWidth, scaled));
}

void ReportService::printAccountsTable(std::ostream& out, const FinanceManager& manager) const {
    StreamStateGuard guard(out);

    out << "\n=== ACCOUNTS SUMMARY ===\n";
    const auto& accMap = manager.accounts();
    if (accMap.empty()) {
        out << "No accounts available.\n";
        return;
    }

    out << std::left << std::setfill(' ')
        << std::setw(6) << "ID"
        << std::setw(22) << "Name"
        << std::setw(12) << "Type"
        << std::right
        << std::setw(18) << "Opening"
        << std::setw(18) << "Balance" << "\n";
    out << std::string(76, '-') << "\n";

    Money totalBalance = 0;
    bool totalOverflow = false;

    for (const auto& [id, acc] : accMap) {
        Money currentBal = manager.balance(id);
        out << std::left
            << std::setw(6) << acc.id()
            << std::setw(22) << acc.name()
            << std::setw(12) << accountTypeName(acc.type())
            << std::right
            << std::setw(18) << acc.openingBalance()
            << std::setw(18) << currentBal << "\n";

        if (!totalOverflow) {
            try {
                totalBalance = checkedAdd(totalBalance, currentBal);
            } catch (const std::overflow_error&) {
                totalOverflow = true;
            }
        }
    }

    out << std::string(76, '-') << "\n";
    if (totalOverflow) {
        out << "Total Balance: OVERFLOW (sum exceeds 64-bit integer range; individual balances above remain valid)\n";
    } else {
        out << "Total Balance: " << totalBalance << "\n";
    }
}

void ReportService::printTransactionsTable(std::ostream& out, const FinanceManager& manager) const {
    StreamStateGuard guard(out);

    out << "\n=== TRANSACTIONS HISTORY ===\n";
    const auto& txs = manager.transactions();
    if (txs.empty()) {
        out << "No transactions recorded.\n";
        return;
    }

    out << std::left << std::setfill(' ')
        << std::setw(6) << "ID"
        << std::setw(8) << "AccID"
        << std::setw(12) << "Type"
        << std::setw(16) << "Category"
        << std::right
        << std::setw(16) << "SignedAmt"
        << "  " << std::left << "Description" << "\n";
    out << std::string(80, '-') << "\n";

    Money totalIncome = 0;
    Money totalExpense = 0;
    Money netTotal = 0;
    bool incomeOverflow = false;
    bool expenseOverflow = false;
    bool netOverflow = false;

    for (const auto& txPtr : txs) {
        if (!txPtr) {
            continue;
        }
        Money signedAmt = txPtr->signedAmount();
        out << std::left
            << std::setw(6) << txPtr->id()
            << std::setw(8) << txPtr->accountId()
            << std::setw(12) << txPtr->type()
            << std::setw(16) << txPtr->category()
            << std::right
            << std::setw(16) << signedAmt
            << "  " << std::left << txPtr->description() << "\n";

        if (signedAmt > 0 && !incomeOverflow) {
            try {
                totalIncome = checkedAdd(totalIncome, signedAmt);
            } catch (const std::overflow_error&) {
                incomeOverflow = true;
            }
        } else if (signedAmt < 0 && !expenseOverflow) {
            try {
                if (signedAmt == std::numeric_limits<Money>::min()) {
                    expenseOverflow = true;
                } else {
                    totalExpense = checkedAdd(totalExpense, -signedAmt);
                }
            } catch (const std::overflow_error&) {
                expenseOverflow = true;
            }
        }

        if (!netOverflow) {
            try {
                netTotal = checkedAdd(netTotal, signedAmt);
            } catch (const std::overflow_error&) {
                netOverflow = true;
            }
        }
    }

    out << std::string(80, '-') << "\n";
    out << "Total Income : " << (incomeOverflow ? "OVERFLOW" : std::to_string(totalIncome)) << "\n";
    out << "Total Expense: " << (expenseOverflow ? "OVERFLOW" : std::to_string(totalExpense)) << "\n";
    out << "Net Change   : " << (netOverflow ? "OVERFLOW" : std::to_string(netTotal)) << "\n";
}

void ReportService::printBudgetTable(std::ostream& out, const std::vector<BudgetReportRow>& budgets) const {
    StreamStateGuard guard(out);

    out << "\n=== BUDGET STATUS ===\n";
    if (budgets.empty()) {
        out << "No budgets configured.\n";
        return;
    }

    out << std::left << std::setfill(' ')
        << std::setw(18) << "Category"
        << std::setw(12) << "Period"
        << std::right
        << std::setw(16) << "Limit"
        << std::setw(16) << "Spent"
        << std::setw(16) << "Remaining"
        << "  " << std::left << "Status" << "\n";
    out << std::string(106, '-') << "\n";

    for (const auto& row : budgets) {
        Money remaining = 0;
        bool remOk = trySafeSubtract(row.limit(), row.spent(), remaining);

        std::string statusText;
        BudgetReportStatus st = row.status();
        if (st == BudgetReportStatus::Below) {
            statusText = "BELOW (Trong han muc, con " +
                         (remOk ? std::to_string(remaining) : std::string("OVERFLOW")) + ")";
        } else if (st == BudgetReportStatus::Reached) {
            statusText = "REACHED (Da dat han muc, con 0)";
        } else {
            Money exceededBy = 0;
            bool excOk = trySafeSubtract(row.spent(), row.limit(), exceededBy);
            statusText = "EXCEEDED (Vuot han muc " +
                         (excOk ? std::to_string(exceededBy) : std::string("OVERFLOW")) + ")";
        }

        out << std::left
            << std::setw(18) << row.category()
            << std::setw(12) << row.period()
            << std::right
            << std::setw(16) << row.limit()
            << std::setw(16) << row.spent()
            << std::setw(16) << (remOk ? std::to_string(remaining) : "OVERFLOW")
            << "  " << std::left << statusText << "\n";
    }
}

void ReportService::printAnnualReport(
    std::ostream& out,
    int year,
    const std::vector<MonthlySummary>& monthlyData,
    bool asciiMode) const {
    StreamStateGuard guard(out);

    std::array<Money, 13> incomeByMonth{};
    std::array<Money, 13> expenseByMonth{};
    std::array<bool, 13> monthOverflow{};

    for (const auto& item : monthlyData) {
        int m = item.month();
        if (m < 1 || m > 12) {
            continue;
        }
        if (!monthOverflow[m]) {
            try {
                incomeByMonth[m] = checkedAdd(incomeByMonth[m], item.income());
                expenseByMonth[m] = checkedAdd(expenseByMonth[m], std::max<Money>(0, item.expense()));
            } catch (const std::overflow_error&) {
                monthOverflow[m] = true;
            }
        }
    }

    Money maxExpense = 0;
    Money annualIncome = 0;
    Money annualExpense = 0;
    bool annualIncomeOverflow = false;
    bool annualExpenseOverflow = false;

    for (int m = 1; m <= 12; ++m) {
        if (expenseByMonth[m] > maxExpense) {
            maxExpense = expenseByMonth[m];
        }
        if (monthOverflow[m]) {
            annualIncomeOverflow = true;
            annualExpenseOverflow = true;
        } else {
            if (!annualIncomeOverflow) {
                try {
                    annualIncome = checkedAdd(annualIncome, incomeByMonth[m]);
                } catch (const std::overflow_error&) {
                    annualIncomeOverflow = true;
                }
            }
            if (!annualExpenseOverflow) {
                try {
                    annualExpense = checkedAdd(annualExpense, expenseByMonth[m]);
                } catch (const std::overflow_error&) {
                    annualExpenseOverflow = true;
                }
            }
        }
    }

    const std::string barUnit = asciiMode ? "#" : "\xE2\x96\x88";
    constexpr int kMaxBarWidth = 30;

    out << "\n=== ANNUAL REPORT & 12-MONTH EXPENSE CHART (" << year << ") ===\n";
    for (int m = 1; m <= 12; ++m) {
        int barLen = computeBarLength(expenseByMonth[m], maxExpense, kMaxBarWidth);
        std::string bar;
        bar.reserve(static_cast<std::size_t>(barLen) * barUnit.size());
        for (int i = 0; i < barLen; ++i) {
            bar += barUnit;
        }

        out << "Month " << std::right << std::setw(2) << std::setfill('0') << m
            << std::setfill(' ')
            << " | Exp: " << std::right << std::setw(14) << expenseByMonth[m]
            << " | " << std::left << std::setw(kMaxBarWidth) << bar << "\n";
    }

    out << std::string(68, '-') << "\n";
    out << "Annual Total Income : "
        << (annualIncomeOverflow ? "OVERFLOW" : std::to_string(annualIncome)) << "\n";
    out << "Annual Total Expense: "
        << (annualExpenseOverflow ? "OVERFLOW" : std::to_string(annualExpense)) << "\n";

    if (annualIncomeOverflow || annualExpenseOverflow) {
        out << "Annual Net          : OVERFLOW\n";
    } else {
        Money net = 0;
        if (trySafeSubtract(annualIncome, annualExpense, net)) {
            out << "Annual Net          : " << net << "\n";
        } else {
            out << "Annual Net          : OVERFLOW\n";
        }
    }
}

} // namespace finance