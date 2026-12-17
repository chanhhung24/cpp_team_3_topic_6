#include "FinanceStorage.h"

#include <cctype>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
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

std::string trimCr(std::string s) {
    if (!s.empty() && s.back() == '\r') {
        s.pop_back();
    }
    return s;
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

bool parseIntStrict(const std::string& raw, int& out) {
    std::int64_t tmp = 0;
    if (!parseInt64Strict(raw, tmp)) {
        return false;
    }
    if (tmp < -2147483648LL || tmp > 2147483647LL) {
        return false;
    }
    out = static_cast<int>(tmp);
    return true;
}

// Tách từng bản ghi/dòng CSV có hỗ trợ nháy kép ("...""...") và báo đúng số dòng (1-based)
struct RawCsvLine {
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
                }
            } else {
                if (ch == '\n') {
                    ++currentLine;
                }
                currentField.push_back(ch);
            }
        } else {
            if (ch == '"') {
                if (!currentField.empty()) {
                    throw StorageError("Unexpected quote inside unquoted CSV field", currentLine);
                }
                inQuotes = true;
                recordHasAnyChar = true;
            } else if (ch == ',') {
                currentFields.push_back(currentField);
                currentField.clear();
                recordHasAnyChar = true;
            } else if (ch == '\r') {
                if (i + 1 < content.size() && content[i + 1] == '\n') {
                    ++i;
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
    bool seenMeta = false;
    std::unordered_set<std::int64_t> accountIds;
    std::unordered_set<std::string> budgetKeys;
    std::unordered_set<std::int64_t> ruleIds;
    std::unordered_set<std::int64_t> txIds;

    for (const auto& rec : lines) {
        const std::size_t ln = rec.lineNumber;
        if (rec.fields.empty() || rec.fields[0].empty()) {
            throw StorageError("Missing record type", ln);
        }

        const std::string& tag = rec.fields[0];

        if (tag == "META") {
            if (seenMeta) {
                throw StorageError("Duplicate META record", ln);
            }
            if (rec.fields.size() != 5) {
                throw StorageError("META record must have 5 fields", ln);
            }
            int version = 0;
            std::int64_t nextAcc = 0;
            std::int64_t nextTx = 0;
            std::int64_t nextRule = 0;
            if (!parseIntStrict(rec.fields[1], version) || version != 1) {
                throw StorageError("Invalid format version in META", ln);
            }
            if (!parseInt64Strict(rec.fields[2], nextAcc) || nextAcc < 1 ||
                !parseInt64Strict(rec.fields[3], nextTx) || nextTx < 1 ||
                !parseInt64Strict(rec.fields[4], nextRule) || nextRule < 1) {
                throw StorageError("Invalid next id values in META", ln);
            }
            doc.formatVersion = version;
            doc.nextAccountId = nextAcc;
            doc.nextTransactionId = nextTx;
            doc.nextRuleId = nextRule;
            seenMeta = true;
        } else if (tag == "ACCOUNT") {
            if (rec.fields.size() != 5) {
                throw StorageError("ACCOUNT record must have 5 fields", ln);
            }
            AccountRecordV1 acc;
            if (!parseInt64Strict(rec.fields[1], acc.id) || acc.id <= 0) {
                throw StorageError("Invalid account id", ln);
            }
            if (!accountIds.insert(acc.id).second) {
                throw StorageError("Duplicate account id", ln);
            }
            acc.name = rec.fields[2];
            acc.type = rec.fields[3];
            if (acc.name.empty() || acc.type.empty()) {
                throw StorageError("Account name and type must not be empty", ln);
            }
            if (!parseInt64Strict(rec.fields[4], acc.openingBalance)) {
                throw StorageError("Invalid opening balance", ln);
            }
            doc.accounts.push_back(std::move(acc));
        } else if (tag == "BUDGET") {
            if (rec.fields.size() != 4) {
                throw StorageError("BUDGET record must have 4 fields", ln);
            }
            BudgetRecordV1 b;
            b.category = rec.fields[1];
            b.month = rec.fields[2];
            if (b.category.empty() || b.month.empty()) {
                throw StorageError("Budget category and month must not be empty", ln);
            }
            if (!parseInt64Strict(rec.fields[3], b.limit) || b.limit < 0) {
                throw StorageError("Invalid budget limit", ln);
            }
            const std::string key = b.category + "\n" + b.month;
            if (!budgetKeys.insert(key).second) {
                throw StorageError("Duplicate budget for category and month", ln);
            }
            doc.budgets.push_back(std::move(b));
        } else if (tag == "RULE") {
            if (rec.fields.size() != 7) {
                throw StorageError("RULE record must have 7 fields", ln);
            }
            RuleRecordV1 r;
            if (!parseInt64Strict(rec.fields[1], r.id) || r.id <= 0) {
                throw StorageError("Invalid rule id", ln);
            }
            if (!ruleIds.insert(r.id).second) {
                throw StorageError("Duplicate rule id", ln);
            }
            if (!parseInt64Strict(rec.fields[2], r.accountId) ||
                accountIds.find(r.accountId) == accountIds.end()) {
                throw StorageError("RULE references unknown account id", ln);
            }
            if (!parseInt64Strict(rec.fields[3], r.amount) || r.amount <= 0) {
                throw StorageError("Invalid rule amount", ln);
            }
            r.category = rec.fields[4];
            r.description = rec.fields[5];
            r.startDate = rec.fields[6];
            if (r.category.empty() || r.startDate.empty()) {
                throw StorageError("Rule category and start date must not be empty", ln);
            }
            doc.rules.push_back(std::move(r));
        } else if (tag == "TX") {
            if (rec.fields.size() != 10) {
                throw StorageError("TX record must have 10 fields", ln);
            }
            TransactionRecordV1 tx;
            if (!parseInt64Strict(rec.fields[1], tx.id) || tx.id <= 0) {
                throw StorageError("Invalid transaction id", ln);
            }
            if (!txIds.insert(tx.id).second) {
                throw StorageError("Duplicate transaction id", ln);
            }
            tx.type = rec.fields[2];
            tx.date = rec.fields[3];
            if (tx.type.empty() || tx.date.empty()) {
                throw StorageError("Transaction type and date must not be empty", ln);
            }
            if (!parseInt64Strict(rec.fields[4], tx.amount) || tx.amount <= 0) {
                throw StorageError("Invalid transaction amount", ln);
            }
            if (!parseInt64Strict(rec.fields[5], tx.accountId) ||
                accountIds.find(tx.accountId) == accountIds.end()) {
                throw StorageError("TX references unknown account id", ln);
            }
            tx.category = rec.fields[6];
            tx.description = rec.fields[7];
            if (!parseInt64Strict(rec.fields[8], tx.ruleId) || tx.ruleId < 0) {
                throw StorageError("Invalid transaction rule id", ln);
            }
            tx.period = rec.fields[9];
            doc.transactions.push_back(std::move(tx));
        } else {
            throw StorageError("Unknown record type: " + tag, ln);
        }
    }

    if (!seenMeta) {
        throw StorageError("Missing META record", 1);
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
    std::string s = targetPath.string();
    return fs::path(s + ".bak");
}

fs::path tempPathFor(const fs::path& targetPath) {
    std::string s = targetPath.string();
    return fs::path(s + ".tmp");
}

void writeAtomicLfFile(const fs::path& targetPath,
                       const std::string& content,
                       bool maintainBackup,
                       const fs::path& protectedStatePath) {
    if (targetPath.empty()) {
        throw StorageError("Target file path must not be empty");
    }

    if (!protectedStatePath.empty() && pathsReferToSameTarget(targetPath, protectedStatePath)) {
        throw StorageError("Refusing to overwrite protected state path");
    }

    const fs::path bakPath = backupPathFor(targetPath);
    const fs::path tmpPath = tempPathFor(targetPath);

    std::error_code ec;
    const bool targetExists = fs::exists(targetPath, ec);
    const bool bakExists = fs::exists(bakPath, ec);

    if (maintainBackup && !targetExists && bakExists) {
        throw StorageError("Target file is missing while an unconsumed backup exists");
    }

    if (fs::exists(tmpPath, ec) || fs::is_symlink(tmpPath, ec)) {
        if (fs::is_directory(tmpPath, ec)) {
            throw StorageError("Temporary path exists as a directory");
        }
        fs::remove(tmpPath, ec);
    }

    if (targetPath.has_parent_path()) {
        fs::create_directories(targetPath.parent_path(), ec);
    }

    const std::string normalized = normalizeLf(content);
    {
        std::ofstream ofs(tmpPath, std::ios::binary | std::ios::trunc);
        if (!ofs.is_open()) {
            throw StorageError("Failed to open temporary file for writing");
        }
        ofs.write(normalized.data(), static_cast<std::streamsize>(normalized.size()));
        ofs.flush();
        if (!ofs.good()) {
            ofs.close();
            fs::remove(tmpPath, ec);
            throw StorageError("Failed while writing temporary file");
        }
    }

    if (maintainBackup && targetExists) {
        if (fs::exists(bakPath, ec)) {
            fs::remove(bakPath, ec);
        }
        fs::copy_file(targetPath, bakPath, fs::copy_options::overwrite_existing, ec);
        if (ec) {
            fs::remove(tmpPath, ec);
            throw StorageError("Failed to update backup file");
        }
    }

    if (targetExists) {
        fs::remove(targetPath, ec);
    }
    fs::rename(tmpPath, targetPath, ec);
    if (ec) {
        fs::remove(tmpPath, ec);
        throw StorageError("Failed to move temporary file into place");
    }
}

void validateExportTarget(const fs::path& exportPath,
                          const fs::path& statePath) {
    if (exportPath.empty()) {
        throw StorageError("Export path must not be empty");
    }
    if (statePath.empty()) {
        return;
    }

    const fs::path bakPath = backupPathFor(statePath);
    if (pathsReferToSameTarget(exportPath, statePath) ||
        pathsReferToSameTarget(exportPath, bakPath) ||
        normalizedPathForCompare(exportPath) == normalizedPathForCompare(bakPath)) {
        throw StorageError("Export target cannot point to state file or backup file");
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

FinanceStorage::FinanceStorage(fs::path statePath)
    : statePath_(std::move(statePath)) {}

const fs::path& FinanceStorage::statePath() const noexcept {
    return statePath_;
}

StateDocumentV1 FinanceStorage::loadDocument() const {
    std::ifstream ifs(statePath_, std::ios::binary);
    if (!ifs.is_open()) {
        throw StorageError("Failed to open state file: " + statePath_.string());
    }
    const std::string content((std::istreambuf_iterator<char>(ifs)),
                              std::istreambuf_iterator<char>());
    return parseAndValidateStateV1(content);
}

void FinanceStorage::saveDocument(const StateDocumentV1& doc) const {
    const std::string serialized = serializeStateV1(doc);
    writeAtomicLfFile(statePath_, serialized, true, {});
}

void FinanceStorage::exportTransactions(const fs::path& exportPath,
                                        const std::vector<ExportRowV1>& rows) const {
    validateExportTarget(exportPath, statePath_);
    const std::string csv = formatExportCsvV1(rows);
    writeAtomicLfFile(exportPath, csv, false, statePath_);
}

} // namespace finance::storage
