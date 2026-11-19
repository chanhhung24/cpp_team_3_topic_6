# Kế hoạch Topic 2 — chỉ giữ phần Chánh Hưng đã triển khai

Nguồn: [PDF](../Course_Project_10Topics.pdf), [bản dịch](../docs/requirements.vi.md).
Đọc thêm [hợp đồng module](../docs/interfaces.md), [checklist](todo.md),
[hồ sơ theo tên](members/README.md), [quy tắc agent](../AGENTS.md).

## 1. Trạng thái và phạm vi

Theo yêu cầu mới của Chánh Hưng, bản đầy đủ đã được lược bỏ. **Chỉ nền tảng chung
và phần Chánh Hưng có implementation**: Types, Account, FinanceManager, Transaction
interface, CMake/CI, demo tài khoản và test lõi. Năm phần còn lại cần xây từ đầu;
không lưu code cũ làm đáp án, không chỉ giao các thành viên audit code đã hoàn thành.

Nhóm 6 người đã học OOP/STL: Chánh Hưng (người yêu cầu), Minh Huy, Tuyết Minh,
Bảo Long, Đăng Khoa, Văn Khánh. Sản phẩm cuối là terminal C++17, CMake, thư viện
chuẩn, Windows/macOS. Không web/GUI/database/đăng nhập; đáp ứng đủ 7 yêu cầu Topic 2.
PDF nói nhóm hai người được giữ nguyên trong bản dịch; quy trình cá nhân áp dụng cả 6.

## 2. Phân công và hợp đồng

| Người | Việc thực hiện | Hiện trạng | Hồ sơ |
|---|---|---|---|
| Chánh Hưng | Build/CI, Account, ghi sổ/số dư/ownership/undo, hợp đồng, tích hợp | Phần lõi đã có; tích hợp/Git người thật chưa xong | [chanh-hung](members/chanh-hung.md) |
| Minh Huy | Date, mô hình giao dịch thực, danh mục, tìm/lọc | Chưa triển khai | [minh-huy](members/minh-huy.md) |
| Tuyết Minh | Budget/BudgetService, tổng chi và ngưỡng | Chưa triển khai | [tuyet-minh](members/tuyet-minh.md) |
| Bảo Long | RecurringExpense/Rule/Scheduler, đến hạn/chống trùng | Chưa triển khai | [bao-long](members/bao-long.md) |
| Đăng Khoa | FinanceStorage, full-state CSV/export/phục hồi | Chưa triển khai | [dang-khoa](members/dang-khoa.md) |
| Văn Khánh | InputHelper/ConsoleApp/ReportService, menu/ASCII/demo | Chưa triển khai | [van-khanh](members/van-khanh.md) |

Mỗi người viết code, test, phần báo cáo và tự bảo vệ module. File implementation
và test của các thành viên không có stub. Chánh Hưng không làm thay; phần sẵn có
có AI hỗ trợ không tự trở thành minh chứng đóng góp Git cá nhân.

### Quy tắc kỹ thuật đã chốt

- Kiểu tự định nghĩa class/enum class, thuộc tính private, interface có destructor
  ảo; đa hình qua Transaction. Dữ liệu thật do TransactionRecord/Income/Expense và
  RecurringExpense các thành viên xây theo hợp đồng, không dùng test double.
- Money/Id long long, VND nguyên, giao dịch/hạn mức dương, checkedAdd chống tràn;
  số dư được âm. Không lưu số dư biến đổi bên cạnh lịch sử.
- Date YYYY-MM-DD, 1900–9999/năm nhuận; tháng YYYY-MM.
- Thu: Lương/Khác; chi: Ăn uống/Đi lại/Nhà ở/Học tập/Giải trí/Khác.
- Budget theo danh mục+tháng, mọi account, gồm chi định kỳ đã sinh; bằng ngưỡng
  là đạt, lớn hơn là vượt. BudgetService sở hữu budget, không nhét vào manager.
- Filter AND, gồm hai mốc ngày, sort ngày/ID; Query là module của Minh Huy.
- Định kỳ tháng, clamp ngày cuối tháng rồi trở về ngày gốc; nguồn+kỳ không trùng
  sau lưu/tải. Rule chưa sinh không trừ tiền. Scheduler gọi recordRecurringBatch
  để ghi sổ toàn vẹn; core không thực hiện lịch/chống trùng thay Bảo Long.
- CSV version 1, escape phẩy/quote, UTF-8 một dòng; load tạm rồi thay cả trạng thái,
  lỗi không mất dữ liệu; save tmp/backup, lỗi có retry.
