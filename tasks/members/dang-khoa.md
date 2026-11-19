# Đăng Khoa — xây CSV, lưu/tải và phục hồi

**Chưa có implementation/parser/fixture.** Reviewer: Bảo Long; bạn review Văn Khánh.
Nhánh: feature/dang-khoa-storage.
Đọc [AGENTS](../../AGENTS.md), [hợp đồng](../../docs/interfaces.md),
[format dự kiến](../../docs/storage-format.md), [chung](README.md).

## Task

1. **DK1:** tạo FinanceStorage.h/.cpp, CSV parser/writer và fixture của mình theo
   format version 1. Có thể làm parser/ca CSV trước, nhưng không viết model thay
   Minh Huy/Tuyết Minh/Bảo Long để lấp dependency.
2. **DK2:** load/save manager+BudgetService+Scheduler qua signature hợp đồng.
   Load ba object tạm, validate toàn bộ rồi move vào đích; dùng friend và
   manager.validateState cho ledger, tự kiểm tra domain/category/date/rule/period.
   Không dùng record để restore ID khuyết và không restore stack undo.
3. Save tmp/flush/close, thay chính/backup và phục hồi khi lỗi. File thiếu false,
   file hỏng throw có dòng, không làm mất dữ liệu. Không ghi đè backup chưa xử lý.
4. **DK3:** export qua Query có header/filter/quoting và chặn ghi đè state/alias;
   tests/DangKhoaTests.cpp dùng temp directory RAII, tạo fixture chung cho demo.
5. **DK4:** kiểm tra Windows nếu có máy/CI thật; ghi docs/reviews/dang-khoa.md,
   bổ sung hướng dẫn phục hồi đã kiểm chứng và báo cáo; review Văn Khánh.

## Nghiệm thu

- Round trip giữ account/transaction type/budget/rule/next ID; mở lại không trùng
  định kỳ. Quoting phẩy/quote/tiếng Việt, LF/CRLF đúng.
- Sai cột/ID/refs/category/date/period/nguồn: memory và file cũ nguyên vẹn, báo dòng.
- Thiếu main còn backup phải báo phục hồi; tmp là directory hoặc không ghi được
  phải giữ bản chính; save lặp cùng path hoạt động.
- Export rỗng có header, filter chỉ dòng đúng, alias state không ghi đè.
- Windows chưa chạy thì ghi chưa xác nhận, không coi macOS pass là Windows pass.

## Phạm vi

FinanceStorage.h/.cpp, tests/DangKhoaTests.cpp, examples/fixture mới, format/
biên bản của mình. Không sửa core hoặc model/service của người khác; cần friend
hoặc API khác thì đề xuất Chánh Hưng. Không có database, không tự sửa schema.

```text
Tôi là Đăng Khoa. Đọc AGENTS.md, docs/interfaces.md, docs/storage-format.md,
tasks/members/README.md và tasks/members/dang-khoa.md. Triển khai DK1–DK4 từ đầu,
chỉ module storage và fixture/test của tôi. Giữ atomic load/save, không viết các
model/service còn thiếu thay bạn khác. Ghi dependency và kết quả OS thật, chạy
test, cập nhật biên bản/checklist. Không tự push/mở PR khi chưa được cho phép.
```
