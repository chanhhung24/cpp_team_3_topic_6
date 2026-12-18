#include "finance/FinanceStorage.h"

#include "finance/BudgetService.h"
#include "finance/RecurringExpense.h"
#include "finance/RecurringScheduler.h"
#include "finance/TransactionModels.h"

#include <cctype>
#include <fstream>
#include <sstream>
#include <set>
#include <unordered_map>
#include <utility>

namespace fs = std::filesystem;

namespace finance::storage {

namespace {

bool startsWithUtf8Bom(const std::string& s) noexcept {
    return s.size() >= 3 &&
           static_cast<unsigned char>(s[0]) == 0xEF &&
           static_cast<unsigned char>(s[1]) == 0xBB &&
           static_cast<unsigned char>(s[2]) == 0xBF;
}

bool parseInt64Strict(const std::string& raw, std::int64_t& out) {
    if (raw.empty()) {
        return false;
    }
    std::size_t idx = 0;
    if (raw[idx] == '+' || raw[idx] == '-') {
        ++idx;
    }
    if (idx >= raw.size()) {
        return false;
    }
    for (std::size_t i = idx; i < raw.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(raw[i]))) {
            return false;
        }
    }
    try {
        long long val = std::stoll(raw);
        out = static_cast<std::int64_t>(val);
        return true;
    } catch (...) {
        return false;
    }
}

// Tách từng bản ghi/dòng CSV có hỗ trợ nháy kép ("...""...") và báo đúng số dòng (1-based)
class RawCsvLine {
public:
    std::size_t lineNumber = 0;
    std::vector<std::string> fields;
};

std::vector<RawCsvLine> splitCsvRecords(const std::string& content, bool rejectLeadingBom) {
    if (rejectLeadingBom && startsWithUtf8Bom(content)) {
        throw StorageError("UTF-8 BOM is not allowed in CSV v1", 1);
    }

    std::vector<RawCsvLine> records;
    std::vector<std::string> currentFields;
    std::string currentField;
    bool inQuotes = false;
    bool closedQuote = false;
    std::size_t currentLine = 1;
    std::size_t recordStartLine = 1;
    bool recordHasAnyChar = false;

    auto finishRecord = [&](std::size_t lineNo) {
        if (!recordHasAnyChar && currentFields.empty() && currentField.empty()) {
            throw StorageError("Empty line is not allowed in CSV v1", lineNo);
        }
        currentFields.push_back(currentField);
        records.push_back(RawCsvLine{lineNo, std::move(currentFields)});
        currentFields.clear();
        currentField.clear();
        recordHasAnyChar = false;
        closedQuote = false;
    };

    for (std::size_t i = 0; i < content.size(); ++i) {
        const char ch = content[i];

        if (!recordHasAnyChar && !inQuotes && currentFields.empty() && currentField.empty()) {
            recordStartLine = currentLine;
        }

        if (inQuotes) {
            recordHasAnyChar = true;
            if (ch == '"') {
                if (i + 1 < content.size() && content[i + 1] == '"') {
                    currentField.push_back('"');
                    ++i;
                } else {
                    inQuotes = false;
                    closedQuote = true;
                }
            } else {
                if (ch == '\n' || ch == '\r') {
                    throw StorageError("Không hỗ trợ trường CSV nhiều dòng.", recordStartLine);
                }
                currentField.push_back(ch);
            }
        } else {
            if (closedQuote && ch != ',' && ch != '\r' && ch != '\n') {
                throw StorageError("Có ký tự thừa sau dấu ngoặc kép.", currentLine);
            }
            if (ch == '"') {
                if (!currentField.empty()) {
                    throw StorageError("Unexpected quote inside unquoted CSV field", currentLine);
                }
                inQuotes = true;
                recordHasAnyChar = true;
            } else if (ch == ',') {
                currentFields.push_back(currentField);
                currentField.clear();
                closedQuote = false;
                recordHasAnyChar = true;
            } else if (ch == '\r') {
                if (i + 1 < content.size() && content[i + 1] == '\n') {
                    ++i;
                } else {
                    throw StorageError("Chỉ hỗ trợ xuống dòng LF hoặc CRLF.", currentLine);
                }
                finishRecord(recordStartLine);
                ++currentLine;
            } else if (ch == '\n') {
                finishRecord(recordStartLine);
                ++currentLine;
            } else {
                currentField.push_back(ch);
                recordHasAnyChar = true;
            }
        }
    }

    if (inQuotes) {
        throw StorageError("Unterminated quoted field in CSV v1", recordStartLine);
    }

    if (recordHasAnyChar || !currentFields.empty() || !currentField.empty()) {
        finishRecord(recordStartLine);
    }

    return records;
}

