# Báo cáo dự án giữa kỳ — Topic 2

## Thông tin nhóm

**Chánh Hưng, Minh Huy, Tuyết Minh, Bảo Long, Đăng Khoa, Văn Khánh**.
MSSV: bổ sung trước khi nộp. Nguồn yêu cầu: [bản dịch](requirements.vi.md) và PDF gốc.
Phân công chi tiết: [kế hoạch](../tasks/plan.md), [nhiệm vụ cá nhân](../tasks/members/README.md).

## Mục tiêu

Xây dựng ứng dụng terminal giúp theo dõi thu/chi, số dư nhiều tài khoản, hạn mức
ngân sách và khoản chi định kỳ. Có tìm/lọc, biểu đồ ASCII và lưu/tải CSV; thể hiện
kiến thức OOP, STL, quản lý tài nguyên và file stream trong C++17.

## Tiến độ và kết quả hiện có

Đã có Types, Account, Transaction interface, FinanceManager, biên dịch trực tiếp/CI, demo tài
khoản và kiểm thử lõi. Các module giao dịch cụ thể, ngân sách, định kỳ, persistence
và giao diện đang chờ hoàn thiện theo kế hoạch. Chưa nghiệm thu đủ bảy yêu cầu.

Phần lõi đã build Debug trên macOS, executable FinanceCoreTests với bảy nhóm kiểm thử.
Chi tiết ở [biên bản kiểm thử lõi](reviews/chanh-hung.md). Các thành viên bổ sung
kết quả module sau khi triển khai và kiểm tra thực tế.

## Phần cần hoàn thiện của từng thành viên

| Người | Nội dung | Minh chứng |
|---|---|---|
| Chánh Hưng | Ownership, số dư, undo, tích hợp và Git | Test core, PR và sơ đồ cuối |
| Minh Huy | OOP giao dịch, ngày, danh mục, query | Test lớp thực/ngày/filter |
| Tuyết Minh | Ngân sách và ngưỡng | Bảng tính nhiều tháng/account |
| Bảo Long | Định kỳ và chống trùng | Cuối tháng, load rồi chạy lại |
| Đăng Khoa | CSV, lưu/tải và bảo toàn dữ liệu | Round trip, file lỗi, phục hồi |
| Văn Khánh | Menu, biểu đồ, trải nghiệm và demo | Input/EOF/chart/test xuyên suốt |

Mỗi phần trình bày bài toán, thiết kế, API/thuật toán, kết quả kiểm thử, hạn chế và
PR liên quan. Trước khi nộp cần cập nhật sơ đồ lớp, ma trận bảy yêu cầu, kết quả
Windows/macOS, ảnh demo và phần đánh giá cuối dựa trên sản phẩm thực tế.
