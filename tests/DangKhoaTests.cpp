#include "FinanceStorage.h"

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace finance::storage;

namespace {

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
    assert(ifs.is_open());
    return std::string((std::istreambuf_iterator<char>(ifs)),
                       std::istreambuf_iterator<char>());
}

void testStateRoundTripAndLineEndings() {
    const std::string sample =
        "META,1,3,5,2\r\n"
        "ACCOUNT,1,Vi Tien Mat,Cash,500000\r\n"
        "ACCOUNT,2,\"Ngan hang \"\"VCB\"\"\",Bank,2500000\n"
        "BUDGET,An uong,2026-12,1200000\n"
        "RULE,1,2,200000,Hoc phi,\"Hoc phi, ky 1\",2026-09-01\n"
        "TX,1,Income,2026-12-02,1500000,2,Hoc bong,Hoc bong thang 12,0,\n"
        "TX,2,RecurringExpense,2026-12-05,200000,2,Hoc phi,\"Hoc phi, ky 1\",1,2026-12\n";

    const StateDocumentV1 doc = parseAndValidateStateV1(sample);
    assert(doc.nextAccountId == 3);
    assert(doc.nextTransactionId == 5);
    assert(doc.nextRuleId == 2);

    assert(doc.accounts.size() == 2);
    assert(doc.accounts[0].type == "Cash");
    assert(doc.accounts[1].name == "Ngan hang \"VCB\"");
    assert(doc.accounts[1].openingBalance == 2500000);

    assert(doc.budgets.size() == 1);
    assert(doc.budgets[0].category == "An uong");
    assert(doc.budgets[0].month == "2026-12");
    assert(doc.budgets[0].limit == 1200000);

    assert(doc.rules.size() == 1);
    assert(doc.rules[0].description == "Hoc phi, ky 1");
    assert(doc.rules[0].startDate == "2026-09-01");

    assert(doc.transactions.size() == 2);
    assert(doc.transactions[0].type == "Income");
    assert(doc.transactions[0].ruleId == 0);
    assert(doc.transactions[0].period.empty());
    assert(doc.transactions[1].type == "RecurringExpense");
    assert(doc.transactions[1].ruleId == 1);
    assert(doc.transactions[1].period == "2026-12");

    // Serializer ghi chuẩn LF, không sinh CRLF
    const std::string serialized = serializeStateV1(doc);
    assert(serialized.find("\r\n") == std::string::npos);

    const StateDocumentV1 reparsed = parseAndValidateStateV1(serialized);
    assert(reparsed.accounts.size() == 2);
    assert(reparsed.transactions.size() == 2);
    assert(reparsed.transactions[1].description == "Hoc phi, ky 1");
}

void testInvalidStateReportsExactLineNumber() {
    // Dòng 1: META hợp lệ
    // Dòng 2: ACCOUNT hợp lệ
    // Dòng 3: TX tham chiếu accountId = 999 không tồn tại -> phải báo lỗi ở dòng 3
    const std::string badRefState =
        "META,1,2,2,1\n"
        "ACCOUNT,1,CashWallet,Cash,100000\n"
        "TX,1,Expense,2026-12-05,50000,999,An uong,Com trua,0,\n";

    bool caughtBadRef = false;
    try {
        (void)parseAndValidateStateV1(badRefState);
    } catch (const StorageError& ex) {
        caughtBadRef = true;
        assert(ex.lineNumber() == 3);
    }
    assert(caughtBadRef);

    // Dòng 4: trùng (category, month) của BUDGET -> phải báo lỗi ở dòng 4
    const std::string duplicateBudgetState =
        "META,1,2,1,1\n"
        "ACCOUNT,1,CashWallet,Cash,100000\n"
        "BUDGET,An uong,2026-12,1000000\n"
        "BUDGET,An uong,2026-12,1500000\n";

    bool caughtDupBudget = false;
    try {
        (void)parseAndValidateStateV1(duplicateBudgetState);
    } catch (const StorageError& ex) {
        caughtDupBudget = true;
        assert(ex.lineNumber() == 4);
    }
    assert(caughtDupBudget);

    // Dòng 1 có UTF-8 BOM -> bị từ chối ở dòng 1
    const std::string bomState = "\xEF\xBB\xBFMETA,1,1,1,1\n";
    bool caughtBom = false;
    try {
        (void)parseAndValidateStateV1(bomState);
    } catch (const StorageError& ex) {
        caughtBom = true;
        assert(ex.lineNumber() == 1);
    }
    assert(caughtBom);
}