std::string escapeCsvField(const std::string& field) {
    const bool needsQuotes =
        field.find(',') != std::string::npos ||
        field.find('"') != std::string::npos ||
        field.find('\n') != std::string::npos ||
        field.find('\r') != std::string::npos;

    if (!needsQuotes) {
        return field;
    }

    std::string out;
    out.reserve(field.size() + 4);
    out.push_back('"');
    for (char ch : field) {
        if (ch == '"') {
            out.append("\"\"");
        } else {
            out.push_back(ch);
        }
    }
    out.push_back('"');
    return out;
}

std::string normalizeLf(const std::string& content) {
    std::string out;
    out.reserve(content.size());
    for (std::size_t i = 0; i < content.size(); ++i) {
        if (content[i] == '\r') {
            if (i + 1 < content.size() && content[i + 1] == '\n') {
                ++i;
            }
            out.push_back('\n');
        } else {
            out.push_back(content[i]);
        }
    }
    return out;
}

fs::path normalizedPathForCompare(const fs::path& p) {
    std::error_code ec;
    fs::path canonical = fs::weakly_canonical(p, ec);
    if (!ec) {
        return canonical.lexically_normal();
    }
    return fs::absolute(p, ec).lexically_normal();
}

bool pathsReferToSameTarget(const fs::path& a, const fs::path& b) {
    if (a.empty() || b.empty()) {
        return false;
    }
    std::error_code ec;
    if (fs::exists(a, ec) && fs::exists(b, ec)) {
        const bool equiv = fs::equivalent(a, b, ec);
        if (!ec && equiv) {
            return true;
        }
    }
    return normalizedPathForCompare(a) == normalizedPathForCompare(b);
}

} // namespace

