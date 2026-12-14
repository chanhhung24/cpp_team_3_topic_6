# Hướng dẫn đóng góp

Tài liệu dành cho các thành viên phát triển dự án Student Finance. Trước khi làm,
đọc [yêu cầu](docs/requirements.vi.md), [kế hoạch](tasks/plan.md),
[hợp đồng module](docs/interfaces.md) và [phân công cá nhân](tasks/members/README.md).

## Công nghệ và tổ chức mã nguồn

- C++17, trình biên dịch GCC/Clang, thư viện chuẩn; ứng dụng terminal, hỗ trợ Windows và macOS.
- Header tại `include/finance`, source tại `src`, kiểm thử tại `tests`.
- Namespace `finance`; class PascalCase, hàm/biến camelCase, thuộc tính camelCase_.
- File theo tên class, UTF-8, thụt 4 dấu cách, ngoặc mở cùng dòng, `#pragma once`.
- Định danh tiếng Anh; tài liệu, thông báo giao diện bằng tiếng Việt.
- Include trực tiếp các header sử dụng; không `using namespace std` trong header.
- Không dùng `bits/stdc++.h`, VLA, `system("cls")`, `system("pause")` hay đường dẫn
  tuyệt đối của máy cá nhân. Không thêm thư viện ngoài khi chưa thống nhất nhóm.

## Thiết kế và quyền sở hữu

- Theo yêu cầu PDF: dùng class, không struct; thể hiện đóng gói, trừu tượng, kế thừa
  và đa hình trong nghiệp vụ thực tế. Thuộc tính private, API bảo vệ tính hợp lệ.
- Interface đa hình có destructor ảo. Dùng RAII/unique_ptr; con trỏ thô chỉ tham
  chiếu không sở hữu; không quản lý đối tượng bằng new/delete thủ công.
- FinanceManager giữ tài khoản, ledger và ownership; Query, BudgetService,
  Scheduler, Storage và giao diện là module riêng.
- Model/nghiệp vụ không đọc cin hoặc in cout. Giao diện không sửa container trực tiếp.
- Giữ chữ ký trong hợp đồng module. Thay đổi API chung cần Chánh Hưng và người
  sử dụng API thống nhất, cập nhật caller, test và tài liệu trong cùng PR.
- Con trỏ kết quả query không được giữ qua mutation, load hoặc undo.

## Quy tắc nghiệp vụ

- Money/Id là long long từ Types.h; VND nguyên, cộng bằng checkedAdd để chống tràn.
- Giao dịch/hạn mức dương; số dư có thể âm. Số dư tính từ ban đầu và lịch sử.
- Ngày YYYY-MM-DD, năm 1900–9999, đúng năm nhuận; tháng YYYY-MM.
- Danh mục thu: Lương/Khác; chi: Ăn uống/Đi lại/Nhà ở/Học tập/Giải trí/Khác.
- Ngân sách danh mục+tháng, mọi tài khoản, chỉ tính chi đã phát sinh. Bằng ngưỡng
  là đạt, lớn hơn là vượt. Filter AND, gồm hai mốc ngày, sort ngày rồi ID.
- Định kỳ hằng tháng, clamp cuối tháng và trở về ngày gốc ở tháng sau; khóa nguồn+kỳ.
  Scheduler dùng recordRecurringBatch; không cập nhật số dư riêng bên ngoài core.
- CSV và xử lý lỗi theo [định dạng lưu trữ](docs/storage-format.md). Load vào bản
  tạm; lỗi không làm mất dữ liệu. Giữ backup và thông báo rõ khi lưu thất bại.

## Kiểm thử và Git

```sh
bash scripts/build.sh
```

Windows PowerShell: `./scripts/build.ps1`. Hoặc biên dịch từng executable bằng
lệnh trực tiếp trong README. Script là tiện ích tùy chọn, không phải kiến thức
môn học bắt buộc.

- Mỗi module có file test riêng với main, kiểm tra tường minh và mã thoát thất bại;
  không dùng assert để Release vẫn kiểm tra. Chạy cả test core và module liên quan.
- Khi thêm file source/test, chạy lại script hoặc bổ sung source vào lệnh compiler.
  Mỗi executable chỉ chứa một file có main; không ghép nhiều file test thành một.
- Mục tiêu build sạch warning với -Wall/-Wextra/-Wpedantic hoặc /W4.
- Làm đúng phần phân công; phối hợp trước khi sửa file dùng chung. Mỗi người cập
  nhật checklist, biên bản kiểm thử và nội dung báo cáo của mình.
- Mỗi người dùng tài khoản riêng, nhánh riêng; commit phản ánh công việc thực tế.
  Mọi thay đổi vào main qua PR có review, ưu tiên merge thường để giữ lịch sử.
- Không push trực tiếp main, force-push nhánh chung hoặc bỏ thay đổi của người khác.
- Không commit build artifact, cấu hình IDE, dữ liệu cá nhân hoặc secret.
- PR mô tả thay đổi, cách kiểm tra, kết quả, nền tảng và vấn đề còn lại. Chỉ ghi
  kết quả Windows/macOS, review và demo sau khi đã thực hiện.
