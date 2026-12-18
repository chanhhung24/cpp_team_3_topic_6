#include "finance/ReportService.h"

#include "finance/Date.h"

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

    out << "\n=== TỔNG HỢP TÀI KHOẢN ===\n";
    const auto& accMap = manager.accounts();
    if (accMap.empty()) {
        out << "Chưa có tài khoản.\n";
        return;
    }

    out << std::left << std::setfill(' ')
        << std::setw(6) << "ID"
        << std::setw(22) << "Tên"
        << std::setw(18) << "Loại"
        << std::right
        << std::setw(18) << "Đầu kỳ"
        << std::setw(18) << "Số dư" << "\n";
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
        out << "Tổng số dư: OVERFLOW (vượt phạm vi số nguyên 64 bit)\n";
    } else {
        out << "Tổng số dư: " << totalBalance << "\n";
    }
}

void ReportService::printTransactionsTable(std::ostream& out, const FinanceManager& manager) const {
    std::vector<const Transaction*> transactions;
    transactions.reserve(manager.transactions().size());
    for (const auto& item : manager.transactions()) transactions.push_back(item.get());
    printTransactionsTable(out, transactions);
}

void ReportService::printTransactionsTable(std::ostream& out,
                                           const std::vector<const Transaction*>& txs) const {
    StreamStateGuard guard(out);

    out << "\n=== GIAO DỊCH ===\n";
    if (txs.empty()) {
        out << "Không có giao dịch phù hợp.\n";
        return;
    }

    out << std::left << std::setfill(' ')
        << std::setw(6) << "ID"
        << std::setw(12) << "Ngày"
        << std::setw(8) << "TK ID"
        << std::setw(18) << "Loại"
        << std::setw(16) << "Danh mục"
        << std::right
        << std::setw(16) << "Số tiền (VND)"
        << "  " << std::left << "Mô tả" << "\n";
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
            << std::setw(12) << txPtr->date().str()
            << std::setw(8) << txPtr->accountId()
            << std::setw(18) << txPtr->type()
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
    out << "Tổng thu     : " << (incomeOverflow ? "OVERFLOW" : std::to_string(totalIncome)) << "\n";
    out << "Tổng chi     : " << (expenseOverflow ? "OVERFLOW" : std::to_string(totalExpense)) << "\n";
    out << "Thu trừ chi  : " << (netOverflow ? "OVERFLOW" : std::to_string(netTotal)) << "\n";
}

void ReportService::printBudgetTable(std::ostream& out, const std::vector<BudgetReportRow>& budgets) const {
    StreamStateGuard guard(out);

    out << "\n=== TRẠNG THÁI NGÂN SÁCH ===\n";
    if (budgets.empty()) {
        out << "Chưa đặt ngân sách.\n";
        return;
    }

    out << std::left << std::setfill(' ')
        << std::setw(18) << "Danh mục"
        << std::setw(12) << "Tháng"
        << std::right
        << std::setw(16) << "Hạn mức"
        << std::setw(16) << "Đã chi"
        << std::setw(16) << "Còn lại"
        << "  " << std::left << "Trạng thái" << "\n";
    out << std::string(106, '-') << "\n";

    for (const auto& row : budgets) {
        Money remaining = 0;
        bool remOk = trySafeSubtract(row.limit(), row.spent(), remaining);

        std::string statusText;
        BudgetReportStatus st = row.status();
        if (st == BudgetReportStatus::Below) {
            statusText = "BELOW (Trong hạn mức, còn " +
                         (remOk ? std::to_string(remaining) : std::string("OVERFLOW")) + ")";
        } else if (st == BudgetReportStatus::Reached) {
            statusText = "REACHED (Đã đạt hạn mức, còn 0)";
        } else {
            Money exceededBy = 0;
            bool excOk = trySafeSubtract(row.spent(), row.limit(), exceededBy);
            statusText = "EXCEEDED (Vượt hạn mức " +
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
    std::array<bool, 13> incomeOverflowByMonth{};
    std::array<bool, 13> expenseOverflowByMonth{};

    const auto addToTotal = [](Money& total, bool& overflow, Money amount) {
        if (!overflow) {
            try {
                total = checkedAdd(total, amount);
            } catch (const std::overflow_error&) {
                overflow = true;
            }
        }
    };

    for (const auto& item : monthlyData) {
        const int month = item.month();
        addToTotal(incomeByMonth[month], incomeOverflowByMonth[month], item.income());
        addToTotal(expenseByMonth[month], expenseOverflowByMonth[month], item.expense());
    }

    Money maxExpense = 0;
    Money annualIncome = 0;
    Money annualExpense = 0;
    bool annualIncomeOverflow = false;
    bool annualExpenseOverflow = false;

    for (int m = 1; m <= 12; ++m) {
        annualIncomeOverflow = annualIncomeOverflow || incomeOverflowByMonth[m];
        annualExpenseOverflow = annualExpenseOverflow || expenseOverflowByMonth[m];
        addToTotal(annualIncome, annualIncomeOverflow, incomeByMonth[m]);
        addToTotal(annualExpense, annualExpenseOverflow, expenseByMonth[m]);

        if (!expenseOverflowByMonth[m]) {
            maxExpense = std::max(maxExpense, expenseByMonth[m]);
        }
    }

    const std::string barUnit = asciiMode ? "#" : "\xE2\x96\x88";
    constexpr int kMaxBarWidth = 30;

    out << "\n=== BÁO CÁO NĂM VÀ BIỂU ĐỒ CHI TIÊU (" << year << ") ===\n";
    for (int m = 1; m <= 12; ++m) {
        const int barLen = expenseOverflowByMonth[m] ? 0 :
            computeBarLength(expenseByMonth[m], maxExpense, kMaxBarWidth);
        std::string bar;
        bar.reserve(static_cast<std::size_t>(barLen) * barUnit.size());
        for (int i = 0; i < barLen; ++i) {
            bar += barUnit;
        }

        out << "Tháng " << std::right << std::setw(2) << std::setfill('0') << m
            << std::setfill(' ')
            << " | Chi: " << std::right << std::setw(14)
            << (expenseOverflowByMonth[m] ? "OVERFLOW" : std::to_string(expenseByMonth[m]))
            << " | " << std::left << std::setw(kMaxBarWidth) << bar << "\n";
    }

    out << std::string(68, '-') << "\n";
    out << "Tổng thu năm : "
        << (annualIncomeOverflow ? "OVERFLOW" : std::to_string(annualIncome)) << "\n";
    out << "Tổng chi năm : "
        << (annualExpenseOverflow ? "OVERFLOW" : std::to_string(annualExpense)) << "\n";

    if (annualIncomeOverflow || annualExpenseOverflow) {
        out << "Thu trừ chi năm: OVERFLOW\n";
    } else {
        Money net = 0;
        if (trySafeSubtract(annualIncome, annualExpense, net)) {
            out << "Thu trừ chi năm: " << net << "\n";
        } else {
            out << "Thu trừ chi năm: OVERFLOW\n";
        }
    }
}

} // namespace finance