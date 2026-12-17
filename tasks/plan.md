# Kế hoạch thực hiện Topic 2

Nguồn: [PDF](../Course_Project_10Topics.pdf), [bản dịch](../docs/requirements.vi.md).
Đọc thêm [hợp đồng module](../docs/interfaces.md), [checklist](todo.md),
[hồ sơ theo tên](members/README.md), [hướng dẫn đóng góp](../CONTRIBUTING.md).

## 1. Trạng thái và phạm vi

Hiện đã có nền tảng chung: Types, Account, FinanceManager, Transaction interface,
biên dịch trực tiếp/CI, demo tài khoản và test lõi. Các module giao dịch cụ thể, ngân sách, lịch
định kỳ, persistence và giao diện được triển khai tiếp theo theo phân công.

Nhóm 6 người đã học OOP/STL: Chánh Hưng (điều phối), Minh Huy, Tuyết Minh,
Bảo Long, Đăng Khoa, Văn Khánh. Sản phẩm cuối là terminal C++17, thư viện
chuẩn, Windows/macOS. Không web/GUI/database/đăng nhập; đáp ứng đủ 7 yêu cầu Topic 2.
PDF nói nhóm hai người được giữ nguyên trong bản dịch; quy trình cá nhân áp dụng cả 6.

## 2. Phân công và hợp đồng

| Người | Việc thực hiện | Hiện trạng | Hồ sơ |
|---|---|---|---|
| Chánh Hưng | Build/CI, Account, ghi sổ/số dư/ownership/undo, hợp đồng, tích hợp | Phần lõi đã có; tiếp tục tích hợp và review | [chanh-hung](members/chanh-hung.md) |
| Minh Huy | Date, mô hình giao dịch thực, danh mục, tìm/lọc | Đã có code/test, chờ PR và review | [minh-huy](members/minh-huy.md) |
| Tuyết Minh | Budget/BudgetService, tổng chi và ngưỡng | Chưa triển khai | [tuyet-minh](members/tuyet-minh.md) |
| Bảo Long | RecurringExpense/Rule/Scheduler, đến hạn/chống trùng | Chưa triển khai | [bao-long](members/bao-long.md) |
| Đăng Khoa | FinanceStorage, full-state CSV/export/phục hồi | Chưa triển khai | [dang-khoa](members/dang-khoa.md) |
| Văn Khánh | InputHelper/ConsoleApp/ReportService, menu/ASCII/demo | Chưa triển khai | [van-khanh](members/van-khanh.md) |

Mỗi người phụ trách code, kiểm thử, phần báo cáo và giải thích module của mình.
Chánh Hưng điều phối giao diện chung và tích hợp. Các module được nghiệm thu bằng
implementation thực, kiểm thử và review theo tiêu chí đã thống nhất.

### Quy tắc kỹ thuật đã chốt

- Kiểu tự định nghĩa class/enum class, thuộc tính private, interface có destructor
  ảo; đa hình qua Transaction. Dữ liệu thật do TransactionRecord/Income/Expense và
  RecurringExpense các thành viên xây theo hợp đồng, không dùng test double.
- Money/Id long long, VND nguyên, giao dịch/hạn mức dương, checkedAdd chống tràn;
  số dư được âm. Không lưu số dư biến đổi bên cạnh lịch sử.
- Date YYYY-MM-DD, 1900–9999/năm nhuận; tháng YYYY-MM.
- Thu: Lương/Khác; chi: Ăn uống/Đi lại/Nhà ở/Học tập/Giải trí/Khác.
- Budget theo danh mục+tháng, mọi account, gồm chi định kỳ đã sinh; bằng ngưỡng
  là đạt, lớn hơn là vượt. BudgetService sở hữu budget, không đưa vào manager.
- Filter AND, gồm hai mốc ngày, sort ngày/ID; Query là module của Minh Huy.
- Định kỳ tháng, clamp ngày cuối tháng rồi trở về ngày gốc; nguồn+kỳ không trùng
  sau lưu/tải. Rule chưa sinh không trừ tiền. Scheduler gọi recordRecurringBatch
  để ghi sổ toàn vẹn; core không thực hiện lịch/chống trùng thay Bảo Long.
- CSV version 1, escape phẩy/quote, UTF-8 một dòng; load tạm rồi thay cả trạng thái,
  lỗi không mất dữ liệu; save tmp/backup, lỗi có retry.
- Menu và biểu đồ 12 tháng có # fallback; dữ liệu rỗng và EOF được xử lý.

