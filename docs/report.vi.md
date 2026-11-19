# Khung báo cáo — chưa phải báo cáo hoàn thành

## Thành viên

Chánh Hưng, Minh Huy, Tuyết Minh, Bảo Long, Đăng Khoa, Văn Khánh. Điền MSSV trước nộp.
Phân công: [kế hoạch](../tasks/plan.md), [hồ sơ theo tên](../tasks/members/README.md).
Yêu cầu: [bản dịch](requirements.vi.md).

## Trạng thái hiện tại

Chỉ phần Chánh Hưng đã có: Types, Account, Transaction interface, FinanceManager,
build/CI, demo tài khoản và test lõi. Năm module còn lại chưa triển khai. Bản đầy
đủ trước đây đã được lược bỏ theo yêu cầu; kết quả test bản đó không áp dụng cho repo này.
Không ghi đã hoàn thành đủ Topic 2, file I/O, menu hoặc demo tài chính xuyên suốt.

Phần Chánh Hưng đã được kiểm tra bằng build Debug macOS và CTest 1/1 executable,
7 nhóm test lõi. Chi tiết thiết kế, lệnh/kết quả và các mục chưa xác nhận nằm trong
[biên bản Chánh Hưng](reviews/chanh-hung.md); mỗi thành viên bổ sung biên bản mình
sau khi thực sự triển khai module.

## Nội dung từng người sẽ bổ sung sau khi có code

| Người | Phần báo cáo phải viết | Minh chứng cần thêm |
|---|---|---|
| Chánh Hưng | Ownership, số dư, hoàn tác, tích hợp và Git | Test lõi, PR, sơ đồ cuối |
| Minh Huy | OOP giao dịch, ngày, danh mục, query | Test lớp thật/ngày/filter |
| Tuyết Minh | Ngân sách và ngưỡng | Bảng tính tay nhiều tháng/account |
| Bảo Long | Định kỳ và chống trùng | Tháng 29–31, load rồi chạy lại |
| Đăng Khoa | CSV và bảo toàn dữ liệu | Round trip/file lỗi/Windows |
| Văn Khánh | Menu, biểu đồ, trải nghiệm và demo | Input/EOF/chart/test xuyên suốt |

Mỗi phần ghi vấn đề, thiết kế, API/thuật toán, kết quả kiểm tra thật, hạn chế và PR.
Không bịa kết quả CI hoặc đóng góp cá nhân. Trước nộp, hoàn thiện sơ đồ lớp, ma trận
7 yêu cầu, tổng kết kiểm thử và ảnh/chứng cứ demo dựa trên sản phẩm cuối.