- Menu và biểu đồ 12 tháng có # fallback; dữ liệu rỗng và EOF được xử lý.

### Tránh xung đột và phụ thuộc

CMake đã đăng ký có điều kiện các source/test trong hợp đồng. Configure lại khi
thêm file. Core test luôn có; test của người khác chỉ xuất hiện sau khi viết thật.
Cả nhóm dùng tên file/chữ ký trong interfaces.md; thay API phải phối hợp Chánh Hưng.

Minh Huy giao Date trước rồi models/query để Budget/Rule sớm có kiểu dùng chung.
Tuyết Minh và Bảo Long viết file riêng, không sửa FinanceManager. Đăng Khoa làm CSV
parser/fixture thiết kế trước, tích hợp sau khi có model/budget/rule. Văn Khánh làm
input/report thiết kế trước, ghép menu sau khi API thật đã có. Không tự làm dependency
của người khác chỉ để module mình chạy sớm; ghi rõ việc còn chờ.

Review vòng: Chánh Hưng → Minh Huy → Tuyết Minh → Bảo Long → Đăng Khoa → Văn Khánh
→ Chánh Hưng (người bên trái review PR người bên phải).

## 3. Lịch 3–4 tuần

Lịch này áp dụng cho trạng thái **đã lược về lõi**, không dùng ước lượng 1–2 tuần
của bản gần hoàn thành cũ. Thời gian bao gồm tự hiểu code, review và bảo vệ.

| Mốc | Công việc | Nghiệm thu |
|---|---|---|
| Tuần 1 | Mọi người tự build lõi; Minh Huy giao Date/models; các bạn khác thiết kế module/input/parser | Header khớp hợp đồng, nhập thu/chi thật qua core chạy được sau MH2 |
| Tuần 2 | Query/Budget/Rule/Scheduler; storage bắt đầu restore; report bắt đầu lấy dữ liệu thật | Đủ nghiệp vụ trên test, round trip đầu tiên |
| Tuần 3 | Hoàn tất CSV/menu/ASCII, tích hợp Windows/macOS, sửa lỗi và báo cáo | Đủ 7 yêu cầu, test cũ/mới pass, có minh chứng OS/PR |
| Tuần 4 nếu có | Dự phòng, máy sạch, slide/diễn tập và bảo vệ | Đóng băng chức năng trước hạn 2 ngày |

Nếu chỉ có 3 tuần, gộp diễn tập cuối tuần 3; không thêm tính năng ngoài đề.
Mỗi task nhỏ và tiêu chí nằm trong hồ sơ cá nhân; không chờ cuối kỳ mới ghép.

## 4. Kiểm thử, Git và điều kiện nộp

- Chánh Hưng: finance_core_tests dùng test double cho ledger. Năm executable test
  còn lại do đúng người viết; chưa có file thì chưa có test, không coi là pass.
- Date biên/năm nhuận, lớp giao dịch thực/đa hình, filter AND/biên ngày; ngân sách
  nhiều tháng/account/định kỳ; scheduler clamp/không trùng sau load/rollback.
- CSV quoting/CRLF, ID/reference sai, file thiếu/hỏng/lỗi ghi/backup; input sai/EOF,
  chart rỗng và scale lớn; luồng cuối lưu/mở lại/dùng tiếp.
- Build sạch warning với -Wall -Wextra -Wpedantic hoặc /W4. Test cả Windows/macOS;
  có CI mẫu nhưng chưa có kết quả Windows xác nhận tại local.
- GitHub, tài khoản cá nhân, branch riêng, PR/review, merge thường; main được bảo vệ.
  Không tự push/mở PR ngoài yêu cầu, không bịa commit/review. Cần đưa baseline local
  qua PR lên nhánh chung để các bạn pull được.

| Rubric | Trọng số | Bằng chứng cuối cần có |
|---|---:|---|
| Chạy/ổn định | 25% | Build/edge case/OS/file failure |
| Nghiệp vụ | 25% | Đủ 7 chức năng, không phải demo tài khoản đơn lẻ |
| OOP/chất lượng | 25% | Class, private, abstract/virtual, ownership/modularity |
| Git/cộng tác | 15% | Code/commit/PR/review của cả 6 |
| Báo cáo/demo | 10% | Nội dung thực tế, demo trôi chảy, từng người giải thích code |

Các mẫu report/slide hiện chỉ là khung; mỗi người phải bổ sung dựa trên code mình.
Không dùng kết quả 8 nhóm test của bản cũ làm bằng chứng cho các module đã bị bỏ.
