# Student Finance — Quản lý tài chính cá nhân

Dự án giữa kỳ môn lập trình C++, **Topic 2: Personal Financial Management System**.
Sản phẩm dự kiến là ứng dụng terminal dùng C++17, OOP, STL và lưu trữ CSV.

## Thành viên và phân công

| Thành viên | Phần phụ trách |
|---|---|
| Chánh Hưng | Tài khoản, ledger, ownership, hoàn tác, build và tích hợp |
| Minh Huy | Ngày tháng, các loại giao dịch, danh mục và tìm/lọc |
| Tuyết Minh | Ngân sách theo danh mục/tháng và cảnh báo |
| Bảo Long | Chi định kỳ, quy tắc và mô phỏng lịch |
| Đăng Khoa | Lưu/tải trạng thái, xuất CSV và phục hồi dữ liệu |
| Văn Khánh | Menu terminal, kiểm tra đầu vào, báo cáo và biểu đồ ASCII |

## Tài liệu

- [Yêu cầu tiếng Việt và rubric](docs/requirements.vi.md), [PDF gốc](Course_Project_10Topics.pdf).
- [Kế hoạch](tasks/plan.md), [checklist tiến độ](tasks/todo.md).
- [Nhiệm vụ từng thành viên](tasks/members/README.md).
- [Hướng dẫn đóng góp](CONTRIBUTING.md), [hợp đồng module](docs/interfaces.md).
- [Định dạng lưu trữ](docs/storage-format.md).
- [Khung báo cáo](docs/report.vi.md), [khung slide](docs/slides.vi.md).

## Tiến độ hiện tại

Đã có thư viện lõi: Types/Money/Id, Account, Transaction interface và FinanceManager.
Core hỗ trợ ba loại tài khoản, ghi sổ, tính số dư, quản lý ownership và hoàn tác.
Có demo tài khoản, bộ test lõi và cấu hình CI.

Các lớp giao dịch cụ thể, Date/Query, ngân sách, lịch định kỳ, persistence và giao
diện hoàn chỉnh đang chờ triển khai theo phân công. Hiện chưa có sản phẩm terminal
đáp ứng đủ bảy chức năng; `finance_accounts_demo` chỉ minh họa phần tài khoản.

## Build và kiểm thử

Cần CMake 3.16+ và compiler C++17. Windows có thể dùng Visual Studio với thành phần
Desktop development with C++, hoặc MinGW/Ninja. Không cần thư viện C++ ngoài.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug --parallel
ctest --test-dir build -C Debug --output-on-failure
```

Chạy demo trên macOS/Linux:

```sh
./build/finance_accounts_demo
```

Windows PowerShell với generator Visual Studio:

```powershell
.\build\Debug\finance_accounts_demo.exe
```

Demo tạo Tiền mặt 500.000 VND, Ngân hàng 1.000.000 VND, Ví 0; tổng 1.500.000 VND.
CLion: mở repo như project CMake, chọn `finance_accounts_demo` hoặc `finance_core_tests`.
Có thể dùng CMake bundled của CLion nếu CMake chưa có trong PATH.

## Thêm module và kiểm tra tích hợp

Tạo file theo hợp đồng module rồi configure lại để CMake nhận source/test. Target
`student_finance` chỉ được tạo khi đủ module và src/main.cpp. Mỗi module có target
kiểm thử riêng; xem `ctest --test-dir build -N` để biết test nào đã đăng ký.

Workflow `.github/workflows/build.yml` build/test trên Windows, macOS và Linux.
CI chỉ kiểm tra các source/test hiện có, không thay cho nghiệm thu chức năng còn thiếu.
Mỗi người làm nhánh riêng, mở PR, chạy kiểm thử và bổ sung phần báo cáo của mình.
