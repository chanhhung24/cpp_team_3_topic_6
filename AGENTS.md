# Hướng dẫn cho agent — Student Finance

## Đọc trước và xác định phạm vi

1. `docs/requirements.vi.md`: yêu cầu giảng viên, giữ PDF làm nguồn.
2. `tasks/plan.md`, `tasks/todo.md`: phân công và trạng thái hiện tại.
3. `docs/interfaces.md`: hợp đồng chung phải giữ.
4. `tasks/members/README.md` và file đúng tên người gọi.
5. `README.md`: lệnh build và các target có thật.

Nhóm: Chánh Hưng, Minh Huy, Tuyết Minh, Bảo Long, Đăng Khoa, Văn Khánh.
**Theo yêu cầu người dùng, chỉ phần Chánh Hưng đã được triển khai.** Code đầy đủ
trước đây đã bị lược bỏ. Năm module khác là việc cần làm, không phải audit code đã
hoàn thành. Không tìm/khôi phục bản cũ để tự hoàn tất tất cả.

Chỉ thực hiện gói của người gọi. Chánh Hưng giữ nền tảng/tích hợp, không nhận làm
thay năm thành viên. Nếu không biết người/task và không suy ra từ yêu cầu, hỏi
phạm vi. Người dùng có thể thay đổi phân công; khi đó cập nhật tài liệu tương ứng.
Không dùng nhiều agent làm các gói khác khi chưa được yêu cầu rõ.

## Yêu cầu PDF và quy ước nhóm

PDF yêu cầu class (không struct), đóng gói/kế thừa/đa hình/trừu tượng, STL,
file stream, menu console kiểm tra đầu vào, Git cá nhân/PR. Dự án cuối phải đủ 7
chức năng Topic 2. Hiện chưa đạt đủ; không báo hoàn tất dự án chỉ vì test lõi pass.

Các quy định sau là lựa chọn nhóm: C++17, CMake, chỉ thư viện chuẩn, terminal,
Windows/macOS. Không tự thêm web, GUI, database, đăng nhập hoặc thư viện ngoài.

## Code và ownership

- Header `include/finance`, source `src`, test `tests`; namespace `finance`.
- Class PascalCase, hàm/biến camelCase, thuộc tính camelCase_, file theo class.
- Thuộc tính private; không thêm setter phá invariant. Kiểu tự định nghĩa class/
  enum class, không struct. Có destructor ảo cho interface đa hình.
- RAII/unique_ptr cho ownership; không new/delete thủ công hoặc biến toàn cục mutable.
- Thụt 4 dấu cách, ngoặc cùng dòng, pragma once; include trực tiếp; không
  using namespace std trong header; UTF-8. Định danh tiếng Anh, tài liệu/UI tiếng Việt.
- Không bits/stdc++.h, VLA, system(cls/pause), API hệ điều hành hoặc đường dẫn máy cá nhân.
- Model/nghiệp vụ không cin/cout; UI không sửa container. Không biến FinanceManager
  thành file chứa mọi class: BudgetService, Scheduler, Query và Storage là module riêng.
- Không sửa Transaction interface hay API manager để tự tiện giải quyết module.
  Đề xuất thay đổi cần Chánh Hưng chốt; thêm implementation của riêng module trong file riêng.
- Con trỏ query trả về không sở hữu, không giữ qua mutation/load/undo.

## Nghiệp vụ và file

- Money/Id từ Types.h, long long; tiền giao dịch/hạn mức dương, số dư được âm.
- Dùng checkedAdd khi cộng tiền/ID; không float/double lưu tiền.
- Ngày YYYY-MM-DD, năm 1900–9999; tháng YYYY-MM, kiểm tra năm nhuận.
- Danh mục thu Lương/Khác; chi Ăn uống/Đi lại/Nhà ở/Học tập/Giải trí/Khác.
- Ngân sách danh mục+tháng, mọi tài khoản, chỉ chi đã sinh; bằng ngưỡng là đạt.
- Filter AND, ngày gồm hai đầu mút, sort ngày rồi ID.
- Định kỳ tháng, clamp cuối tháng rồi tháng sau trở lại ngày gốc; khóa nguồn+kỳ.
- Scheduler tạo giao dịch nhưng ghi sổ qua recordRecurringBatch; không sửa trực tiếp
  manager hoặc sao chép thuật toán số dư/rollback.
- Load bản tạm, không thay memory khi lỗi; CSV escape đúng, file hỏng không ghi đè,
  lưu qua tmp/backup, báo lỗi và cho thử lại. Chi tiết trong storage-format.md.
- Không ghi dữ liệu cá nhân vào repo, không commit artifact/secret; chỉ chạy một
  tiến trình trên một state file. Không tự xóa backup chưa xác định.

## Phối hợp, test và Git

- Chỉ sửa file của mình; phần dùng chung qua Chánh Hưng. CMake đã có đăng ký source/
  test có điều kiện; configure lại sau khi tạo file, không thêm framework riêng.
- Không tạo placeholder production hoặc test luôn pass để làm xanh CI.
- Test dùng main riêng, kiểm tra tường minh (không assert để Release vẫn chạy).
- Chạy configure/build/CTest và test module của mình, ghi compiler/OS thật.
- Chỉ Chánh Hưng sửa test lõi; không xóa test khi thêm module. Test double trong
  FinanceCoreTests chỉ kiểm tra ledger, không tái sử dụng như giao dịch sản phẩm.
- Cập nhật đúng checklist và biên bản cá nhân; không gán công lao hoặc review hộ.
- Nhánh riêng, tài khoản thật, PR có review; không push/commit trực tiếp main,
  không force-push/reset hoặc bỏ thay đổi người khác.
- Không tự push/mở PR/gửi tin ra ngoài khi người gọi chưa cho phép.
- Không tự triển khai task khác sau khi xong phần mình. Bàn giao thay đổi, lệnh
  test/kết quả và dependency chưa có; không báo đã kiểm tra Windows khi chưa chạy.
