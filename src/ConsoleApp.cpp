#include "finance/ConsoleApp.h"

#include "finance/TransactionModels.h"

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace finance {
namespace {

class EndOfInput {};

template <typename Value>
Value required(std::optional<Value> value) {
    if (!value) throw EndOfInput{};
    return std::move(*value);
}

const std::vector<std::string> menu{
    "Xem tài khoản và số dư", "Tạo tài khoản", "Ghi thu nhập", "Ghi chi tiêu",
    "Tìm và lọc giao dịch", "Đặt hoặc cập nhật ngân sách", "Xem ngân sách",
    "Thêm quy tắc chi định kỳ", "Mô phỏng chi định kỳ", "Báo cáo năm và biểu đồ",
    "Xuất CSV giao dịch", "Hoàn tác giao dịch thủ công", "Lưu dữ liệu"
};

} // namespace

ConsoleApp::ConsoleApp(std::istream& input, std::ostream& output, std::filesystem::path statePath,
                       bool asciiMode)
    : storage_(std::move(statePath)), input_(input, output), output_(output), asciiMode_(asciiMode) {}

int ConsoleApp::run() {
    try {
        if (storage_.load(manager_, budgets_, scheduler_)) {
            output_ << "Đã tải dữ liệu từ " << storage_.statePath().u8string() << ".\n";
        } else {
            output_ << "Chưa có file trạng thái. Bắt đầu với sổ mới.\n";
        }
    } catch (const std::exception& error) {
        output_ << "Không thể tải dữ liệu: " << error.what() << '\n';
        return 1;
    }

    try {
        while (true) {
            const auto choice = required(input_.readMenuChoice("STUDENT FINANCE (VND)", menu, true, "Thoát"));
            try {
                switch (choice) {
                case 0:
                    if (confirmExit()) return 0;
                    break;
                case 1: report_.printAccountsTable(output_, manager_); break;
                case 2: addAccount(); break;
                case 3: addTransaction(true); break;
                case 4: addTransaction(false); break;
                case 5: {
                    const auto filter = readFilter();
                    report_.printTransactionsTable(output_, manager_.queryTransactions(filter));
                    break;
                }
                case 6: setBudget(); break;
                case 7: showBudgets(); break;
                case 8: addRecurringRule(); break;
                case 9: simulateRecurring(); break;
                case 10: printYear(); break;
                case 11: exportTransactions(); break;
                case 12:
                    if (manager_.undoLastManualTransaction()) {
                        output_ << "Đã hoàn tác giao dịch thủ công gần nhất.\n";
                        saveChange();
                    } else {
                        output_ << "Không có giao dịch thủ công để hoàn tác trong phiên này.\n";
                    }
                    break;
                case 13: save(); break;
                }
            } catch (const std::exception& error) {
                output_ << "Lỗi: " << error.what() << '\n';
            }
        }
    } catch (const EndOfInput&) {
        if (dirty_) {
            output_ << "\nĐã hết đầu vào. Các thay đổi trong phiên chưa được lưu.\n";
            return 1;
        }
        output_ << "\nĐã hết đầu vào. Kết thúc chương trình.\n";
        return 0;
    }
}

bool ConsoleApp::save() {
    try {
        storage_.save(manager_, budgets_, scheduler_);
        dirty_ = false;
        output_ << "Đã lưu dữ liệu.\n";
        return true;
    } catch (const std::exception& error) {
        output_ << "Không lưu được dữ liệu: " << error.what() << " Chọn 13 để thử lại.\n";
        return false;
    }
}

void ConsoleApp::saveChange() {
    dirty_ = true;
    save();
}

bool ConsoleApp::confirmExit() {
    if (!dirty_) return true;
    const auto choice = required(input_.readMenuChoice("Có thay đổi chưa lưu",
        {"Thử lưu rồi thoát", "Thoát và bỏ các thay đổi chưa lưu"}, true, "Quay lại"));
    return choice == 2 || (choice == 1 && save());
}

void ConsoleApp::addAccount() {
    const auto name = required(input_.readText("Tên tài khoản: ", "Tên tài khoản"));
    const std::vector<std::string> types{"Cash", "Bank", "E-Wallet"};
    const auto choice = required(input_.readMenuChoice("Loại tài khoản", types, false));
    const Money opening = required(input_.readInt("Số dư đầu kỳ (VND): "));
    const Id id = manager_.addAccount(name, parseAccountType(types.at(choice - 1)), opening);
    output_ << "Đã tạo tài khoản #" << id << ".\n";
    saveChange();
}

Id ConsoleApp::readAccount() {
    if (manager_.accounts().empty()) throw std::invalid_argument("Hãy tạo tài khoản trước.");
    report_.printAccountsTable(output_, manager_);
    while (true) {
        const Id id = required(input_.readInt("ID tài khoản: ", 1));
        if (manager_.accounts().count(id)) return id;
        output_ << "Không tìm thấy tài khoản.\n";
    }
}

std::optional<Id> ConsoleApp::readOptionalAccount() {
    if (manager_.accounts().empty()) return std::nullopt;
    report_.printAccountsTable(output_, manager_);
    while (true) {
        std::optional<Id> id;
        const auto status = input_.readOptionalInt("ID tài khoản (Enter: tất cả): ", id, 1);
        if (status == InputStatus::Eof) throw EndOfInput{};
        if (!id || manager_.accounts().count(*id)) return id;
        output_ << "Không tìm thấy tài khoản.\n";
    }
}

void ConsoleApp::addTransaction(bool income) {
    const Id account = readAccount();
    const Date date = Date::parse(required(input_.readDateString("Ngày (YYYY-MM-DD): ")));
    const auto& categories = income ? incomeCategories() : expenseCategories();
    const auto choice = required(input_.readMenuChoice("Danh mục", categories, false));
    const auto& category = categories.at(choice - 1);
    const Money amount = required(input_.readMoney("Số tiền (VND): ", 1));
    const auto description = required(input_.readText("Mô tả: ", "Mô tả"));
    const Id id = manager_.nextTransactionId();
    if (income) {
        manager_.record(std::make_unique<Income>(id, date, amount, account, category, description));
    } else {
        manager_.record(std::make_unique<Expense>(id, date, amount, account, category, description));
    }
    output_ << "Đã ghi giao dịch #" << id << ".\n";
    saveChange();
    if (!income) {
        for (const auto& budget : budgets_.budgets()) {
            if (budget.category() == category && budget.month() == date.monthKey()) warnIfOverBudget(budget);
        }
    }
}

std::optional<Date> ConsoleApp::readOptionalDate(const std::string& prompt) {
    std::optional<std::string> text;
    const auto status = input_.readOptionalDateString(prompt, text);
    if (status == InputStatus::Eof) throw EndOfInput{};
    if (!text) return std::nullopt;
    return Date::parse(*text);
}

TransactionFilter ConsoleApp::readFilter() {
    const auto from = readOptionalDate("Từ ngày (Enter: không giới hạn): ");
    auto to = readOptionalDate("Đến ngày (Enter: không giới hạn): ");
    while (from && to && *to < *from) {
        output_ << "Ngày kết thúc phải từ ngày bắt đầu trở đi.\n";
        to = readOptionalDate("Đến ngày (Enter: không giới hạn): ");
    }
    auto categories = incomeCategories();
    for (const auto& category : expenseCategories()) {
        if (std::find(categories.begin(), categories.end(), category) == categories.end()) {
            categories.push_back(category);
        }
    }
    const auto choice = required(input_.readMenuChoice("Lọc danh mục", categories, true, "Tất cả"));
    std::optional<std::string> category;
    if (choice != 0) category = categories.at(choice - 1);
    return TransactionFilter(from, to, category, readOptionalAccount());
}

void ConsoleApp::setBudget() {
    const auto& categories = expenseCategories();
    const auto choice = required(input_.readMenuChoice("Danh mục ngân sách", categories, false));
    std::string month;
    while (true) {
        month = required(input_.readText("Tháng (YYYY-MM): ", "Tháng"));
        try {
            Date::validateMonth(month);
            break;
        } catch (const std::invalid_argument& error) {
            output_ << error.what() << '\n';
        }
    }
    const auto limit = required(input_.readMoney("Hạn mức (VND): ", 1));
    budgets_.setBudget(categories.at(choice - 1), month, limit);
    output_ << "Đã cập nhật ngân sách.\n";
    saveChange();
    showBudgets();
}

void ConsoleApp::warnIfOverBudget(const Budget& budget) const {
    try {
        const Money spent = budgets_.spent(manager_, budget.category(), budget.month());
        if (budget.status(spent) == BudgetStatus::Exceeded) {
            output_ << "Vượt ngân sách " << budget.category() << " (" << budget.month() << ") "
                    << -budget.remaining(spent) << " VND.\n";
        }
    } catch (const std::overflow_error&) {
        output_ << "Tổng chi " << budget.category() << " (" << budget.month() << "): OVERFLOW.\n";
    }
}

void ConsoleApp::showBudgets() const {
    std::vector<BudgetReportRow> rows;
    for (const auto& budget : budgets_.budgets()) {
        try {
            rows.emplace_back(budget.category(), budget.month(), budget.limit(),
                              budgets_.spent(manager_, budget.category(), budget.month()));
        } catch (const std::overflow_error&) {
            output_ << "Tổng chi " << budget.category() << " (" << budget.month()
                    << "): OVERFLOW, vượt hạn mức " << budget.limit() << " VND.\n";
        }
    }
    if (!rows.empty() || budgets_.budgets().empty()) report_.printBudgetTable(output_, rows);
}

void ConsoleApp::addRecurringRule() {
    const auto account = readAccount();
    const auto start = Date::parse(required(input_.readDateString("Bắt đầu (YYYY-MM-DD): ")));
    const auto& categories = expenseCategories();
    const auto choice = required(input_.readMenuChoice("Danh mục chi định kỳ", categories, false));
    const auto amount = required(input_.readMoney("Số tiền mỗi tháng (VND): ", 1));
    const auto description = required(input_.readText("Mô tả: ", "Mô tả"));
    const auto id = scheduler_.addRule(manager_, account, amount, categories.at(choice - 1), description, start);
    output_ << "Đã tạo quy tắc #" << id << ".\n";
    saveChange();
}

void ConsoleApp::simulateRecurring() {
    if (scheduler_.rules().empty()) {
        output_ << "Chưa có quy tắc chi định kỳ.\n";
        return;
    }
    for (const auto& [id, rule] : scheduler_.rules()) {
        output_ << "#" << id << " | " << rule.startDate().str() << " | "
                << rule.description() << " | " << rule.amount() << " VND\n";
    }
    const auto date = Date::parse(required(input_.readDateString("Mô phỏng đến (YYYY-MM-DD): ")));
    const auto count = scheduler_.simulate(manager_, date);
    output_ << "Đã phát sinh " << count << " khoản chi định kỳ.\n";
    if (count > 0) {
        saveChange();
        for (const auto& budget : budgets_.budgets()) warnIfOverBudget(budget);
    }
}

void ConsoleApp::printYear() {
    const int year = static_cast<int>(required(input_.readInt("Năm báo cáo: ", Date::kMinYear, Date::kMaxYear)));
    std::vector<MonthlySummary> data;
    for (const auto& transaction : manager_.transactions()) {
        if (transaction->date().year() != year) continue;
        const bool income = transaction->signedAmount() > 0;
        data.emplace_back(transaction->date().month(), income ? transaction->amount() : 0,
                          income ? 0 : transaction->amount());
    }
    report_.printAnnualReport(output_, year, data, asciiMode_);
}

void ConsoleApp::exportTransactions() {
    const auto filter = readFilter();
    const auto path = std::filesystem::u8path(required(input_.readText("Đường dẫn CSV xuất: ", "Đường dẫn")));
    storage::validateExportTarget(path, storage_.statePath());
    if (std::filesystem::exists(path) &&
        required(input_.readMenuChoice("File xuất đã tồn tại", {"Ghi đè"}, true, "Hủy xuất")) == 0) {
        return;
    }
    storage_.exportTransactions(manager_, path, filter);
    output_ << "Đã xuất CSV sang " << path.u8string() << ".\n";
}

} // namespace finance
