# Báo cáo dự án giữa kỳ — Topic 2

## Thông tin nhóm

**Chánh Hưng, Minh Huy, Tuyết Minh, Bảo Long, Đăng Khoa, Văn Khánh**.
MSSV: bổ sung trước khi nộp. Nguồn yêu cầu: [bản dịch](requirements.vi.md) và PDF gốc.
Phân công chi tiết: [kế hoạch](../tasks/plan.md), [nhiệm vụ cá nhân](../tasks/members/README.md).

## Mục tiêu

Xây dựng ứng dụng terminal giúp theo dõi thu/chi, số dư nhiều tài khoản, hạn mức
ngân sách và khoản chi định kỳ. Có tìm/lọc, biểu đồ ASCII và lưu/tải CSV; thể hiện
kiến thức OOP, STL, quản lý tài nguyên và file stream trong C++17.

## Tiến độ và kết quả hiện có

Đã có Types, Account, Transaction interface, FinanceManager, biên dịch trực tiếp/CI, demo tài
khoản và kiểm thử lõi. Các module giao dịch cụ thể, ngân sách, định kỳ, persistence
và giao diện đang chờ hoàn thiện theo kế hoạch. Chưa nghiệm thu đủ bảy yêu cầu.

Phần lõi đã build Debug trên macOS, executable FinanceCoreTests với bảy nhóm kiểm thử.
Chi tiết ở [biên bản kiểm thử lõi](reviews/chanh-hung.md). Các thành viên bổ sung
kết quả module sau khi triển khai và kiểm tra thực tế.

## Phần cần hoàn thiện của từng thành viên

| Người | Nội dung | Minh chứng |
|---|---|---|
| Chánh Hưng | Ownership, số dư, undo, tích hợp và Git | Test core, PR và sơ đồ cuối |
| Minh Huy | OOP giao dịch, ngày, danh mục, query | Test lớp thực/ngày/filter |
| Tuyết Minh | Ngân sách và ngưỡng | Bảng tính nhiều tháng/account |
| Bảo Long | Định kỳ và chống trùng | Cuối tháng, load rồi chạy lại |
| Đăng Khoa | CSV, lưu/tải và bảo toàn dữ liệu | Round trip, file lỗi, phục hồi |
| Văn Khánh | Menu, biểu đồ, trải nghiệm và demo | Input/EOF/chart/test xuyên suốt |

Mỗi phần trình bày bài toán, thiết kế, API/thuật toán, kết quả kiểm thử, hạn chế và
PR liên quan. Trước khi nộp cần cập nhật sơ đồ lớp, ma trận bảy yêu cầu, kết quả
Windows/macOS, ảnh demo và phần đánh giá cuối dựa trên sản phẩm thực tế.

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
quả. Query là module riêng, không thêm vào `FinanceManager`.

**Kiểm thử.** `MinhHuyTests` có 16 nhóm: biên ngày/năm nhuận/định dạng, danh mục,
dấu tiền, đa hình, dữ liệu sai, ghi vào core (thu 5.000.000, chi 200.000 → 4.800.000,
undo đúng) và query (một ngày, cận mở, kết hợp, rỗng, đảo ngược, cùng ngày ID tăng,
sau undo). Kết quả: Windows 10, MSVC 19.36, `/W4` không warning, cả hai bộ kiểm thử vượt qua.
Chi tiết ở [biên bản Minh Huy](reviews/minh-huy.md).

**Hạn chế.** Chưa kiểm tra trên macOS; chưa có PR/CI cho nhánh. Danh mục cố định trong
code, chưa cho người dùng thêm. Khoảng ngày đảo ngược bị từ chối thay vì trả rỗng, và
mô tả bắt buộc có nội dung; hai quyết định này cần nhóm xác nhận. Trước khi nộp cần cập nhật sơ đồ lớp, ma trận bảy yêu cầu, kết quả
