# Bàn giao phần Chánh Hưng sau khi lược dự án

## Trạng thái

- Người nhận phần việc: Chánh Hưng. Mã có AI hỗ trợ theo yêu cầu; không tự coi là
  minh chứng commit cá nhân hoặc đã bảo vệ.
- Nhánh local: `feature/topic-2-finance`; chưa tự commit/push/mở PR.
- Phần còn lại: Types, Account, Transaction interface, FinanceManager, CMake/CI,
  demo tài khoản, test core và tài liệu phối hợp.
- Đã bỏ implementation/test nghiệp vụ của năm thành viên; không giữ archive đáp án.

## Thiết kế và ranh giới

Account giữ dữ liệu private và số dư ban đầu. Manager sở hữu giao dịch bằng
unique_ptr<Transaction>; số dư tính từ lịch sử. Record kiểm tra ID/account/tiền,
stack lưu ID manual cho undo; destructor ảo bảo đảm hủy đúng đối tượng dẫn xuất.

recordRecurringBatch chỉ cung cấp thao tác ghi sổ nguyên đợt: kiểm tra số tiền và
ID trên trạng thái tạm rồi chuyển ownership. Không có ngày đến hạn/quy tắc/chống
trùng kỳ. Bảo Long thực hiện các nghiệp vụ đó sau khi model Minh Huy đã có.

TestEntry trong FinanceCoreTests là test double, không có ngày/danh mục thực.
Không dùng TestEntry làm Income/Expense của sản phẩm. Budget/storage/UI không tồn
tại trong source hiện tại; CMake chỉ đăng ký chúng khi chính thành viên tạo file.

## Kiểm tra đã chạy

macOS, AppleClang 21.0.0, C++17, CMake bundled của CLion. Đã configure/build Debug
từ thư mục build mới và chạy CTest: **1/1 executable finance_core_tests vượt qua**,
gồm 7 nhóm: account, record/undo, invalid records, batch boundary, atomic batch,
overflow/failed undo, ownership. Build không phát sinh compiler warning.

Lệnh tương đương khi CMake có trên PATH:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug --parallel
ctest --test-dir build -C Debug --output-on-failure
./build/finance_accounts_demo
```

Demo thực tế: Tiền mặt 500.000 VND, Ngân hàng 1.000.000 VND, Ví 0, tổng 1.500.000 VND.
Đã kiểm tra đường dẫn liên kết Markdown và không còn file implementation của các
module bị lược. Đã dọn build cũ chứa executable ứng dụng đầy đủ trước đây.

## Chưa thực hiện

Windows/Linux/CI thực tế, review của Văn Khánh, GitHub branch protection/PR,
đóng góp Git cá nhân, tích hợp model thật và các ca nghiệp vụ của năm module.
Chưa có sản phẩm hoàn chỉnh hoặc demo thu/chi/ngân sách/CSV xuyên suốt. Các mục này
giữ mở trong checklist; không dùng kết quả test của bản đã bỏ để đánh dấu xong.
