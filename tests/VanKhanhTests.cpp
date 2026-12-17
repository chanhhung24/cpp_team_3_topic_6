#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "finance/FinanceManager.h"
#include "finance/InputHelper.h"
#include "finance/ReportService.h"

namespace {

bool check(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << "\n";
        return false;
    }
    return true;
}

template <typename Func>
bool expectInvalidArgument(Func&& fn, const std::string& message) {
    try {
        fn();
    } catch (const std::invalid_argument&) {
        return true;
    } catch (...) {
        std::cerr << "[FAIL] " << message << " (unexpected exception type)\n";
        return false;
    }
    std::cerr << "[FAIL] " << message << " (expected std::invalid_argument)\n";
    return false;
}

bool verifyAllTwelveMonthLabels(const std::string& text, const std::string& context) {
    bool ok = true;
    for (int m = 1; m <= 12; ++m) {
        std::string label = (m < 10)
            ? ("Month 0" + std::to_string(m))
            : ("Month " + std::to_string(m));
        ok &= check(text.find(label) != std::string::npos, context + ": missing " + label);
    }

    std::size_t firstMonth10 = text.find("Month 10");
    ok &= check(firstMonth10 != std::string::npos, context + ": Month 10 not found");
    if (firstMonth10 != std::string::npos) {
        ok &= check(
            text.find("Month 10", firstMonth10 + 1) == std::string::npos,
            context + ": duplicate Month 10 detected (left-alignment fill bug)");
    }
    ok &= check(text.find("Month 20") == std::string::npos, context + ": unexpected Month 20");
    ok &= check(text.find("Month 30") == std::string::npos, context + ": unexpected Month 30");
    return ok;
}

bool testInputHelperValidationAndEof() {
    bool ok = true;

    // 1. Test readInt retry on invalid text, out-of-range, then valid input
    {
        std::istringstream in("abc\n   \n12abc\n0\n11\n7\n");
        std::ostringstream out;
        finance::InputHelper helper(in, out);

        auto val = helper.readInt("Enter [1..10]: ", 1, 10);
        ok &= check(val.has_value() && *val == 7, "readInt should retry and return 7");
    }

    // 2. Test readInt stops cleanly on EOF without infinite loop
    {
        std::istringstream in("not_a_number\n");
        std::ostringstream out;
        finance::InputHelper helper(in, out);

        auto val = helper.readInt("Enter number: ", 1, 10);
        ok &= check(!val.has_value(), "readInt should return nullopt on EOF");
    }

    // 3. Test readText trims whitespace and rejects blank lines
    {
        std::istringstream in("   \n\t\n  An uong  \n");
        std::ostringstream out;
        finance::InputHelper helper(in, out);

        auto text = helper.readText("Category: ", "Category");
        ok &= check(text.has_value() && *text == "An uong", "readText should trim and return 'An uong'");
    }

    // 4. Test optional filters keep earlier valid criteria when later filter is skipped or retried
    {
        std::istringstream in("2026-01-01\n\nbad_id\n2\n");
        std::ostringstream out;
        finance::InputHelper helper(in, out);

        std::optional<std::string> fromDate;
        std::optional<std::string> toDate;
        std::optional<long long> accountId;

        auto s1 = helper.readOptionalDateString("From date: ", fromDate);
        auto s2 = helper.readOptionalDateString("To date: ", toDate);
        auto s3 = helper.readOptionalInt("Account ID: ", accountId, 1, 100);

        ok &= check(s1 == finance::InputStatus::Ok && fromDate == "2026-01-01", "fromDate should be kept");
        ok &= check(s2 == finance::InputStatus::Empty && !toDate.has_value(), "toDate should allow empty skip");
        ok &= check(s3 == finance::InputStatus::Ok && accountId == 2, "accountId should retry and keep fromDate");
    }

    // 5. Test date validation including leap year boundaries
    {
        std::istringstream in("2026-02-29\n2026-13-01\n2024-02-29\n");
        std::ostringstream out;
        finance::InputHelper helper(in, out);

        auto dt = helper.readDateString("Date: ");
        ok &= check(dt.has_value() && *dt == "2024-02-29", "readDateString should reject non-leap Feb 29 and accept 2024-02-29");
    }

    return ok;
}

