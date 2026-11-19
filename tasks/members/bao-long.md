# Bảo Long — xây chi định kỳ và scheduler

**Chưa có implementation.** Reviewer: Tuyết Minh; bạn review Đăng Khoa.
Nhánh: feature/bao-long-recurring.
Đọc [AGENTS](../../AGENTS.md), [hợp đồng](../../docs/interfaces.md), [chung](README.md).

## Task

1. **BL1:** sau Date/Expense của Minh Huy, tạo RecurringExpense.h/.cpp và
   RecurringRule.h/.cpp. Chi định kỳ kế thừa Expense, metadata nguồn/kỳ hợp lệ;
   Rule giữ cấu hình tháng, dueDate clamp theo ngày bắt đầu.
2. **BL2:** tạo RecurringScheduler.h/.cpp; sở hữu rule map/nextRuleId, addRule kiểm
   tra account/category/amount; simulate sinh tất cả kỳ đến hạn chưa có, từ khóa
   ruleId+period trong manager. Không lưu khóa chống trùng chỉ trong bộ nhớ riêng.
3. Dựng vector unique_ptr<Transaction> ID liên tiếp từ manager.nextTransactionId(),
   gọi recordRecurringBatch. Core đã lo phép cộng/ownership/atomic; bạn phải lo
   đúng ngày/nguồn/kỳ/chống trùng. Không thêm thread, timer hoặc lịch khác tháng.
4. **BL3:** tests/BaoLongTests.cpp, biên bản docs/reviews/bao-long.md và báo cáo
   thuật toán; test load lại sau DK2, review Đăng Khoa.

## Nghiệm thu

- Ngày 29/30/31, tháng ngắn/năm nhuận/qua năm; tháng sau khôi phục ngày gốc.
- Đích trước bắt đầu/đúng ngày/trước một ngày/lùi ngày/9999-12-31.
- Hai rule nhiều account; thứ tự rule ID rồi tháng, batch ID ổn định.
- Chạy lại sinh 0, sau save/load cũng 0; rule chưa sinh không trừ số dư.
- Batch tràn ở khoản sau không thay ledger/next ID; stack manual giữ nguyên.
- Test 120 tháng bằng tiền nhỏ, kiểm tra số kỳ/tổng, không assert thời gian máy.

## Phạm vi

Chỉ ba cặp file RecurringExpense/RecurringRule/RecurringScheduler, test/biên bản
của mình. Friend FinanceStorage để restore rule/counter; không viết CSV thay Đăng
Khoa hoặc sửa manager/CMake. Chờ Date/models thật, không tạo bản copy thay Minh Huy.

```text
Tôi là Bảo Long. Đọc AGENTS.md, docs/interfaces.md, tasks/members/README.md và
tasks/members/bao-long.md. Triển khai BL1–BL3 từ đầu trong module định kỳ, giữ
hợp đồng và dùng recordRecurringBatch của core. Không viết Date/Expense/storage/UI
thay các bạn. Dependency chưa có thì ghi rõ và làm phần độc lập trước. Viết/chạy
test thật, cập nhật biên bản/checklist. Không tự push/mở PR khi chưa được cho phép.
```
