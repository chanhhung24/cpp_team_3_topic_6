# Checklist tiến độ dự án

Đọc [nhiệm vụ theo tên](members/README.md) và [hợp đồng module](../docs/interfaces.md).
Dấu hoàn thành ghi nhận source/test hoặc kết quả kiểm tra đã có; các mục phát triển,
review và nghiệm thu còn lại được cập nhật khi thực hiện. PR liên quan được ghi tại mỗi task.

## Chánh Hưng

- [x] H1: C++17/CMake/CI, Types/Money, Account và Transaction interface.
- [x] H2: Manager ownership, record, số dư, stack undo, ranh giới batch atomic.
- [x] H3: Demo tài khoản và finance_core_tests; test chỉ phần ledger bằng test double.
- [x] H4: CMake nhận module/test khi file tồn tại, hợp đồng và phân công sáu người.
- [ ] H5: Review PR Minh Huy, tích hợp từng module, test xuyên suốt sau khi có code thật. PR: —.
- [x] H6: Nền tảng chung được chia sẻ qua nhánh main và PR #1.
- [ ] H7: Kiểm tra branch protection và minh chứng Git cá nhân của cả nhóm. PR: —.

## Minh Huy — đã có Date/models/query, chờ PR và review

- [x] MH1: Date và test ngày chuẩn, năm nhuận, tháng/ngày sai. Giao sớm để các module dùng. PR: —.
- [x] MH2: TransactionRecord/Income/Expense, danh mục và invariant, test lớp thật/đa hình. PR: —.
- [x] MH3: TransactionFilter/TransactionQuery, test AND/biên ngày/sort/rỗng. PR: —.
- [ ] MH4: Biên bản cá nhân, phần báo cáo (đã viết); review Tuyết Minh (chờ PR). PR: —.

## Tuyết Minh — chưa có implementation

- [ ] TM1: Budget/status/remaining, kiểm tra tháng/category/limit/spent. PR: —.
- [ ] TM2: BudgetService set/upsert/spent theo manager, test đa account/tháng/định kỳ. PR: —.
- [ ] TM3: Test module, bảng tính tay, báo cáo và review Bảo Long. PR: —.

## Bảo Long — chưa có implementation

- [ ] BL1: RecurringExpense và Rule/dueDate theo model của Minh Huy. PR: —.
- [ ] BL2: Scheduler addRule/simulate, chống trùng kỳ và batch qua core. PR: —.
- [ ] BL3: Test cuối tháng/năm nhuận/qua năm/load lại/lỗi batch; báo cáo, review Đăng Khoa. PR: —.

## Đăng Khoa — chưa có implementation

- [ ] DK1: CSV parser/writer, version 1 và fixture của mình. PR: —.
- [ ] DK2: Load/save cả manager+budget+scheduler, bản tạm/backup/lỗi an toàn. PR: —.
- [ ] DK3: Export CSV/filter, test round trip/invalid/failed-write trên bản sao. PR: —.
- [ ] DK4: Biên bản Windows/phục hồi, báo cáo; review Văn Khánh. PR: —.

## Văn Khánh — chưa có implementation

- [ ] VK1: InputHelper kiểm tra số/ngày/EOF, thiết kế menu. PR: —.
- [ ] VK2: ReportService số dư/ngân sách/tổng thu chi và ASCII 12 tháng. PR: —.
- [ ] VK3: ConsoleApp/main ghép API thật, save/retry/export/undo và thoát. PR: —.
- [ ] VK4: Test input/chart/xuyên suốt, README cuối, demo/slide; review Chánh Hưng. PR: —.

## Checkpoint cả nhóm

- [ ] Tuần 1: cả 6 tự build; Date/models chạy thật, có luồng manual qua core.
- [ ] Tuần 2: budget/scheduler/query đã có, round trip dữ liệu đầu tiên.
- [ ] Tuần 3: đủ 7 yêu cầu Topic 2, app terminal thật; không chỉ finance_accounts_demo.
- [ ] Toàn bộ test cá nhân được đăng ký và chạy; Windows/macOS có log thật.
- [ ] Git/PR/review thật của cả 6, báo cáo hoàn thiện và MSSV.
- [ ] Tập demo và bảo vệ, đóng băng trước hạn 2 ngày.

## Kiểm tra

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug --parallel
ctest --test-dir build -C Debug --output-on-failure
ctest --test-dir build -N
```

Hiện có finance_core_tests (7 nhóm kiểm tra lõi) và minh_huy_tests (16 nhóm);
chưa có bốn test module còn lại. CI xanh hiện tại không có nghĩa phần các bạn kia đã xong.
