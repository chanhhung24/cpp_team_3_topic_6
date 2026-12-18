# Nội dung trình bày dự án

Thời lượng dự kiến 8–10 phút, gồm khoảng 4 phút demo. Văn Khánh điều phối demo.

| Slide | Người | Nội dung |
|---|---|---|
| 1 | Chánh Hưng | Bài toán, phạm vi terminal/C++17, thành viên |
| 2 | Chánh Hưng | Tài khoản, ownership, số dư và tích hợp |
| 3 | Minh Huy | Giao dịch đa hình, Date, tìm/lọc |
| 4 | Tuyết Minh | Ngân sách theo danh mục/tháng và ngưỡng |
| 5 | Bảo Long | Lịch định kỳ, cuối tháng, chống trùng |
| 6 | Đăng Khoa | CSV, load tạm, xử lý lỗi và backup |
| 7 | Văn Khánh | Menu, biểu đồ và demo |
| 8 | Cả nhóm | Test/CI, Git/PR, hạn chế và hướng phát triển |

## Nội dung từng slide

1. **Student Finance.** Ứng dụng terminal C++17 theo dõi tài chính cá nhân của sinh
   viên. Nhóm gồm Chánh Hưng, Minh Huy, Tuyết Minh, Bảo Long, Đăng Khoa và Văn Khánh.
2. **Tài khoản và sổ giao dịch.** Mỗi tài khoản có số dư riêng. `FinanceManager`
   sở hữu các giao dịch qua `unique_ptr` và dùng `stack` để hoàn tác trong phiên.
3. **Giao dịch và tìm kiếm.** `Income`, `Expense` và `RecurringExpense` dùng
   chung giao diện `Transaction`. Bộ lọc kết hợp ngày, danh mục và tài khoản.
4. **Ngân sách.** Hạn mức áp dụng cho một danh mục trong một tháng. Khi chi
   200.000 VND với hạn mức 100.000 VND, ứng dụng cảnh báo vượt 100.000 VND.
5. **Chi định kỳ.** Tiền nhà bắt đầu ngày 31/01 sẽ đến hạn ngày 28/02 trong năm
   2026. Mỗi quy tắc chỉ sinh một giao dịch cho mỗi tháng, kể cả khi mở lại sổ.
6. **Lưu và xuất CSV.** File trạng thái chứa toàn bộ sổ, ngân sách và quy tắc.
   File xuất chứa giao dịch khớp bộ lọc. Bộ đọc kiểm tra dữ liệu trước khi nạp.
7. **Demo.** Chạy kịch bản bên dưới và dùng biểu đồ 12 tháng để đối chiếu
   tiền chi. Mở lại file trạng thái rồi kiểm tra số dư và mô phỏng lần hai.
8. **Kiểm thử và giới hạn.** Bảy bộ kiểm thử đã qua trên macOS. Trình chiếu lịch
   sử PR và giải thích hai giới hạn của chương trình: danh mục cố định và hoàn
   tác giao dịch thủ công trong phiên hiện tại.

## Kịch bản demo trên một sổ mới

Sau khi biên dịch theo README, mở `./build/student_finance --data build/demo-state.csv --ascii`.
Trên Windows, chạy `.\build\student_finance.exe` với cùng tùy chọn. Dùng tên
file CSV chưa tồn tại để kết quả bắt đầu từ số dư 0.

| Bước | Thao tác | Kết quả cần chỉ ra |
|---|---|---|
| 1 | Mục 2 tạo Tiền mặt, Ngân hàng và Ví, mỗi tài khoản số dư 0 | Mục 1 hiển thị 3 tài khoản |
| 2 | Mục 3 ghi thu 5.000.000 VND ở tài khoản Tiền mặt ngày 2026-01-02, danh mục Lương | Số dư 5.000.000 VND |
| 3 | Mục 6 đặt ngân sách Ăn uống 100.000 VND tháng 2026-01. Mục 4 ghi chi 200.000 ngày 2026-01-03 | Cảnh báo vượt 100.000 VND |
| 4 | Mục 8 tạo tiền nhà 1.000.000 VND/tháng từ 2026-01-31. Mục 9 mô phỏng đến 2026-02-28 | Sinh hai giao dịch ngày 31/01 và 28/02 |
| 5 | Mục 5 lọc tháng 1, danh mục Ăn uống và tài khoản Tiền mặt. Mục 10 xem năm 2026 | Một giao dịch khớp. Chi tháng 1 là 1.200.000 VND, tháng 2 là 1.000.000 VND |
| 6 | Mục 11 dùng cùng bộ lọc, xuất sang `build/demo-export.csv` | CSV gồm dòng tiêu đề và một khoản ăn uống |
| 7 | Thoát rồi mở lại cùng file trạng thái. Xem mục 1 và mô phỏng lại cùng ngày | Số dư 2.800.000 VND và số khoản phát sinh bằng 0 |

Kịch bản đã được chạy tự động qua `ConsoleAppTests`. Khi diễn tập, mỗi người
giải thích một phần mình và một module phối hợp. Ghi kết quả đo thời lượng và
xác nhận cách hiển thị trên máy dùng để trình bày.
