# Biên bản kiểm thử phần lõi — Chánh Hưng

## Phạm vi

Types, Account, Transaction interface, FinanceManager, cấu hình build/CI và demo
tài khoản. Các module giao dịch thực, ngân sách, lập lịch, CSV và giao diện được
kiểm tra trong phần việc của thành viên phụ trách sau khi triển khai.

## Thiết kế

Account giữ dữ liệu private và số dư ban đầu. Manager sở hữu giao dịch bằng
unique_ptr<Transaction>, tính số dư từ lịch sử và lưu ID manual trong stack để
undo. Destructor ảo bảo đảm hủy đúng đối tượng dẫn xuất.

recordRecurringBatch cung cấp thao tác ghi sổ nguyên đợt: kiểm tra account, ID và
số tiền trên trạng thái tạm trước khi chuyển ownership. Thuật toán đến hạn và
chống trùng nguồn/kỳ thuộc Scheduler.

TestEntry trong FinanceCoreTests là test double cho ledger, không có xử lý ngày/
danh mục. Các lớp Income/Expense/RecurringExpense được kiểm tra riêng bằng mô hình
nghiệp vụ thực khi module tương ứng đã có.

## Kết quả kiểm tra

- Môi trường local: macOS, AppleClang 21.0.0, C++17, CMake bundled của CLion.
- Debug build thành công, không phát sinh compiler warning.
- CTest: finance_core_tests 1/1 vượt qua, gồm bảy nhóm: account, record/undo,
  invalid records, batch boundary, atomic batch, overflow/failed undo và ownership.
- Demo: Tiền mặt 500.000 VND, Ngân hàng 1.000.000 VND, Ví 0; tổng 1.500.000 VND.
- CI của phần lõi đã thành công trên Windows, macOS và Linux trong
  [lần chạy kiểm tra](https://github.com/chanhhung24/cpp_team_3_topic_6/actions/runs/44496561936).

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug --parallel
ctest --test-dir build -C Debug --output-on-failure
./build/finance_accounts_demo
```

## Việc còn lại

Tích hợp model thực và năm module nghiệp vụ/giao diện, kiểm tra full-state round
trip, chạy luồng cuối, kiểm tra terminal trên máy demo và review chéo. Kết quả CI
phần lõi không được dùng thay cho nghiệm thu toàn bộ chức năng của sản phẩm.
