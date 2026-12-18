# Checklist tiến độ dự án

Đọc [nhiệm vụ theo tên](members/README.md) và [hợp đồng module](../docs/interfaces.md).
Dấu hoàn thành ghi nhận source/test hoặc kết quả kiểm tra đã có; các mục phát triển,
review và nghiệm thu còn lại được cập nhật khi thực hiện. PR liên quan được ghi theo nhóm nhiệm vụ.

## Chánh Hưng

- [x] H1: C++17/biên dịch trực tiếp/CI, Types/Money, Account và Transaction interface.
- [x] H2: Manager ownership, record, số dư, stack undo, ranh giới batch atomic.
- [x] H3: Demo tài khoản và FinanceCoreTests; test chỉ phần ledger bằng test double.
- [x] H4: Lệnh/script biên dịch nhận source/test hiện có, hợp đồng và phân công sáu người.
- [x] H5: Review phần giao dịch, tích hợp nghiệp vụ và chạy luồng xuyên suốt qua `ConsoleAppTests`.
- [x] H6: Nền tảng chung được chia sẻ qua nhánh main và PR #1.
- [ ] H7: Kiểm tra branch protection và minh chứng Git cá nhân của cả nhóm.

## Minh Huy — giao dịch (PR #5)

- [x] MH1: Date và test ngày chuẩn, năm nhuận, tháng/ngày sai.
- [x] MH2: TransactionRecord/Income/Expense, danh mục và invariant, test lớp thật/đa hình.
- [x] MH3: TransactionFilter/TransactionQuery, test AND/biên ngày/sort/rỗng.
- [x] MH4: Biên bản và báo cáo phần giao dịch. Ghi nhận review chéo riêng.

## Tuyết Minh — ngân sách (PR #3)

- [x] TM1: Budget/status/remaining, kiểm tra tháng/category/limit/spent.
- [x] TM2: BudgetService set/upsert/spent theo manager, test đa account/tháng/định kỳ.
- [x] TM3: Kiểm thử ngân sách và số liệu nghiệm thu trong báo cáo/demo.

## Bảo Long — định kỳ (PR #7)

- [x] BL1: RecurringExpense và Rule/dueDate theo model của Minh Huy.
- [x] BL2: Scheduler addRule/simulate, chống trùng kỳ và batch qua core.
- [x] BL3: Kiểm thử lịch định kỳ, gồm chạy lại sau khi tải, và biên bản thuật toán.

## Đăng Khoa — lưu trữ CSV (PR #8, #9)

- [x] DK1: CSV parser/writer, version 1 và dữ liệu kiểm thử.
- [x] DK2: Load/save cả manager+budget+scheduler, bản tạm/backup/lỗi an toàn.
- [x] DK3: Export CSV/filter, test round trip/invalid/failed-write trên bản sao.
- [x] DK4: Biên bản kiểm thử và hướng dẫn phục hồi từ bản sao.
- [ ] DK4: Review trực tiếp phần giao diện của Văn Khánh.

## Văn Khánh — giao diện (input/report ở PR #4, tích hợp ứng dụng đã kiểm thử local)

- [x] VK1: InputHelper kiểm tra số/ngày/EOF, thiết kế menu.
- [x] VK2: ReportService số dư/ngân sách/tổng thu chi và ASCII 12 tháng.
- [x] VK3: ConsoleApp/main ghép API thật, save/retry/export/undo và thoát.
- [x] VK4: Kiểm thử đầu vào, biểu đồ và luồng xuyên suốt. Cập nhật README và kịch bản demo.

## Checkpoint cả nhóm

- [ ] Tuần 1: cả 6 tự build; Date/models chạy thật, có luồng manual qua core.
- [x] Tuần 2: budget/scheduler/query đã có và kiểm thử lưu rồi mở lại đã qua.
- [x] Tuần 3: ứng dụng terminal có đủ 7 luồng nghiệp vụ và kiểm thử xuyên suốt trên macOS.
- [x] Bảy bộ kiểm thử đã chạy thành công trên macOS.
- [ ] Chạy CI của bản giao diện tích hợp trên Windows, macOS và Linux sau khi đưa lên PR.
- [ ] Đối chiếu tài khoản và đóng góp Git của cả 6, ghi review thực tế và điền MSSV vào báo cáo.
- [ ] Tập demo và bảo vệ, đóng băng trước hạn 2 ngày.

## Kiểm tra

```sh
bash scripts/build.sh
```

Windows PowerShell: `./scripts/build.ps1`. Xem README để biên dịch bằng tay.

Script chạy sáu bộ kiểm thử module và `ConsoleAppTests` để kiểm tra luồng menu.
