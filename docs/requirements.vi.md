# Bản dịch yêu cầu — Dự án môn học và Topic 2

**Nguồn:** `Course_Project_10Topics.pdf` trong thư mục gốc.

**Phạm vi:** trang 1–3 (yêu cầu chung và tiêu chí tổng quát), phần Topic 2 ở trang 4,
và bảng đánh giá chi tiết ở trang 11–12. Không dịch 9 chủ đề khác.
Tên kiểu/lớp/hàm C++ được giữ nguyên để tiện đối chiếu.

> Tài liệu này là bản dịch. Thiết kế, lịch thực hiện và quy ước riêng của nhóm nằm
> trong `tasks/plan.md` và `CONTRIBUTING.md`, không phải yêu cầu bổ sung của giảng viên.

## Dự án môn học — 10 chủ đề OOP chi tiết (20% tổng điểm)

### Nền tảng kỹ thuật và tiêu chuẩn dự án — trang 1

Cả 10 chủ đề được thiết kế với độ khó cân bằng, hướng đến chất lượng sản phẩm thực tế.
Mỗi dự án mô phỏng một hệ thống nghiệp vụ hoặc tương tác ngoài đời và yêu cầu
kiến trúc lập trình hướng đối tượng (OOP) vững chắc.

| Lĩnh vực | Yêu cầu kỹ thuật bắt buộc cho tất cả chủ đề |
|---|---|
| Kiến trúc hướng đối tượng | Chỉ sử dụng hệ thống phân cấp `class` (không dùng `struct`). Áp dụng đầy đủ đóng gói, kế thừa, đa hình và trừu tượng. |
| Cấu trúc dữ liệu và STL | Sử dụng hiệu quả thư viện chuẩn C++: `std::vector`, `std::map`, `std::string`, `std::stack`, `std::algorithm`. |
| Lưu trữ bằng file | Lưu và tải trạng thái hệ thống từ file bằng `std::ifstream`, `std::ofstream`, định dạng CSV/văn bản. |
| Trải nghiệm người dùng và CLI | Giao diện console tương tác, trình bày có định dạng, điều hướng bằng menu, kiểm tra đầu vào và phản hồi trạng thái rõ ràng. |
| Quản lý phiên bản | Quản lý bằng Git, có lịch sử commit cá nhân và Pull Request (PR). |

**Ghi chú thuật ngữ:** PDF ghi `std::algorithm`; khi lập trình dùng các thuật toán
chuẩn như `std::sort`, `std::find_if` từ header `<algorithm>`.

## Các yêu cầu bắt buộc của dự án

### 1. Quy trình Git và quy tắc cộng tác — trang 1–2

- **Quản lý phiên bản bằng Git:** mọi dự án phải được quản lý bằng Git và lưu trên
  một nền tảng đám mây như GitHub hoặc GitLab.
- **Lịch sử commit cá nhân:** với dự án làm theo cặp, mỗi sinh viên phải đóng góp
  code qua tài khoản riêng và commit thường xuyên. Giảng viên theo dõi và chấm đóng
  góp cá nhân bằng lịch sử commit Git. Dự án chỉ có một sinh viên commit sẽ bị trừ điểm.
- **Quy trình Pull Request:** nghiêm cấm push hoặc merge code trực tiếp vào `main`
  hoặc `master`. Tất cả tính năng mới và cập nhật phải được phát triển trên nhánh
  riêng và merge thông qua PR.

**Ghi chú của nhóm:** PDF dùng cách diễn đạt dành cho nhóm hai người. Nhóm hiện có
6 thành viên: Chánh Hưng, Minh Huy, Tuyết Minh, Bảo Long, Đăng Khoa, Văn Khánh;
áp dụng yêu cầu tài khoản, code, commit và PR cá nhân cho cả 6. Đây là cách tổ chức
của nhóm, không sửa nội dung PDF.

### 2. Tiêu chuẩn cốt lõi OOP — trang 2

**Bắt buộc kiến trúc class:** mọi dự án phải sử dụng thiết kế lớp. Không chấp nhận
chương trình thuần thủ tục hoặc cấu trúc dữ liệu chỉ dùng `struct` mà không có đóng gói.

**Áp dụng các trụ cột OOP:**

- **Đóng gói:** các thành viên dữ liệu phải là `private` hoặc `protected`, chỉ được
  truy cập qua getter/setter và API công khai thể hiện hành vi.
- **Kế thừa và đa hình:** thiết kế lớp cơ sở có hàm `virtual` và lớp dẫn xuất ghi đè hành vi.
- **Trừu tượng và mô-đun hóa:** tách rõ logic nghiệp vụ, mô hình miền và bộ xử lý
  lưu trữ thành các lớp chuyên trách.

## Tiêu chí chấm điểm tổng quát — trang 2–3

