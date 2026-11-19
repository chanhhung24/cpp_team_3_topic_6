# Student Finance — Topic 2, nhóm 6 người

**Trạng thái hiện tại: chỉ có phần Chánh Hưng và nền tảng dùng chung.** Theo yêu
cầu của Chánh Hưng, bản triển khai đầy đủ trước đó đã được lược bỏ; không lưu một
bản đầy đủ trong thư mục tham khảo. Các module của năm thành viên khác chưa được
triển khai. Repo chưa phải ứng dụng hoàn chỉnh đáp ứng toàn bộ Topic 2.

Nhóm: **Chánh Hưng, Minh Huy, Tuyết Minh, Bảo Long, Đăng Khoa, Văn Khánh**.
Nguồn yêu cầu: [PDF](Course_Project_10Topics.pdf), [bản dịch tiếng Việt](docs/requirements.vi.md).

## Bắt đầu làm việc

- [Hướng dẫn AI agent](AGENTS.md).
- [Chọn file theo tên thành viên](tasks/members/README.md): có prompt để agent bắt đầu.
- [Kế hoạch 3–4 tuần](tasks/plan.md), [checklist đúng trạng thái](tasks/todo.md).
- [Hợp đồng giao tiếp module](docs/interfaces.md): đọc trước khi viết code.
- [Định dạng lưu trữ dự kiến](docs/storage-format.md).
- [Khung báo cáo](docs/report.vi.md), [khung slide](docs/slides.vi.md).

Nếu công cụ không tự đọc hướng dẫn, dùng prompt trong file cá nhân. Ví dụ:

```text
Tôi là Minh Huy. Đọc AGENTS.md, tasks/members/README.md,
docs/interfaces.md và tasks/members/minh-huy.md. Thực hiện các task còn mở
của riêng tôi, không triển khai phần các thành viên khác.
```

## Đã giữ lại

- C++17, CMake, warning flags, workflow CI và template PR.
- Types/Money/Id, kiểm tra tràn số và văn bản một dòng.
- Account: Cash, Bank, E-Wallet; số dư ban đầu, tra tài khoản và tổng số dư.
- FinanceManager: sở hữu giao dịch qua interface, ghi sổ, số dư, stack hoàn tác và
  ranh giới ghi một đợt giao dịch nguyên vẹn. Không có thuật toán lập lịch.
- Transaction: **interface trừu tượng**, chưa có các lớp giao dịch nghiệp vụ.
- Demo tài khoản đơn giản và test lõi của Chánh Hưng. Test double không có xử lý
  ngày/danh mục/lịch, không phải tính năng giao dịch của sản phẩm.

## Chưa có — thành viên cần làm

| Thành viên | Phần triển khai từ đầu |
|---|---|
| Minh Huy | Date, mô hình giao dịch thực, danh mục, lọc/tìm giao dịch. |
| Tuyết Minh | Budget/BudgetService, tổng chi theo danh mục/tháng và cảnh báo. |
| Bảo Long | RecurringExpense/Rule/Scheduler, sinh kỳ đến hạn và chống trùng. |
| Đăng Khoa | FinanceStorage, lưu/tải đầy đủ, export CSV và phục hồi. |
| Văn Khánh | InputHelper/ConsoleApp/ReportService, menu, ASCII và demo cuối. |

Các file đó không được thay bằng stub báo thành công; agent của từng người tạo
module và test riêng theo hợp đồng. Chánh Hưng tích hợp, không viết thay module.

## Build và kiểm tra phần hiện có

Cần CMake 3.16+ và compiler C++17. Windows dùng Visual Studio có thành phần Desktop
development with C++, hoặc MinGW/Ninja. Không cần thư viện C++ ngoài.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug --parallel
ctest --test-dir build -C Debug --output-on-failure
```

macOS/Linux:

```sh
./build/finance_accounts_demo
```

Windows PowerShell, generator Visual Studio:

```powershell
.\build\Debug\finance_accounts_demo.exe
```

Demo chỉ tạo ba tài khoản và in tổng số dư **1.500.000 VND**, không có menu thu/chi.
CLion: mở repo như project CMake, chọn target `finance_accounts_demo` hoặc
`finance_core_tests`. Nếu CMake chưa có trong PATH, dùng CMake bundled của CLion.

CMake luôn build phần lõi. Khi thành viên thêm file theo danh sách hợp đồng,
configure lại để CMake nhận source/test. Target `student_finance` chỉ xuất hiện khi
đủ module và `src/main.cpp`; hiện chưa có target này. Không chạy executable cũ từ
bản build trước. Bộ test hiện tại là `finance_core_tests`, không còn `finance_tests`.

## Nghiệm thu

Phần Chánh Hưng: build Debug trên macOS, kiểm tra tài khoản, ghi sổ/hoàn tác,
validation, batch atomic, tràn số và RAII. Đây không phải chứng nhận đã đạt 7 yêu
cầu của cả dự án. CI Windows/macOS/Linux chỉ kiểm tra source/test có thật tại thời
điểm chạy; job xanh khi mới có lõi không có nghĩa các module khác đã xong.

Mỗi người dùng tài khoản riêng, nhánh riêng và PR có review. Không push trực tiếp
main, không tạo commit giả. Trước khi người khác pull, cần đưa thay đổi local lên
nhánh chung qua PR. Chưa xác nhận GitHub/Windows/đóng góp cá nhân khi chưa có minh chứng.
