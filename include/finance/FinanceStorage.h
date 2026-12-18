#pragma once

#include "finance/TransactionQuery.h"

#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace finance::storage {

class StorageError : public std::runtime_error {
public:
    StorageError(const std::string& message, std::size_t lineNumber = 0)
        : std::runtime_error(formatMessage(message, lineNumber)),
          lineNumber_(lineNumber) {}

    std::size_t lineNumber() const noexcept {
        return lineNumber_;
    }

private:
    static std::string formatMessage(const std::string& message, std::size_t lineNumber) {
        if (lineNumber == 0) {
            return message;
        }
        return "Line " + std::to_string(lineNumber) + ": " + message;
    }

    std::size_t lineNumber_ = 0;
};

class AccountRecordV1 {
public:
    std::int64_t id = 0;
    std::string name;
    std::string type;
    std::int64_t openingBalance = 0;
};

class BudgetRecordV1 {
public:
    std::string category;
    std::string month;
    std::int64_t limit = 0;
};

class RuleRecordV1 {
public:
    std::int64_t id = 0;
    std::int64_t accountId = 0;
    std::int64_t amount = 0;
    std::string category;
    std::string description;
    std::string startDate;
};

class TransactionRecordV1 {
public:
    std::int64_t id = 0;
    std::string type;
    std::string date;
    std::int64_t amount = 0;
    std::int64_t accountId = 0;
    std::string category;
    std::string description;
    std::int64_t ruleId = 0;
    std::string period;
};

class StateDocumentV1 {
public:
    int formatVersion = 1;
    std::int64_t nextAccountId = 1;
    std::int64_t nextTransactionId = 1;
    std::int64_t nextRuleId = 1;
    std::vector<AccountRecordV1> accounts;
    std::vector<BudgetRecordV1> budgets;
    std::vector<RuleRecordV1> rules;
    std::vector<TransactionRecordV1> transactions;
};

class ExportRowV1 {
public:
    std::string id;
    std::string date;
    std::string type;
    std::string amountVnd;
    std::string accountId;
    std::string accountName;
    std::string category;
    std::string description;
    std::string ruleId;
    std::string period;
};

// Kiểm tra và phân tích nội dung CSV v1 (có thể chứa \r\n hoặc \n, nhưng không cho phép BOM hoặc dòng trống)
StateDocumentV1 parseAndValidateStateV1(const std::string& content);

// Tuần tự hóa StateDocumentV1 sang chuẩn CSV v1 dùng ký tự xuống dòng LF (\n)
std::string serializeStateV1(const StateDocumentV1& doc);

// Tính đường dẫn file .bak và .tmp tương ứng với file đích
std::filesystem::path backupPathFor(const std::filesystem::path& targetPath);
std::filesystem::path tempPathFor(const std::filesystem::path& targetPath);

// Ghi file nguyên tử qua .tmp -> quản lý .bak -> rename, ép chuẩn LF
void writeAtomicLfFile(const std::filesystem::path& targetPath,
                       const std::string& content,
                       bool maintainBackup,
                       const std::filesystem::path& protectedStatePath = {});

// Chặn xuất CSV trùng file state, alias của state, hoặc file .bak
void validateExportTarget(const std::filesystem::path& exportPath,
                          const std::filesystem::path& statePath);

// Định dạng bảng xuất giao dịch CSV v1 kèm dòng header 10 cột chuẩn
std::string formatExportCsvV1(const std::vector<ExportRowV1>& rows);

} // namespace finance::storage

namespace finance {

class BudgetService;
class RecurringScheduler;

class FinanceStorage {
public:
    explicit FinanceStorage(std::filesystem::path statePath);

    const std::filesystem::path& statePath() const noexcept;
    bool load(FinanceManager& manager, BudgetService& budgets, RecurringScheduler& scheduler) const;
    void save(const FinanceManager& manager, const BudgetService& budgets,
              const RecurringScheduler& scheduler) const;
    void exportTransactions(const FinanceManager& manager, const std::filesystem::path& exportPath,
                            const TransactionFilter& filter = {}) const;

    storage::StateDocumentV1 loadDocument() const;
    void saveDocument(const storage::StateDocumentV1& doc) const;
    void exportTransactions(const std::filesystem::path& exportPath,
                            const std::vector<storage::ExportRowV1>& rows) const;

private:
    std::filesystem::path statePath_;
};

} // namespace finance

namespace finance::storage {
using ::finance::FinanceStorage;
}
