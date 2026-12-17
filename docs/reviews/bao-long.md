# Kiểm thử chi định kỳ

`RecurringRule` giữ ngày gốc của kỳ thanh toán. Ví dụ quy tắc ngày 31 đến
hạn vào 29/02 trong năm nhuận, rồi trở lại ngày 31 vào tháng 3. Việc thêm
quy tắc chỉ lưu cấu hình. Phát sinh giao dịch cần gọi `simulate` với ngày đích.

`RecurringExpense` kế thừa `Expense` và lưu mã quy tắc cùng kỳ `YYYY-MM`.
Scheduler duyệt quy tắc theo ID và từng tháng theo thời gian. Cặp mã quy tắc
và kỳ trong sổ giao dịch giúp chạy lại mà không tạo bản trùng. Scheduler giao
cả lô cho FinanceManager để kiểm tra và ghi nguyên đợt.

`BaoLongTests` chạy qua trên macOS với Clang C++17. Các ca gồm xác thực dữ
liệu, năm nhuận, ngày cuối tháng, nhiều quy tắc, mô phỏng lặp, giao dịch đã
có trong sổ, biên năm 9999, tràn số giữa lô, hoàn tác và 120 tháng liên tiếp.
Kiểm thử đọc và ghi CSV phụ thuộc phần triển khai FinanceStorage.
