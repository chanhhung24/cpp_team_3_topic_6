#ifndef FINANCE_STORAGE_H
#define FINANCE_STORAGE_H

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

struct AccountRecordV1 {
    std::int64_t id = 0;
    std::string name;
    std::string type;
    std::int64_t openingBalance = 0;
};

struct BudgetRecordV1 {
    std::string category;
    std::string month;
    std::int64_t limit = 0;
};

struct RuleRecordV1 {
    std::int64_t id = 0;
    std::int64_t accountId = 0;
    std::int64_t amount = 0;
    std::string category;
    std::string description;
    std::string startDate;
};

struct TransactionRecordV1 {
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

struct StateDocumentV1 {
    int formatVersion = 1;
    std::int64_t nextAccountId = 1;
    std::int64_t nextTransactionId = 1;
    std::int64_t nextRuleId = 1;
    std::vector<AccountRecordV1> accounts;
    std::vector<BudgetRecordV1> budgets;
    std::vector<RuleRecordV1> rules;
    std::vector<TransactionRecordV1> transactions;
};

struct ExportRowV1 {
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

class FinanceStorage {
public:
    explicit FinanceStorage(std::filesystem::path statePath);

    const std::filesystem::path& statePath() const noexcept;

    StateDocumentV1 loadDocument() const;
    void saveDocument(const StateDocumentV1& doc) const;
    void exportTransactions(const std::filesystem::path& exportPath,
                            const std::vector<ExportRowV1>& rows) const;

private:
    std::filesystem::path statePath_;
};

} // namespace finance::storage

#endif // FINANCE_STORAGE_H
