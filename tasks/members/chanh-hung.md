# Chánh Hưng — phần đã giữ lại và việc tích hợp

Đọc [hướng dẫn chung](README.md), [hợp đồng](../../docs/interfaces.md), [checklist](../todo.md).
Reviewer: Văn Khánh. Bạn review Minh Huy.

## Đã giữ implementation

- Types/Money/Id, kiểm tra tràn và văn bản một dòng.
- Account Cash/Bank/E-Wallet, getter và tính số dư từ ledger.
- FinanceManager sở hữu unique_ptr<Transaction>, record manual, số dư/tổng,
  stack undo, recordRecurringBatch cho ghi sổ nguyên đợt (không lập lịch).
- Transaction.h chỉ interface để nối module; chưa có Income/Expense/Date.
- CMake/CI, demo tài khoản, test lõi bằng test double và tài liệu chia việc.

Các task H1–H4 đã có code; H5–H6 tích hợp/Git chưa xong. Không còn tám nhóm test
nghiệp vụ hay app hoàn chỉnh từ bản cũ. Không khôi phục các module của người khác.

## Việc còn làm

1. Kiểm tra test core/diff và tự hiểu số dư, ownership, undo và kiểm tra tràn.
2. Đưa baseline lên nhánh chung qua PR sau khi được cho phép; không commit/push
   trực tiếp main hoặc giả đóng góp của thành viên khác.
3. Review API của Minh Huy; khi module giao, tích hợp với core qua Transaction/
   record. BudgetService/Query/Scheduler giữ trong file riêng, không nhập vào manager.
4. Review các đề xuất thay đổi API, xử lý xung đột, giữ test core pass.
5. Khi đủ code, chạy test xuyên suốt và kiểm tra đủ 7 yêu cầu/rubric. Hẹn các bạn
   chạy Windows/macOS và tập bảo vệ; không tự nhận các kết quả chưa diễn ra.
6. Cập nhật [biên bản phần hiện có](../../docs/reviews/chanh-hung.md) khi có kết quả
   tích hợp mới, bổ sung phần báo cáo core và link PR thật.

## Phạm vi file

Types.h/.cpp, Account.h/.cpp, Transaction.h (interface), FinanceManager.h/.cpp,
CMake, workflow, examples/accounts_demo.cpp, tests/FinanceCoreTests.cpp và tài liệu
chung. Không triển khai Date/models/query/budget/scheduler/storage/UI thay người khác.

## Kiểm tra

Configure/build/CTest theo README; hiện finance_core_tests có 7 nhóm. Demo tài
khoản tổng 1.500.000 VND. Sau tích hợp mới thêm test luồng cuối bằng model thật;
không gọi demo hiện tại là ứng dụng đã hoàn thành.

```text
Tôi là Chánh Hưng. Đọc AGENTS.md, docs/interfaces.md, tasks/members/README.md và
tasks/members/chanh-hung.md. Chỉ làm task còn mở của Chánh Hưng: kiểm chứng core,
chuẩn bị/tích hợp giao diện và review. Không viết/khôi phục năm module khác.
Chạy test thực tế, cập nhật đúng checklist và ghi dependency còn chờ. Không tự
push/mở PR nếu chưa được tôi cho phép.
```
