# Chánh Hưng — nền tảng chung và tích hợp

Đọc [hướng dẫn chung](README.md), [hợp đồng](../../docs/interfaces.md),
[quy ước đóng góp](../../CONTRIBUTING.md), [checklist](../todo.md).
Reviewer: Văn Khánh. Chánh Hưng review PR của Minh Huy.

## Phần đã triển khai

- Types/Money/Id, kiểm tra tràn và văn bản một dòng.
- Account Cash/Bank/E-Wallet, getter và tính số dư từ ledger.
- FinanceManager sở hữu unique_ptr<Transaction>, record manual, số dư/tổng,
  stack undo, recordRecurringBatch cho ghi sổ nguyên đợt.
- Transaction.h là interface chung cho các lớp nghiệp vụ.
- Biên dịch trực tiếp/CI, demo tài khoản, test lõi và hợp đồng phối hợp module.

## Việc tiếp theo

1. Duy trì test core và giải thích số dư, ownership, undo, kiểm tra tràn.
2. Review Date/models/query của Minh Huy, phối hợp những thay đổi API dùng chung.
3. Tích hợp từng module qua PR. BudgetService/Query/Scheduler giữ trong file riêng;
   mọi thay đổi phải giữ test core và module liên quan vượt qua.
4. Khi đủ module, kiểm tra luồng cuối và đối chiếu bảy yêu cầu/rubric.
5. Phối hợp kiểm tra Windows/macOS, tổng hợp kết quả và chuẩn bị bảo vệ.
6. Cập nhật [biên bản kiểm thử](../../docs/reviews/chanh-hung.md), báo cáo và link PR.

## Phạm vi file

Types.h/.cpp, Account.h/.cpp, Transaction.h (interface), FinanceManager.h/.cpp,
scripts/, workflow, examples/accounts_demo.cpp, tests/FinanceCoreTests.cpp và tài liệu
chung. Các module nghiệp vụ/giao diện còn lại theo phân công từng thành viên.

## Nghiệm thu

Biên dịch/chạy test theo README; hiện FinanceCoreTests có bảy nhóm. Demo tài
khoản tổng 1.500.000 VND. Sau tích hợp cần thêm kiểm tra xuyên suốt bằng model thật;
kết quả demo tài khoản không thay cho nghiệm thu sản phẩm hoàn chỉnh.
