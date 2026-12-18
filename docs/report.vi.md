# Báo cáo dự án giữa kỳ — Topic 2

## Thông tin nhóm

**Chánh Hưng, Minh Huy, Tuyết Minh, Bảo Long, Đăng Khoa, Văn Khánh**.
MSSV: bổ sung trước khi nộp. Nguồn yêu cầu: [bản dịch](requirements.vi.md) và PDF gốc.
Phân công chi tiết: [kế hoạch](../tasks/plan.md), [nhiệm vụ cá nhân](../tasks/members/README.md).

## Mục tiêu

Xây dựng ứng dụng terminal giúp theo dõi thu/chi, số dư nhiều tài khoản, hạn mức
ngân sách và khoản chi định kỳ. Có tìm/lọc, biểu đồ ASCII và lưu/tải CSV; thể hiện
kiến thức OOP, STL, quản lý tài nguyên và file stream trong C++17.

## Thiết kế và đối chiếu yêu cầu

```mermaid
classDiagram
    Transaction <|-- TransactionRecord
    TransactionRecord <|-- Income
    TransactionRecord <|-- Expense
    Expense <|-- RecurringExpense
    FinanceManager *-- Account
    FinanceManager *-- Transaction
    BudgetService *-- Budget
    RecurringScheduler *-- RecurringRule
    ConsoleApp *-- FinanceManager
    ConsoleApp *-- BudgetService
    ConsoleApp *-- RecurringScheduler
    ConsoleApp *-- FinanceStorage
    ConsoleApp *-- InputHelper
    ConsoleApp *-- ReportService
    ConsoleApp ..> TransactionQuery
```

| Yêu cầu | Thành phần | Kiểm chứng qua menu |
|---|---|---|
| Giao dịch đa hình | `Income`, `Expense`, `RecurringExpense` | Ghi thu/chi và sinh chi định kỳ |
| Số dư nhiều tài khoản | `Account`, `FinanceManager` | Tạo ba loại và đối chiếu số dư |
| Ngân sách và cảnh báo | `BudgetService`, `Budget` | Hạn mức 100.000, chi 200.000 và cảnh báo |
| Chi định kỳ | `RecurringScheduler`, `RecurringRule` | Xử lý ngày 31, cuối tháng và ngày đích |
| Tìm, lọc | `FinanceManager::queryTransactions`, `TransactionQuery` | Kết hợp khoảng ngày, danh mục và tài khoản |
| Biểu đồ ASCII | `ReportService` | Đối chiếu mức chi từng tháng và thanh `#` |
| Lưu, tải và xuất CSV | `FinanceStorage` | Mở lại sổ, xuất lọc và mô phỏng lại không trùng |

`ConsoleApp` điều hướng bằng menu và gọi các module qua API. Giao dịch dùng
`unique_ptr` để chuyển quyền sở hữu vào sổ. `map` lưu tài khoản và quy tắc,
`vector` giữ giao dịch và kết quả truy vấn, `stack` ghi lịch sử hoàn tác.