### Tránh xung đột và phụ thuộc

Biên dịch trực tiếp bằng compiler C++17; script tùy chọn trong `scripts/` biên dịch
source và từng test riêng. Test core luôn có; test module chỉ chạy sau khi thành
viên tạo file thật. Cả nhóm dùng chữ ký trong interfaces.md; thay API cần phối hợp
Chánh Hưng.

Minh Huy giao Date trước rồi models/query để Budget/Rule sớm có kiểu dùng chung.
Tuyết Minh và Bảo Long viết file riêng, không sửa FinanceManager. Đăng Khoa làm CSV
parser/fixture thiết kế trước, tích hợp sau khi có model/budget/rule. Văn Khánh làm
input/report thiết kế trước, ghép menu sau khi API thật đã có. Không tự làm dependency
của người khác chỉ để module mình chạy sớm; ghi rõ việc còn chờ.

Review vòng: Chánh Hưng → Minh Huy → Tuyết Minh → Bảo Long → Đăng Khoa → Văn Khánh
→ Chánh Hưng (người bên trái review PR người bên phải).

## 3. Lịch 3–4 tuần

Thời gian dự kiến 3–4 tuần, bao gồm đọc hiểu nền tảng chung, phát triển module,
review, tích hợp, kiểm thử và chuẩn bị bảo vệ.

| Mốc | Công việc | Nghiệm thu |
|---|---|---|
| Tuần 1 | Mọi người tự build lõi; Minh Huy giao Date/models; các bạn khác thiết kế module/input/parser | Header khớp hợp đồng, nhập thu/chi thật qua core chạy được sau MH2 |
| Tuần 2 | Query/Budget/Rule/Scheduler; storage bắt đầu restore; report bắt đầu lấy dữ liệu thật | Đủ nghiệp vụ trên test, round trip đầu tiên |
| Tuần 3 | Hoàn tất CSV/menu/ASCII, tích hợp Windows/macOS, sửa lỗi và báo cáo | Đủ 7 yêu cầu, test cũ/mới pass, có minh chứng OS/PR |
| Tuần 4 nếu có | Dự phòng, máy sạch, slide/diễn tập và bảo vệ | Đóng băng chức năng trước hạn 2 ngày |

Nếu chỉ có 3 tuần, gộp diễn tập cuối tuần 3; không thêm tính năng ngoài đề.
Mỗi task nhỏ và tiêu chí nằm trong hồ sơ cá nhân; không chờ cuối kỳ mới ghép.

## 4. Kiểm thử, Git và điều kiện nộp

- Chánh Hưng: FinanceCoreTests dùng test double cho ledger. Năm executable test
  còn lại do đúng người viết; chưa có file thì chưa có test, không coi là pass.
- Date biên/năm nhuận, lớp giao dịch thực/đa hình, filter AND/biên ngày; ngân sách
  nhiều tháng/account/định kỳ; scheduler clamp/không trùng sau load/rollback.
- CSV quoting/CRLF, ID/reference sai, file thiếu/hỏng/lỗi ghi/backup; input sai/EOF,
  chart rỗng và scale lớn; luồng cuối lưu/mở lại/dùng tiếp.
- Build sạch warning với -Wall -Wextra -Wpedantic hoặc /W4. Test cả Windows/macOS;
  CI phần lõi đã chạy trên Windows/macOS/Linux; kiểm tra terminal trên máy demo
  được thực hiện khi tích hợp giao diện.
- GitHub, tài khoản cá nhân, branch riêng, PR/review, merge thường; thiết lập bảo vệ main.
  Commit, PR và review phải phản ánh công việc thực tế. Lấy nhánh main mới nhất
  trước khi tạo nhánh chức năng; tích hợp qua PR, không push trực tiếp main.

| Rubric | Trọng số | Bằng chứng cuối cần có |
|---|---:|---|
| Chạy/ổn định | 25% | Build/edge case/OS/file failure |
| Nghiệp vụ | 25% | Đủ 7 chức năng, không phải demo tài khoản đơn lẻ |
| OOP/chất lượng | 25% | Class, private, abstract/virtual, ownership/modularity |
| Git/cộng tác | 15% | Code/commit/PR/review của cả 6 |
| Báo cáo/demo | 10% | Nội dung thực tế, demo trôi chảy, từng người giải thích code |

Report/slide hiện là khung nội dung; mỗi người bổ sung dựa trên module và kết quả
kiểm tra của mình. Test lõi không thay cho nghiệm thu các chức năng còn thiếu.