bool testReportServiceEdgeCases() {
    bool ok = true;
    finance::ReportService report;

    // 1. Empty / zero-expense annual chart should render Month 01..Month 12 without division by zero
    {
        std::ostringstream out;
        report.printAnnualReport(out, 2026, {}, true);
        std::string text = out.str();
        ok &= verifyAllTwelveMonthLabels(text, "Empty annual report");
        ok &= check(text.find("Annual Total Expense: 0") != std::string::npos, "Empty annual expense should be 0");
    }

    // 2. Large Money values should scale safely with bar length <= 30 and support ASCII '#'
    {
        const finance::Money huge = 1000000000000000000LL; // 10^18 VND
        int fullLen = finance::ReportService::computeBarLength(huge, huge, 30);
        int halfLen = finance::ReportService::computeBarLength(huge / 2, huge, 30);
        ok &= check(fullLen == 30, "Max bar length must be <= 30");
        ok &= check(halfLen >= 14 && halfLen <= 15, "Half of huge value should scale proportionally without overflow");

        std::vector<finance::MonthlySummary> data = {
            finance::MonthlySummary(1, huge, huge),
            finance::MonthlySummary(6, 0, huge / 2)
        };
        std::ostringstream outAscii;
        report.printAnnualReport(outAscii, 2026, data, true);
        std::string asciiText = outAscii.str();
        ok &= verifyAllTwelveMonthLabels(asciiText, "Large value annual report");
        ok &= check(asciiText.find("##############################") != std::string::npos, "ASCII mode should render 30 '#' characters for max month");
        ok &= check(asciiText.find("\xE2\x96\x88") == std::string::npos, "ASCII mode must not contain UTF-8 block characters");
    }

    // 3. Budget table must distinguish Below (99/100), Reached (100/100), and Exceeded (101/100)
    {
        finance::BudgetReportRow belowRow("An uong", "2026-12", 100, 99);
        finance::BudgetReportRow reachedRow("Di lai", "2026-12", 100, 100);
        finance::BudgetReportRow exceededRow("Mua sam", "2026-12", 100, 101);

        ok &= check(belowRow.status() == finance::BudgetReportStatus::Below && belowRow.remaining() == 1,
                    "99/100 should have Below status and remaining 1");
        ok &= check(reachedRow.status() == finance::BudgetReportStatus::Reached && reachedRow.remaining() == 0,
                    "100/100 should have Reached status and remaining 0");
        ok &= check(exceededRow.status() == finance::BudgetReportStatus::Exceeded && exceededRow.remaining() == -1,
                    "101/100 should have Exceeded status and remaining -1");

        std::ostringstream out;
        report.printBudgetTable(out, {belowRow, reachedRow, exceededRow});
        std::string text = out.str();

        ok &= check(text.find("Trong han muc, con 1") != std::string::npos,
                    "Budget 99/100 should report 'Trong han muc, con 1'");
        ok &= check(text.find("Da dat han muc, con 0") != std::string::npos,
                    "Budget 100/100 should report 'Da dat han muc, con 0'");
        ok &= check(text.find("Vuot han muc 1") != std::string::npos,
                    "Budget 101/100 should report 'Vuot han muc 1'");
    }

    // 4. Sequential reports on the same stream must preserve clean formatting state
    {
        finance::FinanceManager manager;
        manager.addAccount("Cash", finance::AccountType::Cash, 1000);

        std::vector<finance::BudgetReportRow> budgets = {
            finance::BudgetReportRow("Tien nha", "2026-12", 500, 500)
        };
        std::vector<finance::MonthlySummary> monthly = {
            finance::MonthlySummary(1, 2000, 500),
            finance::MonthlySummary(12, 3000, 1000)
        };

        std::ostringstream sharedOut;
        sharedOut << std::left << std::setfill('*');
        report.printAccountsTable(sharedOut, manager);
        report.printBudgetTable(sharedOut, budgets);
        report.printAnnualReport(sharedOut, 2026, monthly, true);

        std::string combined = sharedOut.str();
        ok &= verifyAllTwelveMonthLabels(combined, "Sequential reports on shared stream");
        ok &= check(combined.find("Da dat han muc, con 0") != std::string::npos,
                    "Sequential reports should preserve budget reached output");
    }

    // 5. Account total overflow must not block viewing individual account balances
    {
        finance::FinanceManager manager;
        const finance::Money nearMax = std::numeric_limits<finance::Money>::max() - 100;
        manager.addAccount("Main Bank", finance::AccountType::Bank, nearMax);
        manager.addAccount("Cash Wallet", finance::AccountType::Cash, 5000);

        std::ostringstream out;
        report.printAccountsTable(out, manager);
        std::string text = out.str();

        ok &= check(text.find("Main Bank") != std::string::npos, "Individual account Main Bank must still be displayed");
        ok &= check(text.find(std::to_string(nearMax)) != std::string::npos, "Individual near-max balance must still be displayed");
        ok &= check(text.find("Cash Wallet") != std::string::npos, "Individual account Cash Wallet must still be displayed");
        ok &= check(text.find("OVERFLOW") != std::string::npos, "Total balance overflow should be reported safely");
    }

    // 6. Encapsulation and validation checks on MonthlySummary & BudgetReportRow classes
    {
        ok &= expectInvalidArgument([]() {
            finance::MonthlySummary badMonth(0, 100, 50);
        }, "MonthlySummary should reject month < 1");

        ok &= expectInvalidArgument([]() {
            finance::MonthlySummary badMonthHigh(13, 100, 50);
        }, "MonthlySummary should reject month > 12");

        ok &= expectInvalidArgument([]() {
            finance::MonthlySummary negativeExpense(5, 100, -1);
        }, "MonthlySummary should reject negative expense");

        ok &= expectInvalidArgument([]() {
            finance::BudgetReportRow emptyCat("   ", "2026-12", 100, 50);
        }, "BudgetReportRow should reject blank category");

        ok &= expectInvalidArgument([]() {
            finance::BudgetReportRow multilinePeriod("Food", "2026\n12", 100, 50);
        }, "BudgetReportRow should reject newline in period");

        ok &= expectInvalidArgument([]() {
            finance::BudgetReportRow negativeLimit("Food", "2026-12", -10, 0);
        }, "BudgetReportRow should reject negative limit");
    }

    return ok;
}

