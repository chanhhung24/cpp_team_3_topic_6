# Văn Khánh — xây terminal, báo cáo, biểu đồ và demo

**Chưa có InputHelper/ConsoleApp/ReportService/main sản phẩm.** Demo tài khoản
của Chánh Hưng không phải app để bạn chỉ chỉnh sửa. Reviewer: Đăng Khoa;
bạn review Chánh Hưng. Nhánh: feature/van-khanh-console.
Đọc [AGENTS](../../AGENTS.md), [hợp đồng](../../docs/interfaces.md), [chung](README.md).

## Task

1. **VK1:** tạo InputHelper.h/.cpp, nhập text/số nguyên/ngày/tùy chọn với retry,
   kiểm tra phạm vi và EOF; thiết kế menu từ yêu cầu. Dùng Date của Minh Huy khi
   có, không tự triển khai module đó.
2. **VK2:** tạo ReportService.h/.cpp dùng ostream và const service/manager:
   bảng tài khoản/thu chi/ngân sách, tổng theo năm, ASCII 12 tháng với # fallback.
   Kiểm soát tổng tràn để vẫn xem/chọn tài khoản riêng; không float/double lưu tiền.
3. **VK3:** tạo ConsoleApp.h/.cpp và src/main.cpp, sở hữu/wire API thật của các
   module; menu account/thu chi/query/budget/rule/simulate/report/save/export/undo/exit.
   Thu chi tạo model với manager.nextTransactionId rồi record; scheduler chỉ gọi API.
4. Hỗ trợ --data/--ascii/--help, autosave sau mutation, lưu lỗi retry/thoát có lựa
   chọn; startup file hỏng dừng bảo vệ file, EOF không lặp vô hạn.
5. **VK4:** tests/VanKhanhTests.cpp (input/report/xuyên suốt), cập nhật README cuối
   và slide/demo sau khi đủ module; docs/reviews/van-khanh.md, review Chánh Hưng.

## Nghiệm thu

- Input chữ/số sai/blank/EOF, ngày/ID sai rồi đúng; filter AND có cận trống, chọn
  category bằng số, không mất tiêu chí hợp lệ khi nhập sai.
- Chart 0 chi/dữ liệu rỗng/tiền lớn; độ dài ≤30, tổng khớp lịch sử; ngân sách đạt/vượt.
- Tổng nhiều account tràn không chặn xem số dư riêng/chọn account hoặc in tổng sai.
- Save/load/export/mô phỏng lại với module thật, không stub pass; lúc đó CMake mới
  tạo student_finance. Demo mục tiêu trong slides.vi.md chưa phải kết quả hiện có.
- Test core vẫn pass; UTF-8/ASCII Windows/macOS ghi kết quả thực tế.

## Phạm vi

Ba cặp file InputHelper/ReportService/ConsoleApp, src/main.cpp, test/biên bản,
README/slide liên quan. Không sửa examples/accounts_demo.cpp, CMake/core, models,
budget/scheduler/storage. Làm phần input/thiết kế trước, tích hợp khi dependency thật
đã merge; không code thay người khác chỉ để tự hoàn thành app.

```text
Tôi là Văn Khánh. Đọc AGENTS.md, docs/interfaces.md, tasks/members/README.md và
tasks/members/van-khanh.md. Triển khai VK1–VK4 từ đầu trong UI/report, không làm
model/budget/scheduler/storage thay người khác. Làm phần độc lập trước và ghi
rõ dependency; chỉ báo test xuyên suốt khi đã có module thật. Chạy test, cập nhật
README/slide, biên bản/checklist. Không tự push/mở PR khi chưa được cho phép.
```
