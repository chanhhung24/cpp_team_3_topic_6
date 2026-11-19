# Minh Huy — xây Date, giao dịch và tìm/lọc

**Chưa có implementation.** Chỉ Transaction interface/core có sẵn, không có
Income/Expense/Date để audit. Reviewer: Chánh Hưng; bạn review Tuyết Minh.
Nhánh: feature/minh-huy-transactions.

Đọc [AGENTS](../../AGENTS.md), [hợp đồng](../../docs/interfaces.md), [chung](README.md).

## Thực hiện

1. **MH1:** tạo Date.h/.cpp theo hợp đồng, validate ngày/tháng/năm nhuận; giao PR
   nhỏ này trước để Tuyết Minh/Bảo Long sử dụng, không chờ toàn bộ phần mình.
2. **MH2:** tạo TransactionModels.h và Transaction.cpp: TransactionRecord abstract
   giữ dữ liệu chung private và getter; Income/Expense ghi đè signedAmount/type,
   kiểm tra danh mục/ID/amount/text. Expense không final. Không đổi Transaction.h.
3. **MH3:** tạo TransactionQuery.h/.cpp, filter optional AND, query ngày/ID,
   account lọc phải tồn tại. Không thêm query vào FinanceManager.
4. Viết tests/MinhHuyTests.cpp với main, test Date/model/query thực, gọi record
   vào manager để kiểm tra nối core; không dùng TestEntry như model sản phẩm.
5. **MH4:** biên bản docs/reviews/minh-huy.md, cập nhật checklist, phần báo cáo OOP
   và query; giải thích constructor/invariant/virtual/unique_ptr.

## Nghiệm thu

- Ngày sai/năm nhuận/1900/2000/9999, cận tháng và định dạng không chuẩn.
- Income/Expense thực có dấu đúng; tiền 0/âm, category sai loại và text sai bị từ chối.
- Record 5.000.000 thu, 200.000 chi → số dư 4.800.000; undo cập nhật đúng.
- Filter một ngày/cận mở/kết hợp/rỗng/đảo ngược/cùng ngày ID tăng.
- Configure lại: minh_huy_tests xuất hiện, cùng finance_core_tests đều vượt.

## Ranh giới

Chỉ tạo file Date, TransactionModels/Transaction.cpp, TransactionQuery và test/
biên bản của mình. Không tạo RecurringExpense (Bảo Long), Budget, Storage hay UI.
Core/header chung/CMake giữ nguyên; thiếu API thì đề xuất Chánh Hưng, không tự đổi.

```text
Tôi là Minh Huy. Đọc AGENTS.md, docs/interfaces.md, tasks/members/README.md và
tasks/members/minh-huy.md. Code module của tôi chưa có; triển khai MH1–MH4 còn mở,
giao Date trước. Chỉ làm Date/models/query, không làm phần năm người khác.
Giữ hợp đồng core, viết test thật, configure/build/CTest, ghi biên bản và cập nhật
checklist. Không tự push/mở PR khi chưa được tôi cho phép.
```
