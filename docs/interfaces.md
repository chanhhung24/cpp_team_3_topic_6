# Hợp đồng giao tiếp giữa các module

Tài liệu thống nhất API và trách nhiệm giữa các module để các thành viên phát triển
và tích hợp. Header hiện có: Types, Account, Transaction (interface), FinanceManager.
Các module tiếp theo được triển khai theo phân công và chữ ký bên dưới.

## 1. Phần đã có — Chánh Hưng

- Types.h: `Id`, `Money` = long long; `checkedAdd`, `validateText`.
- Account.h: AccountType Cash/Bank/EWallet; Account với id/name/type/openingBalance;
  balance tính từ giao dịch, không cache số dư độc lập.
- Transaction.h: interface abstract, destructor ảo; `id`, `accountId`, `amount`,
  `signedAmount`, `type`, `date`, `category`, `description`; metadata `ruleId=0`,
  `period` rỗng mặc định. Date chỉ forward declaration.
- FinanceManager: `addAccount`, `account`, `balance`, `totalBalance`, `accounts`,
  `transactions`, `nextTransactionId`, `record`, `recordRecurringBatch`,
  `undoLastManualTransaction`.

Caller tạo đối tượng giao dịch với ID lấy từ nextTransactionId rồi truyền unique_ptr
vào record. Manager kiểm tra account, ID kế tiếp, số tiền dương và dấu khớp type.
Thu type Income, chi Expense, chi định kỳ RecurringExpense (đúng chuỗi này).
record chỉ nhận manual và đưa vào stack; batch chỉ nhận RecurringExpense, ID liên
tiếp, bảo toàn ledger/next ID khi cả đợt lỗi. Ownership đối tượng đầu vào được
chuyển vào hàm, kể cả khi bị từ chối; caller phải tạo lại nếu thử lại.

Batch không biết ngày/quy tắc và không chống trùng kỳ; đó là việc Bảo Long.
Core không xác thực danh mục/ngày vì chưa có model thực của Minh Huy. Test double
không có dữ liệu ngày và không được đưa vào sản phẩm.

## 2. Minh Huy — Date, models và query

Tạo `Date.h/.cpp`, `TransactionModels.h` + `Transaction.cpp`,
`TransactionQuery.h/.cpp`. Không đổi interface Transaction.h.

- Date: constructor `(int year,int month,int day)`, parse(string), daysInMonth,
  validateMonth, year/month/day, str(), monthKey(), so sánh `<`, `==`, `<=`.
- `TransactionRecord` là lớp abstract dẫn từ Transaction, giữ chung id, date,
  amount, accountId, category, description và implement getter. Các thuộc tính
  private; signedAmount/type còn abstract.
- Income và Expense kế thừa TransactionRecord, constructor
  `(Id,Date,Money,Id,std::string category,std::string description)`; kiểm tra danh
  mục đúng loại, tiền/ID dương, văn bản một dòng. Income signed dương, Expense âm.
  Expense không final để Bảo Long kế thừa.
- Các hàm `incomeCategories`, `expenseCategories`, `isCategory(category,bool income)`.
- TransactionFilter constructor các optional `(Date from,Date to,string category,
  Id accountId)`, mặc định tất cả rỗng; matches(const Transaction&), accountId().
- `FinanceManager::queryTransactions(const TransactionFilter&)` dùng thuật toán chung
  của `TransactionQuery::query(const FinanceManager&, const TransactionFilter& = {})`.
  Các điều kiện kết hợp theo AND. Kết quả là `vector<const Transaction*>` sắp xếp
  theo ngày và ID. Tài khoản lọc phải tồn tại.

## 3. Tuyết Minh — Budget và BudgetService

Tạo `Budget.h/.cpp`, `BudgetService.h/.cpp`. Không thêm budget vào manager.

- Budget(category,month,limit), getter, `status(Money spent)` trả BudgetStatus
  Below/Reached/Exceeded, `remaining(spent)` trả limit−spent; spent âm bị từ chối.
- BudgetService::setBudget(category,month,limit), budgets() const;
  `spent(const FinanceManager&,category,month) const` cộng amount của khoản signed
  âm đúng tháng/danh mục, dùng checkedAdd. Cập nhật khóa danh mục+tháng thay vì trùng.
