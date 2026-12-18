#include "finance/ConsoleApp.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
namespace fs = std::filesystem;
using namespace finance;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

class TempDirectory {
public:
    TempDirectory() {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = fs::temp_directory_path() / ("student-finance-console-" + std::to_string(stamp));
        if (!fs::create_directory(path_)) throw std::runtime_error("Cannot create test directory");
    }
    ~TempDirectory() {
        std::error_code error;
        fs::remove_all(path_, error);
    }
    TempDirectory(const TempDirectory&) = delete;
    TempDirectory& operator=(const TempDirectory&) = delete;
    const fs::path& path() const { return path_; }

private:
    fs::path path_;
};

std::string readFile(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    check(static_cast<bool>(input), "Expected an output file");
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

int runApp(const fs::path& state, const std::string& commands, std::string& transcript) {
    std::istringstream input(commands);
    std::ostringstream output;
    const int code = ConsoleApp(input, output, state, true).run();
    transcript = output.str();
    return code;
}

void testProjectFlow() {
    TempDirectory temp;
    const auto state = temp.path() / "state.csv";
    const auto exported = temp.path() / "filtered.csv";
    std::string transcript;
    const std::string commands =
        "sai\n"
        "2\nTiền mặt\n1\n0\n2\nNgân hàng\n2\n0\n2\nVí\n3\n0\n"
        "3\n99\n1\n2026-02-30\n2026-01-02\n1\n5000000\nLương tháng 1\n"
        "6\n1\n2026-13\n2026-01\n100000\n"
        "4\n1\n2026-01-03\n1\n200000\nĂn trưa\n"
        "8\n1\n2026-01-31\n3\n1000000\nTiền nhà\n"
        "9\n2026-02-28\n9\n2026-02-28\n"
        "5\n2026-01-01\n2025-01-31\n2026-01-31\n3\n99\n1\n"
        "10\n2026\n1\n"
        "11\n2026-01-01\n2026-01-31\n3\n1\n" + exported.string() +
        "\n0\n";
    check(runApp(state, commands, transcript) == 0, "Demo commands must complete");
    check(transcript.find("Vui lòng nhập số nguyên") != std::string::npos &&
          transcript.find("Ngày không hợp lệ") != std::string::npos &&
          transcript.find("Không tìm thấy tài khoản") != std::string::npos &&
          transcript.find("Ngày kết thúc phải từ ngày bắt đầu") != std::string::npos,
          "Invalid menu, date and account inputs must allow retries");
    check(transcript.find("Vượt ngân sách Ăn uống (2026-01) 100000 VND") != std::string::npos,
          "Manual expense must show the budget warning");
    check(transcript.find("Đã phát sinh 2 khoản chi định kỳ") != std::string::npos &&
          transcript.find("Đã phát sinh 0 khoản chi định kỳ") != std::string::npos,
          "Repeating a simulation must not duplicate expenses");
    const auto found = transcript.find("=== GIAO DỊCH ===");
    check(found != std::string::npos, "Search must display a table");
    const auto filteredTable = transcript.substr(found, transcript.find("=== STUDENT FINANCE", found) - found);
    check(filteredTable.find("Ăn trưa") != std::string::npos &&
          filteredTable.find("Lương tháng 1") == std::string::npos &&
          filteredTable.find("Tiền nhà") == std::string::npos,
          "Search must use all selected filters");
    check(transcript.find("Tháng 01 | Chi:        1200000 | ##############################") != std::string::npos &&
          transcript.find("Tháng 02 | Chi:        1000000") != std::string::npos &&
          transcript.find("Tổng số dư: 2800000") != std::string::npos,
          "Report must show monthly expense bars and the correct balance");
    const auto csv = readFile(exported);
    check(csv.find("\n2,2026-01-03,Expense,200000,1,") != std::string::npos &&
          csv.find("Lương tháng 1") == std::string::npos &&
          csv.find("RecurringExpense") == std::string::npos,
          "CSV export must contain only the selected expense");

    check(runApp(state, "9\n2026-02-28\n1\n12\n0\n", transcript) == 0, "Reopen saved state");
    check(transcript.find("Đã phát sinh 0 khoản chi định kỳ") != std::string::npos &&
          transcript.find("Tổng số dư: 2800000") != std::string::npos &&
          transcript.find("Không có giao dịch thủ công để hoàn tác") != std::string::npos,
          "Reload must preserve balances and deduplication with an empty undo history");
    FinanceManager manager;
    BudgetService budgets;
    RecurringScheduler scheduler;
    check(FinanceStorage(state).load(manager, budgets, scheduler) &&
          manager.accounts().size() == 3 && manager.transactions().size() == 4 &&
          budgets.budgets().size() == 1 && scheduler.rules().size() == 1,
          "Auto-save must restore all modules");
}

void testUndoAndInterruptedInput() {
    TempDirectory temp;
    const auto state = temp.path() / "state.csv";
    std::string transcript;
    check(runApp(state, "2\nVí\n3\n0\n3\n1\n2026-12-01\n1\n10\nThu\n12\n4\n1\n",
                 transcript) == 0, "EOF inside unfinished input must exit cleanly");
    check(transcript.find("Đã hoàn tác") != std::string::npos, "Undo must run through the menu");
    FinanceManager manager;
    BudgetService budgets;
    RecurringScheduler scheduler;
    check(FinanceStorage(state).load(manager, budgets, scheduler) &&
          manager.transactions().empty() && manager.nextTransactionId() == 2,
          "Undo is saved and incomplete input does not change state");
}

void testStorageFailures() {
    TempDirectory temp;
    const auto corrupt = temp.path() / "corrupt.csv";
    std::ofstream(corrupt, std::ios::binary) << "file hỏng\n";
    std::string transcript;
    check(runApp(corrupt, "13\n0\n", transcript) == 1 &&
          transcript.find("Không thể tải dữ liệu") != std::string::npos &&
          readFile(corrupt) == "file hỏng\n", "Corrupt startup data must remain unchanged");

    const auto blocked = temp.path() / "blocked.csv";
    fs::create_directory(storage::tempPathFor(blocked));
    check(runApp(blocked, "2\nVí\n1\n0\n0\n1\n0\n2\n", transcript) == 0 &&
          transcript.find("Không lưu được dữ liệu") != std::string::npos &&
          transcript.find("Có thay đổi chưa lưu") != std::string::npos &&
          !fs::exists(blocked), "A write failure must allow retry or explicitly discarding changes");
    check(runApp(blocked, "2\nVí\n1\n0\n", transcript) == 1 &&
          transcript.find("Các thay đổi trong phiên chưa được lưu") != std::string::npos,
          "EOF with an unsaved change must report failure");
}

} // namespace

int main() {
    try {
        testProjectFlow();
        testUndoAndInterruptedInput();
        testStorageFailures();
        std::cout << "ConsoleAppTests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
