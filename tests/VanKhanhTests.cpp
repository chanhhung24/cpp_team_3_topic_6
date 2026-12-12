#include <iostream>
#include <limits>
#include <sstream>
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

    // 1. Empty / zero-expense annual chart should not divide by zero
    {
        std::ostringstream out;
        report.printAnnualReport(out, 2026, {}, true);
        std::string text = out.str();
        ok &= check(text.find("Month 01") != std::string::npos, "Annual report should print Month 01");
        ok &= check(text.find("Month 12") != std::string::npos, "Annual report should print Month 12");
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
            {1, huge, huge},
            {6, 0, huge / 2}
        };
        std::ostringstream outAscii;
        report.printAnnualReport(outAscii, 2026, data, true);
        std::string asciiText = outAscii.str();
        ok &= check(asciiText.find("##############################") != std::string::npos, "ASCII mode should render 30 '#' characters for max month");
        ok &= check(asciiText.find("\xE2\x96\x88") == std::string::npos, "ASCII mode must not contain UTF-8 block characters");
    }

    // 3. Account total overflow must not block viewing individual account balances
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

    return ok;
}

} // namespace

int main() {
    bool allPassed = true;
    allPassed &= testInputHelperValidationAndEof();
    allPassed &= testReportServiceEdgeCases();

    if (!allPassed) {
        std::cerr << "VanKhanhTests FAILED.\n";
        return 1;
    }
    std::cout << "All VanKhanhTests PASSED.\n";
    return 0;
}