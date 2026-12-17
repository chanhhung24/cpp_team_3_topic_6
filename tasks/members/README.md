# Phân công và hướng dẫn nhận việc

Nền tảng chung hiện có Account, Transaction interface và FinanceManager. Các thành
viên phát triển module theo hợp đồng, bổ sung kiểm thử và tích hợp qua PR.

| Người | Phần việc | Tài liệu nhiệm vụ | Nhánh đề xuất |
|---|---|---|---|
| Chánh Hưng | Core, tài khoản, ownership, undo, tích hợp | [chanh-hung.md](chanh-hung.md) | feature/chanh-hung-integration |
| Minh Huy | Date, giao dịch thực, danh mục, query | [minh-huy.md](minh-huy.md) | feature/minh-huy-transactions |
| Tuyết Minh | Budget và BudgetService | [tuyet-minh.md](tuyet-minh.md) | feature/tuyet-minh-budgets |
| Bảo Long | RecurringExpense, Rule, Scheduler | [bao-long.md](bao-long.md) | feature/bao-long-recurring |
| Đăng Khoa | CSV, persistence/export, phục hồi | [dang-khoa.md](dang-khoa.md) | feature/dang-khoa-storage |
| Văn Khánh | Input, menu, report/chart, demo | [van-khanh.md](van-khanh.md) | feature/van-khanh-console |

## Quy trình bắt đầu

1. Lấy nhánh main mới nhất; đọc CONTRIBUTING.md, yêu cầu, kế hoạch, hợp đồng module
   và file nhiệm vụ theo tên.
2. Build/chạy finance_accounts_demo và test core để hiểu API hiện có. Phân biệt
   test double trong kiểm thử với model giao dịch cần triển khai.
3. Tạo nhánh cá nhân từ main. Giữ thay đổi đang làm của mình và người khác; không
   reset hoặc force-push nhánh chung.
4. Làm từng task nhỏ, viết kiểm thử và cập nhật checklist. Tuân thủ phạm vi file
   được phân công; thay đổi API dùng chung cần phối hợp Chánh Hưng.
5. Minh Huy giao Date trước, sau đó models/query. Các module khác có thể chuẩn bị
   thiết kế và ca kiểm tra độc lập, tích hợp khi dependency đã có implementation.
6. Thêm source/header theo hợp đồng rồi chạy lại lệnh biên dịch. Mở PR sớm,
   mô tả kết quả và các phần còn chờ; không chờ cuối kỳ mới tích hợp.

## Test riêng

| Người | File test | Executable test |
|---|---|---|
| Chánh Hưng | tests/FinanceCoreTests.cpp (đã có) | FinanceCoreTests |
| Minh Huy | tests/MinhHuyTests.cpp | MinhHuyTests |
| Tuyết Minh | tests/TuyetMinhTests.cpp | TuyetMinhTests |
| Bảo Long | tests/BaoLongTests.cpp | BaoLongTests |
| Đăng Khoa | tests/DangKhoaTests.cpp | DangKhoaTests |
| Văn Khánh | tests/VanKhanhTests.cpp | VanKhanhTests |

Mỗi file có main riêng, kiểm tra tường minh, trả khác 0 nếu thất bại; không dùng
assert để bản biên dịch tối ưu vẫn kiểm tra. Test lấy source từ `src/` trừ main.
Fixture dùng đường dẫn tương đối tính từ thư mục gốc repo, không dùng macro từ
công cụ build. Biên dịch mỗi test thành executable riêng, không ghép các main.

```sh
bash scripts/build.sh
```

Windows PowerShell: `./scripts/build.ps1`. README có lệnh compiler đầy đủ nếu muốn
biên dịch bằng tay. Chạy test core và test module trước bàn giao; dependency chưa
đủ cần ghi rõ. Thay header core hoặc quy ước biên dịch thì phối hợp Chánh Hưng.

## Bàn giao và review

Mỗi người tạo docs/reviews/<ten-khong-dau>.md sau khi kiểm tra: người phụ trách,
nhánh/task, API/file thay đổi, ca kiểm thử và kỳ vọng tính tay, lệnh/kết quả,
compiler/OS, dependency còn chờ và PR. Cập nhật checklist cùng phần báo cáo cá nhân.

Review vòng: Chánh Hưng → Minh Huy → Tuyết Minh → Bảo Long → Đăng Khoa → Văn Khánh
→ Chánh Hưng. Người bên trái review PR của người bên phải. Chỉ ghi review, CI,
Windows/macOS và demo đã hoàn thành sau khi có kết quả thực tế.