bool testAnnualOverflow() {
    const finance::Money max = std::numeric_limits<finance::Money>::max();
    finance::ReportService report;
    bool ok = true;

    {
        std::ostringstream out;
        report.printAnnualReport(out, 2026, {{1, 0, max}, {1, 0, 1}, {2, 0, 10}}, true);
        const auto text = out.str();
        const auto start = text.find("Month 01");
        const auto line = start == std::string::npos ? std::string() :
            text.substr(start, text.find('\n', start) - start);
        ok &= check(line.find("OVERFLOW") != std::string::npos, "Overflowed month must show OVERFLOW");
        ok &= check(line.find('#') == std::string::npos && line.find(std::to_string(max)) == std::string::npos,
                    "Overflowed month must omit the partial total and its bar");
        ok &= check(text.find("Month 02 | Exp:             10 | " + std::string(30, '#')) != std::string::npos,
                    "Valid month must set the chart scale");
        ok &= check(text.find("Annual Total Income : 0") != std::string::npos &&
                    text.find("Annual Total Expense: OVERFLOW") != std::string::npos,
                    "Expense overflow must preserve annual income");
    }
    {
        std::ostringstream out;
        report.printAnnualReport(out, 2026, {{1, max, 2}, {1, 1, 3}, {1, 0, 4}}, true);
        const auto text = out.str();
        ok &= check(text.find("Month 01 | Exp:              9") != std::string::npos &&
                    text.find("Annual Total Expense: 9") != std::string::npos &&
                    text.find("Annual Total Income : OVERFLOW") != std::string::npos,
                    "Income overflow must preserve all expenses in the same month");
    }
    {
        std::ostringstream out;
        report.printAnnualReport(out, 2026, {{1, 3, max}, {2, 4, 1}}, true);
        const auto text = out.str();
        ok &= check(text.find("Month 01 | Exp: " + std::to_string(max)) != std::string::npos &&
                    text.find("Annual Total Income : 7") != std::string::npos &&
                    text.find("Annual Total Expense: OVERFLOW") != std::string::npos,
                    "Annual overflow must preserve valid monthly values and the income total");
    }
    return ok;
}

} // namespace

int main() {
    bool allPassed = true;
    allPassed &= testInputHelperValidationAndEof();
    allPassed &= testReportServiceEdgeCases();
    allPassed &= testAnnualOverflow();

    if (!allPassed) {
        std::cerr << "VanKhanhTests FAILED.\n";
        return 1;
    }
    std::cout << "All VanKhanhTests PASSED.\n";
    return 0;
}
