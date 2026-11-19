# Nhận phần việc theo tên — các module cần xây dựng

**Baseline hiện tại chỉ có phần Chánh Hưng.** Bản đầy đủ cũ đã bỏ, không có bản
tham khảo để copy. Năm người còn lại viết module thực sự từ hợp đồng chung.

| Người | Phần việc | File giao việc | Nhánh đề xuất |
|---|---|---|---|
| Chánh Hưng | Core, tài khoản, ownership, undo, tích hợp | [chanh-hung.md](chanh-hung.md) | feature/chanh-hung-integration |
| Minh Huy | Date, giao dịch thực, danh mục, query | [minh-huy.md](minh-huy.md) | feature/minh-huy-transactions |
| Tuyết Minh | Budget và BudgetService | [tuyet-minh.md](tuyet-minh.md) | feature/tuyet-minh-budgets |
| Bảo Long | RecurringExpense, Rule, Scheduler | [bao-long.md](bao-long.md) | feature/bao-long-recurring |
| Đăng Khoa | CSV, persistence/export, phục hồi | [dang-khoa.md](dang-khoa.md) | feature/dang-khoa-storage |
| Văn Khánh | Input, menu, report/chart, demo | [van-khanh.md](van-khanh.md) | feature/van-khanh-console |

## Agent bắt đầu thế nào?

1. Chánh Hưng đưa baseline local qua PR lên nhánh chung trước khi các bạn pull.
2. Mỗi người đọc AGENTS.md, requirements.vi.md, plan và interfaces.md, rồi file theo tên.
3. Build/chạy finance_accounts_demo, đọc test core và phân biệt interface/test double
   với mô hình giao dịch sản phẩm (chưa có). Tạo nhánh cá nhân từ baseline chung;
   không reset hoặc bỏ thay đổi người khác đang có.
4. Copy prompt cuối file của mình. Agent đọc code/checklist rồi chỉ làm task của
   người gọi; không thực hiện các module còn thiếu của người khác.
5. Minh Huy giao Date trước, tiếp theo models/query. Các bạn khác có thể thiết kế/
   soạn ca kiểm tra và làm phần không phụ thuộc trước; ghép với implementation thật
   khi dependency merge, không dùng stub thành công thay người khác.
6. Thêm source/header theo hợp đồng; CMake đã có target có điều kiện. Configure lại
   sau khi tạo file. CMake chưa có test mới không có nghĩa test đó đã pass.

## Test và file riêng

| Người | File test cần viết | Target CTest |
|---|---|---|
| Chánh Hưng | tests/FinanceCoreTests.cpp (đã có) | finance_core_tests |
| Minh Huy | tests/MinhHuyTests.cpp | minh_huy_tests |
| Tuyết Minh | tests/TuyetMinhTests.cpp | tuyet_minh_tests |
| Bảo Long | tests/BaoLongTests.cpp | bao_long_tests |
| Đăng Khoa | tests/DangKhoaTests.cpp | dang_khoa_tests |
| Văn Khánh | tests/VanKhanhTests.cpp | van_khanh_tests |

Mỗi test có main riêng, explicit checks/throw, trả khác 0 nếu lỗi; không assert,
không stub pass, không copy test double sang production. Test link finance_core,
macro FINANCE_SOURCE_DIR có sẵn. Ví dụ sau khi tạo file test của Minh Huy:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug --parallel
ctest --test-dir build -C Debug -R "^(finance_core_tests|minh_huy_tests)$" --output-on-failure
```

Chạy toàn bộ CTest trước bàn giao. Không tự sửa CMake hoặc header core nếu không
cần; đề xuất Chánh Hưng chốt nếu phát hiện hợp đồng thiếu. source/test dùng chung
đã tách khỏi module để giảm xung đột.

## Bàn giao của từng người

Tạo docs/reviews/<ten-khong-dau>.md sau khi thực sự làm: người/nhánh/task, API/file
đổi, ca kiểm tra và kết quả tính tay, lệnh/log/OS/compiler, dependency chưa có,
PR thật hoặc ghi chưa có, giải thích phần sẽ bảo vệ. Cập nhật checklist của mình.
Không đánh dấu review/Windows/PR hộ; không tạo minh chứng rỗng có sẵn.

Review vòng: Chánh Hưng → Minh Huy → Tuyết Minh → Bảo Long → Đăng Khoa → Văn Khánh
→ Chánh Hưng. Chỉ push/mở PR khi người gọi cho phép. Không gửi tin ra ngoài tự động.
