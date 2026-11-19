# Thiết kế CSV — chưa triển khai

Đăng Khoa triển khai theo hợp đồng này. Hiện chưa có FinanceStorage hoặc file
trạng thái mẫu; không được coi tài liệu là bằng chứng file I/O đã hoạt động.

## Định dạng dự kiến version 1

UTF-8, phân cột bằng dấu phẩy, một bản ghi mỗi dòng; writer LF, loader nhận LF/CRLF.
Trường có phẩy/ngoặc kép bao bằng ngoặc kép, quote trong trường ghi gấp đôi.
Không field nhiều dòng, dòng trống hay BOM. File trạng thái không có header.

Thứ tự: một META, ACCOUNT*, BUDGET*, RULE*, TX*.

| Bản ghi | Cột |
|---|---|
| META | META,1,nextAccountId,nextTransactionId,nextRuleId |
| ACCOUNT | ACCOUNT,id,name,type,openingBalance |
| BUDGET | BUDGET,category,month,limit |
| RULE | RULE,id,accountId,amount,category,description,startDate |
| TX | TX,id,type,date,amount,accountId,category,description,ruleId,period |

Account type: Cash/Bank/E-Wallet. TX type: Income/Expense/RecurringExpense.
ID dương, duy nhất từng nhóm, next ID lớn hơn ID đã dùng; không tái dùng ID sau
undo. Giao dịch thường ruleId 0, period rỗng; định kỳ nguồn tồn tại và period YYYY-MM.
Ngày YYYY-MM-DD (1900–9999). Tiền nguyên VND không dấu phân cách, amount dương.
Không lưu số dư đã tính hoặc stack undo. Rule/counter do Scheduler sở hữu;
budget do BudgetService sở hữu; account/transaction/counter do Manager sở hữu.

Loader cần validate ngày/category/amount, ID/references, duplicate budget/kỳ và
khớp ngày/số tiền/account/category/description của khoản định kỳ với nguồn.
Giữ thứ tự TX khi load để kiểm tra số dư; UI query sắp xếp riêng.

## Hành vi phải xây dựng

- Đọc vào ba object tạm; chỉ move vào đích khi mọi thứ hợp lệ. Lỗi báo dòng và không
  thay memory/file. File thiếu trả false; thiếu main nhưng còn backup phải báo phục hồi.
- Ghi tmp, flush/close thành công trước thay chính. Hệ thống không rename đè được
  thì dùng backup và cố khôi phục khi thay thất bại; không tự ghi đè backup cũ.
- Export riêng có header `id,date,type,amount_vnd,account_id,account_name,category,description,rule_id,period`.
  Amount dương, type chỉ thu/chi; export không dùng làm file restore.
- Chặn export lên state/tmp/backup hoặc alias. Đường dẫn có lỗi phải báo rõ.
- Chỉ một tiến trình/file; không tuyên bố bảo đảm chống mất điện ở mức hệ thống.
- Đăng Khoa cần bổ sung hướng dẫn phục hồi đã kiểm tra trên bản sao và tạo fixture;
  chưa có kết quả phục hồi thực tế tại trạng thái hiện tại.