| Tiêu chí | Trọng số | Mô tả |
|---|---:|---|
| Khả năng chạy và độ ổn định | 25% | Biên dịch sạch, xử lý trường hợp biên, chạy không bị crash. |
| Yêu cầu nghiệp vụ | 25% | Tất cả tính năng cốt lõi của miền nghiệp vụ được triển khai đầy đủ và chính xác. |
| Kiến trúc và chất lượng OOP | 25% | Thiết kế class hiệu quả, đóng gói, kế thừa, đa hình và code sạch. |
| Quy trình và lịch sử Git | 15% | Có lịch sử commit cá nhân tích cực, tuân thủ PR, quản lý nhánh rõ ràng. |
| Báo cáo và trình bày demo | 10% | Tài liệu rõ ràng, demo trực tiếp trôi chảy, giải thích được logic code. |

## Topic 2: Hệ thống quản lý tài chính cá nhân — trang 4

**Mô tả:** xây dựng ứng dụng quản lý tài chính và ngân sách toàn diện dành cho sinh
viên và người làm việc tự do. Theo dõi thu nhập, chi tiêu, số dư nhiều tài khoản,
hóa đơn định kỳ và cảnh báo giới hạn ngân sách, kèm báo cáo trực quan.

### Các yêu cầu nghiệp vụ chính

| STT | Yêu cầu nghiệp vụ | Triển khai kỹ thuật |
|---|---|---|
| 1 | Các loại giao dịch: `Income`, `Expense`, `RecurringExpense` (thu nhập, chi tiêu, chi tiêu định kỳ). | Lớp cơ sở `Transaction` cùng các lớp dẫn xuất cụ thể. |
| 2 | Số dư nhiều tài khoản: tiền mặt, ngân hàng, ví điện tử (`Cash`, `Bank`, `E-Wallet`). | Lớp `Account` quản lý số dư riêng của từng tài khoản. |
| 3 | Hạn mức ngân sách theo danh mục và cảnh báo vượt ngân sách. | Lớp `Budget` kiểm tra các điều kiện ngưỡng. |
| 4 | Mô phỏng lập lịch giao dịch định kỳ. | Tự động tính các khoản chi cố định hằng tháng. |
| 5 | Lọc và tìm kiếm theo khoảng ngày, danh mục, tài khoản. | Các phương thức truy vấn của `FinanceManager`. |
| 6 | Trực quan hóa bằng biểu đồ ASCII. | Sinh biểu đồ thanh (`█`) để so sánh chi tiêu theo tháng. |
| 7 | Xuất CSV và tải dữ liệu. | Phân tích dữ liệu bằng luồng file qua `FinanceStorage`. |

## Bảng đánh giá chi tiết — trang 11–12

### Ma trận đánh giá kỹ thuật (thang điểm 10)

| Khoảng điểm | Kiến trúc OOP | Git và cộng tác | Logic nghiệp vụ và chất lượng code | Demo và bảo vệ |
|---|---|---|---|---|
| **9.0–10.0** | Thiết kế class xuất sắc; kế thừa, hàm ảo, lớp cơ sở trừu tượng đúng; đóng gói đầy đủ. | Cả hai thành viên commit thường xuyên; lịch sử PR rõ ràng; phân nhánh tính năng đúng. | Đáp ứng mọi yêu cầu nghiệp vụ; xử lý trường hợp biên; không có cảnh báo biên dịch; đọc/ghi file vững chắc. | Demo trực tiếp trôi chảy; tự tin trả lời mọi câu hỏi bảo vệ code của giảng viên. |
| **7.5–8.9** | Sử dụng class tốt, có đóng gói và kế thừa; còn một số lỗi thiết kế nhỏ. | Cả hai thành viên commit; dùng PR đúng. | Hơn hoặc bằng 85% tính năng hoạt động như mong đợi; lưu trữ file hoạt động. | Trình bày tốt; trả lời chính xác phần lớn câu hỏi bảo vệ. |
| **5.0–7.4** | Class ở mức cơ bản; đóng gói yếu hoặc đa hình hạn chế. | Commit không đều hoặc một thành viên chiếm ưu thế; ít PR. | Tính năng cốt lõi hoạt động; có lỗi nhỏ hoặc crash ở trường hợp biên. | Demo cơ bản; gặp khó khăn với câu hỏi sâu về logic code. |
| **Dưới 5.0** | Không đạt yêu cầu OOP: thuần thủ tục hoặc chỉ dùng `struct`. | Commit trực tiếp vào `main`, chỉ một sinh viên commit hoặc không có repo Git. | Thiếu tính năng quan trọng hoặc crash thường xuyên. | Không giải thích được logic code, có thể bị đánh dấu nghi vấn đạo văn. |

**Lưu ý:** mức điểm phụ thuộc đánh giá thực tế, đóng góp Git và bảo vệ của nhóm;
hoàn thành code không tự động bảo đảm một mức điểm cụ thể.
