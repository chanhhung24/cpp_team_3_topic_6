# Tuyết Minh — xây ngân sách và cảnh báo

**Chưa có implementation.** Reviewer: Minh Huy; bạn review Bảo Long.
Nhánh: feature/tuyet-minh-budgets.
Đọc [AGENTS](../../AGENTS.md), [hợp đồng](../../docs/interfaces.md), [chung](README.md).

## Task

1. **TM1:** tạo Budget.h/.cpp: category/month/limit private, getter, BudgetStatus,
   status và remaining. Dùng danh mục/Date do Minh Huy cung cấp; có thể thiết kế
   class/test từ hợp đồng trước, không viết Date thay bạn ấy.
2. **TM2:** tạo BudgetService.h/.cpp, sở hữu vector Budget; setBudget upsert khóa
   category+month, spent đọc const manager và cộng chỉ chi đúng tháng/danh mục.
   Thêm friend FinanceStorage cho load; không đưa budget vào FinanceManager.
3. **TM3:** tests/TuyetMinhTests.cpp, bảng tính tay và biên bản
   docs/reviews/tuyet-minh.md; báo cáo phần ngân sách, review Bảo Long.

## Nghiệm thu

- Limit 100, spent 0/99/100/101 → remaining 100/1/0/−1, trạng thái tương ứng.
- Từ chối limit không dương, spent âm, tháng sai, danh mục thu.
- Nhiều account cộng chung; tháng/năm/category khác không lẫn; Income Khác không tính chi.
- Upsert cùng khóa chỉ một budget, khác tháng có bản riêng; checkedAdd chống tràn.
- Rule chưa sinh không tính, chi định kỳ đã sinh có tính (test sau BL2); undo manual
  làm giảm đúng tổng, không xóa định kỳ.
- Khi Date/models đã có, configure/build/CTest chạy budget test và test core.

## Phạm vi

Budget.h/.cpp, BudgetService.h/.cpp, tests/TuyetMinhTests.cpp và biên bản/báo cáo
của mình. Không sửa manager, CMake, storage, UI. Văn Khánh dùng status/remaining để
hiển thị; không tự viết menu hay chart thay bạn ấy. Ghi rõ dependency còn chờ.

```text
Tôi là Tuyết Minh. Đọc AGENTS.md, docs/interfaces.md, tasks/members/README.md và
tasks/members/tuyet-minh.md. Triển khai Budget/BudgetService từ đầu theo TM1–TM3,
không làm Date/giao dịch/UI thay người khác. Nếu dependency chưa có, làm thiết kế/
ca kiểm tra độc lập và ghi rõ phần còn chờ, không báo hoàn tất bằng stub. Chạy test,
ghi biên bản và checklist đúng kết quả. Không tự push/mở PR khi chưa được cho phép.
```
