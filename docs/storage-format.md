# Lưu và phục hồi trạng thái CSV

## Định dạng version 1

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

## Lưu, tải và xuất

- Dùng `finance::FinanceStorage` từ `finance/FinanceStorage.h`. `save` và `load`
  nhận `FinanceManager`, `BudgetService` và `RecurringScheduler`. `load` trả
  `false` nếu chưa có file chính hoặc bản sao. File sai định dạng báo số dòng.
- Tải vào đối tượng tạm và cập nhật cả ba module sau khi kiểm tra toàn bộ.
  Các ID đã dùng vẫn được giữ. Lịch sử hoàn tác bắt đầu trống sau khi tải.
- Ghi và đóng file `.tmp` xong rồi thay file chính bằng thao tác đổi tên.
  Nếu chưa có `.bak`, giữ một bản sao của file chính trước khi thay.
  Khi `.bak` đã tồn tại, giữ nguyên bản sao đó cho đến khi người dùng xử lý.
  Một file `.tmp` có sẵn cũng được giữ lại và cần được kiểm tra trước khi ghi tiếp.
- `exportTransactions` dùng cùng bộ lọc với danh sách giao dịch. Kết quả có
  header và theo thứ tự ngày, ID. Chặn đích xuất và file tạm dùng khi xuất
  nếu chúng trùng file trạng thái, bản sao hoặc file tạm của trạng thái.
- Header xuất là
  `id,date,type,amount_vnd,account_id,account_name,category,description,rule_id,period`.
  File xuất dùng để đọc hoặc phân tích, còn file trạng thái dùng định dạng META.

## Phục hồi bản sao

1. Đóng chương trình để chỉ còn một tiến trình thao tác trên file.
2. Nếu file chính hỏng, đổi tên để giữ lại bản hỏng. Sao chép `state.csv.bak`
   thành `state.csv` và giữ nguyên bản sao cho đến khi tải thành công.
3. Sau khi xác nhận dữ liệu đúng, lưu trữ bản sao cũ ở chỗ khác nếu muốn chương
   trình tạo bản sao mới trong lần ghi kế tiếp. Kiểm tra nội dung của `.tmp`
   trước khi di chuyển file này ra khỏi vị trí lưu trạng thái.

Có thể thử với bản sao của [fixture mẫu](../examples/fixtures/state-v1.csv).
`DangKhoaTests` kiểm tra đường dẫn phục hồi trên thư mục tạm, gồm trường hợp
mất file chính, gọi tải, sao chép bản sao và tải lại.
