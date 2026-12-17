# Biên bản kiểm thử và review — Văn Khánh

## Phạm vi

- Module tự triển khai (đợt 1): `InputHelper.h/.cpp` (VK1), `ReportService.h/.cpp` (VK2) và bộ kiểm thử đơn vị `tests/VanKhanhTests.cpp` (VK4).
- Review chéo phần lõi của Chánh Hưng: `Types.h/.cpp`, `Account.h/.cpp`, `Transaction.h`, `FinanceManager.h/.cpp`, cấu hình biên dịch và `FinanceCoreTests.cpp`.
- Phần giao diện điều khiển tổng `ConsoleApp.h/.cpp` và `src/main.cpp` (VK3) sẽ được tích hợp sau khi các module `Date`, `TransactionModels`, `TransactionQuery`, `Budget`, `Recurring` và `FinanceStorage` được merge vào `main`.

## Thiết kế

- `InputHelper` nhận tham chiếu `std::istream&` và `std::ostream&` (mặc định `std::cin` và `std::cout`) để tách biệt luồng nhập/xuất phục vụ kiểm thử tự động. Mọi chuỗi văn bản đều được làm sạch qua `validateText`; số nguyên và tiền tệ `Money` (`long long` nguyên, không dùng `float`/`double`) được kiểm tra phạm vi chặt chẽ, tự động yêu cầu nhập lại khi sai định dạng, hỗ trợ bỏ trống tiêu chí lọc tùy chọn (`InputStatus::Empty`) mà không làm mất các tiêu chí hợp lệ đã nhập trước đó, và thoát sạch khi gặp `EOF`.
- `ReportService` chỉ nhận tham chiếu `const` của `FinanceManager` và ghi kết quả ra `std::ostream`, bảo đảm không làm thay đổi dữ liệu. Bảng tài khoản sử dụng `checkedAdd` để kiểm soát tràn tổng số dư (`OVERFLOW`), giúp người dùng vẫn xem và chọn được từng tài khoản riêng lẻ ngay cả khi tổng cộng dồn vượt giới hạn `long long`.
- Biểu đồ chi tiêu 12 tháng chuẩn hóa độ dài thanh ngang tối đa 30 ký tự bằng phép chia an toàn (tránh chia cho `0` khi chưa có chi tiêu và tránh tràn số khi nhân giá trị tiền lớn), đồng thời hỗ trợ chế độ `--ascii` sử dụng ký tự `#` tương thích mọi terminal.

## Kết quả kiểm tra

- Môi trường local: Windows 11, trình biên dịch `g++` chuẩn C++17 với bộ cờ kiểm tra nghiêm ngặt `-Wall -Wextra -Wpedantic`.
- Biên dịch sạch 0 warning; `tests/VanKhanhTests.cpp` vượt qua toàn bộ các nhóm ca biên:
  - Nhập ký tự rác, chuỗi trống, số ngoài khoảng cho phép (tự động retry) và gặp `EOF` (dừng ngay không lặp vô hạn).
  - Bỏ trống cận lọc tùy chọn nhưng vẫn giữ nguyên tiêu chí hợp lệ trước đó.
  - Kiểm tra định dạng ngày và năm nhuận (`2024-02-29` hợp lệ, `2026-02-29` bị từ chối).
  - Biểu đồ 12 tháng khi chi tiêu bằng `0` và khi giá trị chi tiêu lên tới `10^18` VND; kiểm tra chế độ `--ascii` không lẫn ký tự khối UTF-8.
  - Tổng số dư nhiều tài khoản vượt giới hạn `long long` hiển thị cảnh báo `OVERFLOW` ở dòng tổng nhưng vẫn in đầy đủ số dư từng tài khoản.
- GitHub Actions CI trên PR #4 (nhánh `feature/van-khanh-console`) vượt qua 6/6 kiểm tra tự động trên các nền tảng.

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src/Types.cpp src/Account.cpp src/FinanceManager.cpp src/InputHelper.cpp src/ReportService.cpp tests/VanKhanhTests.cpp -o vk_test.exe
./vk_test.exe