StateDocumentV1 parseAndValidateStateV1(const std::string& content) {
    if (content.empty()) {
        throw StorageError("State content is empty", 1);
    }

    const std::vector<RawCsvLine> lines = splitCsvRecords(content, true);
    if (lines.empty()) {
        throw StorageError("State content has no records", 1);
    }

    StateDocumentV1 doc;
    int lastTag = -1;
    std::unordered_map<Id, Money> balances;
    std::set<std::pair<std::string, std::string>> budgetKeys;
    std::map<Id, RecurringRule> rules;
    std::set<Id> transactionIds;
    std::set<std::pair<Id, std::string>> recurringPeriods;

    for (const auto& rec : lines) {
        const auto line = rec.lineNumber;
        const auto& fields = rec.fields;
        const auto& tag = fields.front();
        const int order = tag == "META" ? 0 : tag == "ACCOUNT" ? 1 : tag == "BUDGET" ? 2 :
            tag == "RULE" ? 3 : tag == "TX" ? 4 : -1;
        if (order < 0 || order < lastTag || (order == 0 && lastTag >= 0) ||
            (lastTag < 0 && order != 0)) {
            throw StorageError("Loại hoặc thứ tự bản ghi CSV không hợp lệ.", line);
        }

        const auto number = [&](std::size_t column) {
            std::int64_t value = 0;
            if (!parseInt64Strict(fields.at(column), value)) {
                throw StorageError("Số nguyên không hợp lệ.", line);
            }
            return value;
        };
        const auto requireSize = [&](std::size_t size) {
            if (fields.size() != size) {
                throw StorageError("Số cột không đúng với bản ghi " + tag + ".", line);
            }
        };

        try {
            if (order == 0) {
                requireSize(5);
                if (number(1) != 1) throw std::invalid_argument("Phiên bản CSV không được hỗ trợ.");
                doc.nextAccountId = number(2);
                doc.nextTransactionId = number(3);
                doc.nextRuleId = number(4);
                if (doc.nextAccountId < 1 || doc.nextTransactionId < 1 || doc.nextRuleId < 1) {
                    throw std::invalid_argument("ID tiếp theo phải dương.");
                }
            } else if (order == 1) {
                requireSize(5);
                AccountRecordV1 row{number(1), fields[2], fields[3], number(4)};
                Account account(row.id, row.name, parseAccountType(row.type), row.openingBalance);
                if (row.id >= doc.nextAccountId || !balances.emplace(row.id, account.openingBalance()).second) {
                    throw std::invalid_argument("ID tài khoản trùng hoặc vượt bộ cấp ID.");
                }
                doc.accounts.push_back(std::move(row));
            } else if (order == 2) {
                requireSize(4);
                BudgetRecordV1 row{fields[1], fields[2], number(3)};
                Budget budget(row.category, row.month, row.limit);
                if (!budgetKeys.emplace(budget.category(), budget.month()).second) {
                    throw std::invalid_argument("Trùng ngân sách theo danh mục và tháng.");
                }
                doc.budgets.push_back(std::move(row));
            } else if (order == 3) {
                requireSize(7);
                RuleRecordV1 row{number(1), number(2), number(3), fields[4], fields[5], fields[6]};
                if (row.id >= doc.nextRuleId || balances.count(row.accountId) == 0) {
                    throw std::invalid_argument("ID quy tắc hoặc tham chiếu tài khoản không hợp lệ.");
                }
                if (!rules.try_emplace(row.id, row.id, row.accountId, row.amount, row.category,
                                       row.description, Date::parse(row.startDate)).second) {
                    throw std::invalid_argument("Trùng ID quy tắc.");
                }
                doc.rules.push_back(std::move(row));
            } else {
                requireSize(10);
                TransactionRecordV1 row{number(1), fields[2], fields[3], number(4), number(5),
                                        fields[6], fields[7], number(8), fields[9]};
                const auto balance = balances.find(row.accountId);
                if (row.id < 1 || row.id >= doc.nextTransactionId || !transactionIds.insert(row.id).second ||
                    balance == balances.end() || row.amount <= 0) {
                    throw std::invalid_argument("ID, tài khoản hoặc số tiền giao dịch không hợp lệ.");
                }
                const Date date = Date::parse(row.date);
                const bool income = row.type == "Income";
                if (!isCategory(row.category, income)) {
                    throw std::invalid_argument("Danh mục giao dịch không hợp lệ.");
                }
                validateText(row.description, "Mô tả giao dịch");
                if (row.type == "RecurringExpense") {
                    const auto source = rules.find(row.ruleId);
                    if (source == rules.end()) throw std::invalid_argument("Không tìm thấy quy tắc nguồn.");
                    const auto& rule = source->second;
                    if (row.accountId != rule.accountId() || row.amount != rule.amount() ||
                        row.category != rule.category() || row.description != rule.description() ||
                        date < rule.startDate() || date != rule.dueDate(date.year(), date.month()) ||
                        row.period != date.monthKey() ||
                        !recurringPeriods.emplace(row.ruleId, row.period).second) {
                        throw std::invalid_argument("Kỳ định kỳ trùng hoặc không khớp quy tắc nguồn.");
                    }
                } else if ((!income && row.type != "Expense") || row.ruleId != 0 || !row.period.empty()) {
                    throw std::invalid_argument("Loại hoặc metadata giao dịch thường không hợp lệ.");
                }
                balance->second = checkedAdd(balance->second, income ? row.amount : -row.amount);
                doc.transactions.push_back(std::move(row));
            }
        } catch (const std::invalid_argument& error) {
            throw StorageError(error.what(), line);
        } catch (const std::overflow_error& error) {
            throw StorageError(error.what(), line);
        }
        lastTag = order;
    }

    return doc;
}

std::string serializeStateV1(const StateDocumentV1& doc) {
    std::ostringstream oss;
    oss << "META," << doc.formatVersion << ","
        << doc.nextAccountId << ","
        << doc.nextTransactionId << ","
        << doc.nextRuleId << "\n";

    for (const auto& acc : doc.accounts) {
        oss << "ACCOUNT," << acc.id << ","
            << escapeCsvField(acc.name) << ","
            << escapeCsvField(acc.type) << ","
            << acc.openingBalance << "\n";
    }

    for (const auto& b : doc.budgets) {
        oss << "BUDGET,"
            << escapeCsvField(b.category) << ","
            << escapeCsvField(b.month) << ","
            << b.limit << "\n";
    }

    for (const auto& r : doc.rules) {
        oss << "RULE," << r.id << ","
            << r.accountId << ","
            << r.amount << ","
            << escapeCsvField(r.category) << ","
            << escapeCsvField(r.description) << ","
            << escapeCsvField(r.startDate) << "\n";
    }

    for (const auto& tx : doc.transactions) {
        oss << "TX," << tx.id << ","
            << escapeCsvField(tx.type) << ","
            << escapeCsvField(tx.date) << ","
            << tx.amount << ","
            << tx.accountId << ","
            << escapeCsvField(tx.category) << ","
            << escapeCsvField(tx.description) << ","
            << tx.ruleId << ","
            << escapeCsvField(tx.period) << "\n";
    }

    return oss.str();
}

fs::path backupPathFor(const fs::path& targetPath) {
    fs::path path = targetPath;
    path += ".bak";
    return path;
}

