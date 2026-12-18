#include "finance/FinanceStorage.h"

#include "finance/BudgetService.h"
#include "finance/RecurringScheduler.h"
#include "finance/TransactionModels.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace finance;
using namespace finance::storage;

namespace {

#define CHECK(condition) do { if (!(condition)) throw std::runtime_error(#condition); } while (false)

template <typename Action>
void expectStorageError(Action action, std::size_t line = 0) {
    try {
        action();
    } catch (const StorageError& error) {
        if (line != 0) CHECK(error.lineNumber() == line);
        return;
    }
    throw std::runtime_error("Expected StorageError");
}


// Thư mục tạm tự động dọn dẹp khi ra khỏi scope (RAII)
class ScopedTempDir {
public:
    explicit ScopedTempDir(const std::string& tag) {
        const auto now =
            std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = fs::temp_directory_path() / ("dk_tests_" + tag + "_" + std::to_string(now));
        fs::create_directories(path_);
    }

    ~ScopedTempDir() {
        std::error_code ec;
        fs::remove_all(path_, ec);
    }

    ScopedTempDir(const ScopedTempDir&) = delete;
    ScopedTempDir& operator=(const ScopedTempDir&) = delete;

    const fs::path& path() const noexcept { return path_; }

private:
    fs::path path_;
};

std::string readWholeFile(const fs::path& p) {
    std::ifstream ifs(p, std::ios::binary);
    CHECK(ifs.is_open());
    return std::string((std::istreambuf_iterator<char>(ifs)),
                       std::istreambuf_iterator<char>());
}

void testStateRoundTripAndLineEndings() {
    const std::string sample =
        "META,1,3,5,2\r\n"
        "ACCOUNT,1,Vi Tien Mat,Cash,500000\r\n"
        "ACCOUNT,2,\"Ngan hang \"\"VCB\"\"\",Bank,2500000\n"
        "BUDGET,Ăn uống,2026-12,1200000\n"
        "RULE,1,2,200000,Nhà ở,\"Nhà ở, ky 1\",2026-09-01\n"
        "TX,1,Income,2026-12-02,1500000,2,Lương,Hoc bong thang 12,0,\n"
        "TX,2,RecurringExpense,2026-12-01,200000,2,Nhà ở,\"Nhà ở, ky 1\",1,2026-12\n";

    const StateDocumentV1 doc = parseAndValidateStateV1(sample);
    CHECK(doc.nextAccountId == 3);
    CHECK(doc.nextTransactionId == 5);
    CHECK(doc.nextRuleId == 2);

    CHECK(doc.accounts.size() == 2);
    CHECK(doc.accounts[0].type == "Cash");
    CHECK(doc.accounts[1].name == "Ngan hang \"VCB\"");
    CHECK(doc.accounts[1].openingBalance == 2500000);

    CHECK(doc.budgets.size() == 1);
    CHECK(doc.budgets[0].category == "Ăn uống");
    CHECK(doc.budgets[0].month == "2026-12");
    CHECK(doc.budgets[0].limit == 1200000);

    CHECK(doc.rules.size() == 1);
    CHECK(doc.rules[0].description == "Nhà ở, ky 1");
    CHECK(doc.rules[0].startDate == "2026-09-01");

    CHECK(doc.transactions.size() == 2);
    CHECK(doc.transactions[0].type == "Income");
    CHECK(doc.transactions[0].ruleId == 0);
    CHECK(doc.transactions[0].period.empty());
    CHECK(doc.transactions[1].type == "RecurringExpense");
    CHECK(doc.transactions[1].ruleId == 1);
    CHECK(doc.transactions[1].period == "2026-12");

    // Serializer ghi chuẩn LF, không sinh CRLF
    const std::string serialized = serializeStateV1(doc);
    CHECK(serialized.find("\r\n") == std::string::npos);

    const StateDocumentV1 reparsed = parseAndValidateStateV1(serialized);
    CHECK(reparsed.accounts.size() == 2);
    CHECK(reparsed.transactions.size() == 2);
    CHECK(reparsed.transactions[1].description == "Nhà ở, ky 1");
}

void testInvalidStateReportsExactLineNumber() {
    // Dòng 1: META hợp lệ
    // Dòng 2: ACCOUNT hợp lệ
    // Dòng 3: TX tham chiếu accountId = 999 không tồn tại -> phải báo lỗi ở dòng 3
    const std::string badRefState =
        "META,1,2,2,1\n"
        "ACCOUNT,1,CashWallet,Cash,100000\n"
        "TX,1,Expense,2026-12-05,50000,999,Ăn uống,Com trua,0,\n";

    bool caughtBadRef = false;
    try {
        (void)parseAndValidateStateV1(badRefState);
    } catch (const StorageError& ex) {
        caughtBadRef = true;
        CHECK(ex.lineNumber() == 3);
    }
    CHECK(caughtBadRef);

    // Dòng 4: trùng (category, month) của BUDGET -> phải báo lỗi ở dòng 4
    const std::string duplicateBudgetState =
        "META,1,2,1,1\n"
        "ACCOUNT,1,CashWallet,Cash,100000\n"
        "BUDGET,Ăn uống,2026-12,1000000\n"
        "BUDGET,Ăn uống,2026-12,1500000\n";

    bool caughtDupBudget = false;
    try {
        (void)parseAndValidateStateV1(duplicateBudgetState);
    } catch (const StorageError& ex) {
        caughtDupBudget = true;
        CHECK(ex.lineNumber() == 4);
    }
    CHECK(caughtDupBudget);

    // Dòng 1 có UTF-8 BOM -> bị từ chối ở dòng 1
    const std::string bomState = "\xEF\xBB\xBFMETA,1,1,1,1\n";
    bool caughtBom = false;
    try {
        (void)parseAndValidateStateV1(bomState);
    } catch (const StorageError& ex) {
        caughtBom = true;
        CHECK(ex.lineNumber() == 1);
    }
    CHECK(caughtBom);
}

void testAtomicSaveBackupAndRecoveryGuards() {
    ScopedTempDir temp("atomic_recovery");
    const fs::path stateFile = temp.path() / "state.csv";
    const fs::path bakFile = backupPathFor(stateFile);
    const fs::path tmpFile = tempPathFor(stateFile);

    // Ghi lặp nhiều lần cùng một path
    const std::string v1 = "META,1,2,1,1\nACCOUNT,1,Vi A,Cash,1000\n";
    const std::string v2 = "META,1,2,1,1\nACCOUNT,1,Vi A,Cash,2000\n";
    writeAtomicLfFile(stateFile, v1, true, {});
    writeAtomicLfFile(stateFile, v2, true, {});

    CHECK(fs::exists(stateFile));
    CHECK(fs::exists(bakFile));
    CHECK(readWholeFile(stateFile) == v2);
    CHECK(readWholeFile(bakFile) == v1);

    // Thiếu file chính nhưng còn backup -> không tự ghi đè backup chưa xử lý
    fs::remove(stateFile);
    bool blockedOverwriteBackup = false;
    try {
        writeAtomicLfFile(stateFile, "META,1,2,1,1\nACCOUNT,1,Vi A,Cash,3000\n", true, {});
    } catch (const StorageError&) {
        blockedOverwriteBackup = true;
    }
    CHECK(blockedOverwriteBackup);
    CHECK(readWholeFile(bakFile) == v1);

    // Khôi phục lại file chính, tạo .tmp dạng thư mục -> giữ nguyên bản chính
    fs::copy_file(bakFile, stateFile);
    fs::create_directories(tmpFile);

    bool blockedTmpDir = false;
    try {
        writeAtomicLfFile(stateFile, "META,1,2,1,1\nACCOUNT,1,Vi A,Cash,9999\n", true, {});
    } catch (const StorageError&) {
        blockedTmpDir = true;
    }
    CHECK(blockedTmpDir);
    CHECK(readWholeFile(stateFile) == v1);
}

void testExportHeaderAndStateAliasProtection() {
    ScopedTempDir temp("export_guard");
    const fs::path stateFile = temp.path() / "state.csv";
    const fs::path bakFile = backupPathFor(stateFile);
    const fs::path exportFile = temp.path() / "transactions_export.csv";

    const std::string initialState = "META,1,2,1,1\nACCOUNT,1,Cash,Cash,50000\n";
    writeAtomicLfFile(stateFile, initialState, true, {});

    // Chặn xuất CSV trùng file state, alias của state, hoặc file .bak
    bool blockedExact = false;
    try {
        validateExportTarget(stateFile, stateFile);
    } catch (const StorageError&) {
        blockedExact = true;
    }
    CHECK(blockedExact);

    bool blockedAlias = false;
    try {
        validateExportTarget(temp.path() / "." / "state.csv", stateFile);
    } catch (const StorageError&) {
        blockedAlias = true;
    }
    CHECK(blockedAlias);

    bool blockedBak = false;
    try {
        validateExportTarget(bakFile, stateFile);
    } catch (const StorageError&) {
        blockedBak = true;
    }
    CHECK(blockedBak);

    // Export rỗng vẫn phải có dòng header 10 cột chuẩn
    validateExportTarget(exportFile, stateFile);
    const std::vector<ExportRowV1> rows = {
        {"1", "2026-12-10", "Expense", "45000", "1", "Cash",
         "Ăn uống", "Bun cha, trua", "0", ""}
    };
    writeAtomicLfFile(exportFile, formatExportCsvV1(rows), false, {});

    const std::string exported = readWholeFile(exportFile);
    const std::string expectedHeader =
        "id,date,type,amount_vnd,account_id,account_name,category,description,rule_id,period";
    const auto firstNewline = exported.find('\n');
    CHECK(firstNewline != std::string::npos);
    CHECK(exported.substr(0, firstNewline) == expectedHeader);
    CHECK(exported.find("\"Bun cha, trua\"") != std::string::npos);
    CHECK(readWholeFile(stateFile) == initialState);
}

void testDomainValidation() {
    const std::string meta = "META,1,2,3,2\n";
    const std::string account = "ACCOUNT,1,Cash,Cash,0\n";
    const std::string rule = "RULE,1,1,10,Nhà ở,Rent,2026-01-31\n";
    const std::string expense = "TX,1,RecurringExpense,2026-02-28,10,1,Nhà ở,Rent,1,2026-02\n";
    const auto rejectCsv = [&](const std::string& csv, std::size_t line) {
        expectStorageError([&] { parseAndValidateStateV1(csv); }, line);
    };
    rejectCsv(meta + "ACCOUNT,1,Cash,Unknown,0\n", 2);
    rejectCsv(meta + "ACCOUNT,2,Cash,Cash,0\n", 2);
    rejectCsv(meta + "ACCOUNT,1,\"Cash\"extra,Cash,0\n", 2);
    rejectCsv(meta + "ACCOUNT,1,\"Cash\nWallet\",Cash,0\n", 2);
    rejectCsv(meta + "BUDGET,Lương,2026-02,10\n", 2);
    rejectCsv(meta + "BUDGET,Ăn uống,2026-99,10\n", 2);
    rejectCsv(meta + "BUDGET,Ăn uống,2026-02,0\n", 2);
    rejectCsv(meta + account + "TX,1,Expense,2026-02-29,10,1,Nhà ở,Rent,0,\n", 3);
    rejectCsv(meta + account + expense, 3);
    rejectCsv(meta + account + rule + "TX,1,RecurringExpense,2026-02-27,10,1,Nhà ở,Rent,1,2026-02\n", 4);
    rejectCsv(meta + account + rule + expense +
              "TX,2,RecurringExpense,2026-02-28,10,1,Nhà ở,Rent,1,2026-02\n", 5);
    rejectCsv(meta + "ACCOUNT,1,Cash,Cash,9223372036854775807\n" +
              "TX,1,Income,2026-01-01,1,1,Lương,Thu,0,\n", 3);
}

void testFullStateAndSafeExport() {
    ScopedTempDir temp("full_state");
    const auto file = temp.path() / "state.csv";
    FinanceStorage storage(file);
    FinanceStorage fixture(fs::path("examples") / "fixtures" / "state-v1.csv");
    FinanceManager manager;
    BudgetService budgets;
    RecurringScheduler scheduler;

    CHECK(!storage.load(manager, budgets, scheduler));
    CHECK(fixture.load(manager, budgets, scheduler));
    CHECK(manager.account(2).name() == "Ngân hàng \"VCB\"");
    CHECK(manager.balance(2) == 3600000);
    CHECK(manager.nextTransactionId() == 5);
    CHECK(scheduler.nextRuleId() == 2);
    CHECK(budgets.spent(manager, "Nhà ở", "2026-12") == 200000);
    CHECK(manager.transactions().at(0)->type() == "Income");
    CHECK(manager.transactions().at(1)->type() == "RecurringExpense");
    CHECK(scheduler.simulate(manager, Date(2026, 12, 30)) == 0);
    manager.record(std::make_unique<Expense>(5, Date(2026, 12, 30), 10, 1, "Khác", "Chi khác"));
    manager.record(std::make_unique<Expense>(6, Date(2026, 12, 31), 10, 1, "Khác", "Hoàn tác"));
    CHECK(manager.undoLastManualTransaction());
    storage.save(manager, budgets, scheduler);
    const auto original = readWholeFile(file);

    CHECK(storage.load(manager, budgets, scheduler));
    CHECK(!manager.undoLastManualTransaction());
    CHECK(manager.nextTransactionId() == 7);
    CHECK(manager.addAccount("Ví khác", AccountType::EWallet, 0) == 3);
    CHECK(scheduler.nextRuleId() == 2);
    CHECK(scheduler.simulate(manager, Date(2026, 12, 30)) == 0);
    CHECK(manager.transactions().back()->id() == 5 && manager.transactions().back()->type() == "Expense");

    for (const auto& protectedPath : {file, backupPathFor(file), tempPathFor(file), temp.path() / "." / "state.csv"}) {
        expectStorageError([&] { storage.exportTransactions(manager, protectedPath); });
    }
    const auto exported = temp.path() / "expenses.csv";
    storage.exportTransactions(manager, exported,
        TransactionFilter(Date(2026, 12, 1), Date(2026, 12, 31), "Nhà ở", 2));
    const auto csv = readWholeFile(exported);
    CHECK(csv.find("\n4,2026-12-30,RecurringExpense,200000,2,") != std::string::npos);
    CHECK(csv.find("\"Tiền nhà, kỳ 1\"") != std::string::npos);
    CHECK(csv.find("\n1,") == std::string::npos && csv.find("\n3,") == std::string::npos);
    storage.exportTransactions(manager, exported, TransactionFilter(Date(2027, 1, 1)));
    CHECK(readWholeFile(exported) == formatExportCsvV1({}));
    CHECK(readWholeFile(file) == original);

    const auto invalid = temp.path() / "invalid.csv";
    const std::string damaged =
        "META,1,2,1,1\nACCOUNT,1,Cash,Cash,0\nBUDGET,Nhà ở,2026-99,1\n";
    std::ofstream(invalid, std::ios::binary) << damaged;
    expectStorageError([&] { FinanceStorage(invalid).load(manager, budgets, scheduler); }, 3);
    CHECK(manager.accounts().size() == 3 && manager.nextTransactionId() == 7 &&
          budgets.budgets().size() == 1 && scheduler.rules().size() == 1);
    CHECK(readWholeFile(invalid) == damaged);

    storage.save(manager, budgets, scheduler);
    CHECK(readWholeFile(backupPathFor(file)) == original);
    manager.addAccount("Ví thêm", AccountType::EWallet, 0);
    storage.save(manager, budgets, scheduler);
    CHECK(readWholeFile(backupPathFor(file)) == original);
    fs::remove(file);
    expectStorageError([&] { storage.load(manager, budgets, scheduler); });
    CHECK(manager.accounts().size() == 4);
    fs::copy_file(backupPathFor(file), file);
    CHECK(storage.load(manager, budgets, scheduler) && manager.accounts().size() == 2);
}

} // namespace

int main() {
    testStateRoundTripAndLineEndings();
    testInvalidStateReportsExactLineNumber();
    testAtomicSaveBackupAndRecoveryGuards();
    testExportHeaderAndStateAliasProtection();
    testDomainValidation();
    testFullStateAndSafeExport();
    std::cout << "DangKhoaTests passed!\n";
    return 0;
}