- Service sở hữu vector<Budget>; khai báo friend FinanceStorage để load bản tạm.
- Không cout/cin; không tự viết UI/chart. Khác loại Income không được tính chi.

## 4. Bảo Long — RecurringExpense, Rule và Scheduler

Tạo `RecurringExpense.h/.cpp`, `RecurringRule.h/.cpp`, `RecurringScheduler.h/.cpp`.

- RecurringExpense kế thừa Expense từ TransactionModels; constructor như Expense
  cộng `(Id ruleId,string period)`, override type/ruleId/period.
- Rule `(Id,Id accountId,Money,string category,string description,Date startDate)`,
  getter tương ứng, dueDate(year,month) clamp theo ngày bắt đầu.
- Scheduler sở hữu map<Id,RecurringRule>, nextRuleId=1;
  `addRule(const FinanceManager&,Id accountId,Money,string category,string description,Date start)`
  trả Id; `rules() const`, `nextRuleId() const`, `simulate(FinanceManager&,const Date&)`
  trả số giao dịch sinh.
- Quét metadata từ manager để chống trùng `(ruleId,period)` kể cả sau load. Chỉ sinh
  từ ngày bắt đầu tới ngày đích, giữ rule ID tăng rồi tháng tăng. Lấy next transaction
  ID, dựng batch, gọi manager.recordRecurringBatch; không tự trừ tiền.
- Friend FinanceStorage để restore rules/counter; không có thread hoặc lịch thật.

## 5. Đăng Khoa — persistence

Dùng `#include "finance/FinanceStorage.h"`. Constructor của `finance::FinanceStorage` nhận `std::filesystem::path statePath`.

- `bool load(FinanceManager&,BudgetService&,RecurringScheduler&) const`;
- `save(const FinanceManager&,const BudgetService&,const RecurringScheduler&) const`;
- `exportTransactions(const FinanceManager&,const filesystem::path&,const TransactionFilter& = {}) const`.

Load các đối tượng tạm, tạo đúng lớp, kiểm tra toàn bộ rồi move vào cả ba đích.
Không gọi record để khôi phục vì lịch sử có ID khuyết sau undo; dùng friend để
restore và manager.validateState() để kiểm tra phần ledger. Tự kiểm tra thêm
category/date/rule/period/budget và tương quan nguồn. Không restore stack undo.
Thiếu file trả false và giữ trạng thái hiện tại; file hỏng throw báo số dòng.
Format cố định trong storage-format.md; không đổi chữ ký manager để tiện parser.

## 6. Văn Khánh — terminal và report

Tạo `InputHelper.h/.cpp`, `ReportService.h/.cpp`, `ConsoleApp.h/.cpp`, `src/main.cpp`.
ConsoleApp sở hữu manager, BudgetService, RecurringScheduler, storage; gọi đúng API.
Report nhận const references và ostream; không sửa dữ liệu.

- Menu: tài khoản, thu/chi, tìm/lọc, ngân sách, định kỳ, mô phỏng, báo cáo ASCII,
  save/retry, export, undo và thoát.
- Mặc định data/state.csv, tùy chọn --data path, --ascii, --help. Paths tương đối
  theo working directory. Input số có kiểm tra phạm vi, retry trường lỗi, EOF thoát.
- Tự save sau mutation; lỗi chưa lưu có thông báo/thử lại/thoát có lựa chọn.
- Chart chi 12 tháng theo năm, không chia 0/nhân tiền gây tràn; # fallback.
- Khi đủ module và src/main.cpp mới biên dịch student_finance; trước đó có thể làm thiết kế,
  fixture kiểm thử và từng report, không tự implement dependency của người khác.

## File và test chung

Biên dịch trực tiếp bằng compiler C++17 theo README. Script trong `scripts/` lấy
các source hiện có (trừ main), rồi biên dịch riêng từng file `tests/*Tests.cpp`
có main. Test trả khác 0 khi lỗi. Nếu cần fixture, chạy từ thư mục gốc repo và dùng
đường dẫn tương đối; không phụ thuộc macro đường dẫn do hệ thống build cung cấp.
Không copy test double vào model thực. Nếu cần đổi chữ ký, Chánh Hưng chốt và cập
nhật hợp đồng, caller và test trong cùng PR.