Bảy bộ kiểm thử được chạy bằng biên dịch trực tiếp trên macOS. Kịch bản tích hợp
kiểm tra số dư 2.800.000 VND, chi tháng 1 và 2, tệp CSV được lọc, tải lại và lỗi
ghi. Xem [kịch bản demo](slides.vi.md) và [biên bản lưu trữ](reviews/dang-khoa.md).
Kết quả CI của từng phần thuộc [lịch sử PR](https://github.com/chanhhung24/cpp_team_3_topic_6/pulls?q=is%3Apr+is%3Amerged).
Nhóm bổ sung minh chứng CI của bản tích hợp và kết quả diễn tập.

### Minh Huy — Date, giao dịch đa hình và tìm/lọc

**Bài toán.** Core chỉ có interface `Transaction` và không kiểm tra ngày hay danh mục.
Cần kiểu ngày hợp lệ dùng chung, giao dịch thu/chi thật cho manager, và chức năng
tìm/lọc theo khoảng ngày, danh mục, tài khoản (yêu cầu 1 và 5).

**Constructor và invariant.** Mỗi lớp tự kiểm tra dữ liệu trong constructor và throw
`std::invalid_argument` khi sai, nên đã có đối tượng thì đối tượng đó hợp lệ:

- `Date` không có constructor mặc định; năm 1900–9999, tháng 1–12, ngày theo
  `daysInMonth` có tính năm nhuận (chia hết cho 4 và không chia hết cho 100, hoặc
  chia hết cho 400). `parse` chỉ nhận đúng `YYYY-MM-DD`.
- `TransactionRecord` giữ id, ngày, số tiền, tài khoản, danh mục, mô tả ở dạng
  private; ID/tiền phải dương, danh mục đúng loại thu/chi, mô tả một dòng. Thuộc tính
  không có setter nên invariant giữ nguyên suốt vòng đời.

**Kế thừa, lớp trừu tượng và hàm ảo.** `Transaction` (interface của core) ←
`TransactionRecord` (abstract, cài đặt getter chung) ← `Income` / `Expense`.
`signedAmount()` và `type()` là hàm ảo thuần ở `TransactionRecord`; `Income` trả
`+amount`, `Expense` trả `−amount`. Manager chỉ gọi qua con trỏ `Transaction` nên số
dư tính đúng cho mọi lớp con mà không cần biết lớp cụ thể. `Income` là `final`;
`Expense` không `final` để `RecurringExpense` của Bảo Long kế thừa.

**unique_ptr và ownership.** Caller tạo giao dịch bằng
`std::make_unique<Income>(manager.nextTransactionId(), ...)` rồi chuyển quyền sở hữu vào
`manager.record`. Manager giữ `vector<unique_ptr<Transaction>>`; destructor ảo của
`Transaction` bảo đảm hủy đúng lớp con khi undo hoặc khi manager bị hủy, không có
`new/delete` thủ công. Query trả `vector<const Transaction*>` là con trỏ không sở hữu,
chỉ dùng tới lần thay đổi ledger kế tiếp.

**Thuật toán query.** `TransactionFilter` có bốn điều kiện `std::optional` (from, to,
category, accountId); điều kiện nào có giá trị mới được xét, kết hợp AND, mốc ngày
tính bao gồm. `TransactionQuery::query` kiểm tra tài khoản lọc tồn tại, duyệt ledger
O(n) để lọc, rồi `std::sort` theo ngày, cùng ngày theo ID tăng: O(k log k) với k kết
quả. `FinanceManager::queryTransactions` cung cấp điểm gọi chung cho menu và xuất CSV.

**Kiểm thử.** `MinhHuyTests` có 16 nhóm: biên ngày/năm nhuận/định dạng, danh mục,
dấu tiền, đa hình, dữ liệu sai, ghi vào core (thu 5.000.000, chi 200.000 → 4.800.000,
undo đúng) và query (một ngày, cận mở, kết hợp, rỗng, đảo ngược, cùng ngày ID tăng,
sau undo). Kết quả: Windows 10, MSVC 19.36, `/W4` không warning, cả hai bộ kiểm thử vượt qua.
Chi tiết ở [biên bản Minh Huy](reviews/minh-huy.md).

**Hạn chế.** Danh mục cố định theo nhóm thu/chi. Khoảng ngày đảo ngược được yêu
cầu nhập lại ở menu. Hoàn tác chỉ áp dụng cho giao dịch thủ công trong phiên.

### Ngân sách, chi định kỳ và lưu trữ

Budget cộng khoản chi cùng tháng và danh mục trên mọi tài khoản. So sánh với
hạn mức cho biết còn hạn mức, đã đạt hay đã vượt. Scheduler lấy ngày gốc của
quy tắc và lùi tới cuối tháng nếu tháng ngắn hơn. Khóa ID quy tắc và kỳ tháng
trong giao dịch giúp lần mô phỏng sau khi mở lại bỏ qua các kỳ đã có.

FinanceStorage đọc CSV vào trạng thái tạm, kiểm tra số dòng, tham chiếu và quy
tắc nghiệp vụ rồi mới cập nhật ba module. Khi ghi, chương trình hoàn tất file
tạm trước khi đổi tên và giữ bản sao phục hồi. Xuất CSV dùng cùng bộ lọc như
danh sách giao dịch và bảo vệ file trạng thái khỏi ghi đè.

### Giao diện và kiểm chứng

Menu dùng chung bộ kiểm tra Date cho các trường ngày. Chương trình tự lưu sau
thay đổi, cho phép thử lại khi lưu lỗi và báo lỗi nếu hết đầu vào khi còn thay
đổi chưa lưu. ReportService tính thu và chi độc lập để một khoản bị tràn không
làm mất tổng hợp lệ của phía còn lại.

Khi nộp, điền MSSV và đối chiếu đóng góp cá nhân với lịch sử Git. Commit triển
khai chi định kỳ `2869fa3` được ghi dưới tài khoản `chanhhung24`. Nhóm cần bổ
sung minh chứng từ tài khoản của Bảo Long nếu có đóng góp chưa xuất hiện trong
lịch sử hiện tại. Các thành viên cần tự chạy kịch bản demo và giải thích phần
thiết kế mình phụ trách.