void testAtomicSaveBackupAndRecoveryGuards() {
    ScopedTempDir temp("atomic_recovery");
    const fs::path stateFile = temp.path() / "state.csv";
    const fs::path bakFile = backupPathFor(stateFile);
    const fs::path tmpFile = tempPathFor(stateFile);

    // Ghi lặp nhiều lần cùng một path
    const std::string v1 = "META,1,2,1,1\nACCOUNT,1,Vi A,Cash,1000\n";
    const std::string v2 = "META,1,2,1,1\nACCOUNT,1,Vi A,Cash,2000\n";
    writeAtomicLfFile(stateFile, v1, true, stateFile);
    writeAtomicLfFile(stateFile, v2, true, stateFile);

    assert(fs::exists(stateFile));
    assert(fs::exists(bakFile));
    assert(readWholeFile(stateFile) == v2);
    assert(readWholeFile(bakFile) == v1);

    // Thiếu file chính nhưng còn backup -> không tự ghi đè backup chưa xử lý
    fs::remove(stateFile);
    bool blockedOverwriteBackup = false;
    try {
        writeAtomicLfFile(stateFile, "META,1,2,1,1\nACCOUNT,1,Vi A,Cash,3000\n", true, stateFile);
    } catch (const StorageError&) {
        blockedOverwriteBackup = true;
    }
    assert(blockedOverwriteBackup);
    assert(readWholeFile(bakFile) == v1);

    // Khôi phục lại file chính, tạo .tmp dạng thư mục -> giữ nguyên bản chính
    fs::copy_file(bakFile, stateFile);
    fs::create_directories(tmpFile);

    bool blockedTmpDir = false;
    try {
        writeAtomicLfFile(stateFile, "META,1,2,1,1\nACCOUNT,1,Vi A,Cash,9999\n", true, stateFile);
    } catch (const StorageError&) {
        blockedTmpDir = true;
    }
    assert(blockedTmpDir);
    assert(readWholeFile(stateFile) == v1);
}

void testExportHeaderAndStateAliasProtection() {
    ScopedTempDir temp("export_guard");
    const fs::path stateFile = temp.path() / "state.csv";
    const fs::path bakFile = backupPathFor(stateFile);
    const fs::path exportFile = temp.path() / "transactions_export.csv";

    const std::string initialState = "META,1,2,1,1\nACCOUNT,1,Cash,Cash,50000\n";
    writeAtomicLfFile(stateFile, initialState, true, stateFile);

    // Chặn xuất CSV trùng file state, alias của state, hoặc file .bak
    bool blockedExact = false;
    try {
        validateExportTarget(stateFile, stateFile);
    } catch (const StorageError&) {
        blockedExact = true;
    }
    assert(blockedExact);

    bool blockedAlias = false;
    try {
        validateExportTarget(temp.path() / "." / "state.csv", stateFile);
    } catch (const StorageError&) {
        blockedAlias = true;
    }
    assert(blockedAlias);

    bool blockedBak = false;
    try {
        validateExportTarget(bakFile, stateFile);
    } catch (const StorageError&) {
        blockedBak = true;
    }
    assert(blockedBak);

    // Export rỗng vẫn phải có dòng header 10 cột chuẩn
    validateExportTarget(exportFile, stateFile);
    const std::vector<ExportRowV1> rows = {
        {"1", "2026-12-10", "Expense", "45000", "1", "Cash",
         "An uong", "Bun cha, trua", "0", ""}
    };
    writeAtomicLfFile(exportFile, formatExportCsvV1(rows), false, stateFile);

    const std::string exported = readWholeFile(exportFile);
    const std::string expectedHeader =
        "id,date,type,amount_vnd,account_id,account_name,category,description,rule_id,period";
    const auto firstNewline = exported.find('\n');
    assert(firstNewline != std::string::npos);
    assert(exported.substr(0, firstNewline) == expectedHeader);
    assert(exported.find("\"Bun cha, trua\"") != std::string::npos);
    assert(readWholeFile(stateFile) == initialState);
}

} // namespace

int main() {
    testStateRoundTripAndLineEndings();
    testInvalidStateReportsExactLineNumber();
    testAtomicSaveBackupAndRecoveryGuards();
    testExportHeaderAndStateAliasProtection();
    std::cout << "DangKhoaTests passed!\n";
    return 0;
}