fs::path tempPathFor(const fs::path& targetPath) {
    fs::path path = targetPath;
    path += ".tmp";
    return path;
}

void validateExportTarget(const fs::path& exportPath, const fs::path& statePath) {
    if (exportPath.empty()) throw StorageError("Đường dẫn xuất CSV không được rỗng.");
    if (statePath.empty()) return;
    for (const auto& protectedPath : {statePath, backupPathFor(statePath), tempPathFor(statePath)}) {
        if (pathsReferToSameTarget(exportPath, protectedPath) ||
            pathsReferToSameTarget(tempPathFor(exportPath), protectedPath)) {
            throw StorageError("Đường dẫn xuất CSV trùng file trạng thái, bản sao hoặc file tạm.");
        }
    }
}

void writeAtomicLfFile(const fs::path& targetPath, const std::string& content,
                       bool maintainBackup, const fs::path& protectedStatePath) {
    validateExportTarget(targetPath, protectedStatePath);
    const auto backup = backupPathFor(targetPath);
    const auto temporary = tempPathFor(targetPath);
    const auto targetType = fs::symlink_status(targetPath).type();
    const bool targetExists = targetType != fs::file_type::not_found;
    if (targetExists && targetType != fs::file_type::regular) {
        throw StorageError("Đích ghi phải là một file thường.");
    }
    const auto backupType = fs::symlink_status(backup).type();
    const bool backupExists = backupType != fs::file_type::not_found;
    if (maintainBackup && backupExists && (!targetExists || backupType != fs::file_type::regular)) {
        throw StorageError("Cần kiểm tra và phục hồi bản sao .bak trước khi ghi.");
    }
    if (fs::symlink_status(temporary).type() != fs::file_type::not_found) {
        throw StorageError("Đường dẫn .tmp đã tồn tại. Hãy kiểm tra trước khi ghi lại.");
    }
    if (targetPath.has_parent_path()) fs::create_directories(targetPath.parent_path());

    const std::string normalized = normalizeLf(content);
    try {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output) throw StorageError("Không mở được file tạm để ghi.");
        output.write(normalized.data(), static_cast<std::streamsize>(normalized.size()));
        output.flush();
        output.close();
        if (!output) throw StorageError("Không ghi hoặc đóng được file tạm.");

        if (maintainBackup && targetExists && !backupExists) {
            fs::copy_file(targetPath, backup);
        }
        // Replace in one operation. If rename fails, the existing file stays at its path.
        fs::rename(temporary, targetPath);
    } catch (const fs::filesystem_error& error) {
        std::error_code ignored;
        fs::remove(temporary, ignored);
        throw StorageError(error.what());
    } catch (...) {
        std::error_code ignored;
        fs::remove(temporary, ignored);
        throw;
    }
}

std::string formatExportCsvV1(const std::vector<ExportRowV1>& rows) {
    std::ostringstream oss;
    oss << "id,date,type,amount_vnd,account_id,account_name,category,description,rule_id,period\n";

    for (const auto& row : rows) {
        oss << escapeCsvField(row.id) << ","
            << escapeCsvField(row.date) << ","
            << escapeCsvField(row.type) << ","
            << escapeCsvField(row.amountVnd) << ","
            << escapeCsvField(row.accountId) << ","
            << escapeCsvField(row.accountName) << ","
            << escapeCsvField(row.category) << ","
            << escapeCsvField(row.description) << ","
            << escapeCsvField(row.ruleId) << ","
            << escapeCsvField(row.period) << "\n";
    }

    return oss.str();
}

} // namespace finance::storage

namespace finance {
using namespace storage;

FinanceStorage::FinanceStorage(fs::path statePath) : statePath_(std::move(statePath)) {
    if (statePath_.empty()) throw StorageError("Đường dẫn lưu trạng thái không được rỗng.");
}

const fs::path& FinanceStorage::statePath() const noexcept {
    return statePath_;
}

StateDocumentV1 FinanceStorage::loadDocument() const {
    std::ifstream input(statePath_, std::ios::binary);
    if (!input) throw StorageError("Không mở được file trạng thái: " + statePath_.string());
    const std::string content((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    return parseAndValidateStateV1(content);
}

void FinanceStorage::saveDocument(const StateDocumentV1& doc) const {
    const auto content = serializeStateV1(doc);
    static_cast<void>(parseAndValidateStateV1(content));
    writeAtomicLfFile(statePath_, content, true);
}

bool FinanceStorage::load(FinanceManager& manager, BudgetService& budgets, RecurringScheduler& scheduler) const {
    if (!fs::exists(statePath_)) {
        if (fs::symlink_status(backupPathFor(statePath_)).type() != fs::file_type::not_found) {
            throw StorageError("Thiếu file trạng thái. Hãy kiểm tra và phục hồi bản .bak.");
        }
        return false;
    }

    const auto document = loadDocument();
    FinanceManager loadedManager;
    BudgetService loadedBudgets;
    RecurringScheduler loadedScheduler;

    loadedManager.nextAccountId_ = document.nextAccountId;
    loadedManager.nextTransactionId_ = document.nextTransactionId;
    loadedScheduler.nextRuleId_ = document.nextRuleId;
    for (const auto& row : document.accounts) {
        loadedManager.accounts_.try_emplace(row.id, row.id, row.name, parseAccountType(row.type),
                                            row.openingBalance);
    }
    for (const auto& row : document.budgets) {
        loadedBudgets.budgets_.emplace_back(row.category, row.month, row.limit);
    }
    for (const auto& row : document.rules) {
        loadedScheduler.rules_.try_emplace(row.id, row.id, row.accountId, row.amount, row.category,
                                            row.description, Date::parse(row.startDate));
    }
    for (const auto& row : document.transactions) {
        const Date date = Date::parse(row.date);
        std::unique_ptr<Transaction> transaction;
        if (row.type == "Income") {
            transaction = std::make_unique<Income>(row.id, date, row.amount, row.accountId,
                                                  row.category, row.description);
        } else if (row.type == "Expense") {
            transaction = std::make_unique<Expense>(row.id, date, row.amount, row.accountId,
                                                   row.category, row.description);
        } else {
            transaction = std::make_unique<RecurringExpense>(row.id, date, row.amount, row.accountId,
                                                             row.category, row.description,
                                                             row.ruleId, row.period);
        }
        loadedManager.transactions_.push_back(std::move(transaction));
    }
    loadedManager.validateState();

    // Publish together after validation. The loaded manager starts with an empty undo stack.
    manager.accounts_.swap(loadedManager.accounts_);
    manager.transactions_.swap(loadedManager.transactions_);
    manager.undoHistory_.swap(loadedManager.undoHistory_);
    manager.nextAccountId_ = loadedManager.nextAccountId_;
    manager.nextTransactionId_ = loadedManager.nextTransactionId_;
    budgets.budgets_.swap(loadedBudgets.budgets_);
    scheduler.rules_.swap(loadedScheduler.rules_);
    scheduler.nextRuleId_ = loadedScheduler.nextRuleId_;
    return true;
}

void FinanceStorage::save(const FinanceManager& manager, const BudgetService& budgets,
                          const RecurringScheduler& scheduler) const {
    manager.validateState();
    StateDocumentV1 doc;
    doc.nextAccountId = manager.nextAccountId_;
    doc.nextTransactionId = manager.nextTransactionId();
    doc.nextRuleId = scheduler.nextRuleId();
    for (const auto& item : manager.accounts()) {
        const auto& account = item.second;
        doc.accounts.push_back({account.id(), account.name(), accountTypeName(account.type()),
                                account.openingBalance()});
    }
    for (const auto& budget : budgets.budgets()) {
        doc.budgets.push_back({budget.category(), budget.month(), budget.limit()});
    }
    for (const auto& item : scheduler.rules()) {
        const auto& rule = item.second;
        doc.rules.push_back({rule.id(), rule.accountId(), rule.amount(), rule.category(),
                             rule.description(), rule.startDate().str()});
    }
    for (const auto& tx : manager.transactions()) {
        doc.transactions.push_back({tx->id(), tx->type(), tx->date().str(), tx->amount(),
                                    tx->accountId(), tx->category(), tx->description(),
                                    tx->ruleId(), tx->period()});
    }
    saveDocument(doc);
}

void FinanceStorage::exportTransactions(const fs::path& exportPath,
                                        const std::vector<ExportRowV1>& rows) const {
    writeAtomicLfFile(exportPath, formatExportCsvV1(rows), false, statePath_);
}

void FinanceStorage::exportTransactions(const FinanceManager& manager, const fs::path& exportPath,
                                        const TransactionFilter& filter) const {
    std::vector<ExportRowV1> rows;
    for (const auto* tx : TransactionQuery::query(manager, filter)) {
        rows.push_back({std::to_string(tx->id()), tx->date().str(), tx->type(),
                        std::to_string(tx->amount()), std::to_string(tx->accountId()),
                        manager.account(tx->accountId()).name(), tx->category(),
                        tx->description(), std::to_string(tx->ruleId()), tx->period()});
    }
    exportTransactions(exportPath, rows);
}

} // namespace finance
