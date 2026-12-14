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

## Biên dịch và kiểm thử

Cần trình biên dịch hỗ trợ C++17: GCC (`g++`) hoặc Clang (`clang++`). Trên Windows,
có thể dùng GCC từ MinGW-w64 và mở PowerShell với `g++` trong PATH. Không cần thư
viện ngoài hoặc công cụ quản lý build. Các lệnh bên dưới chạy tại thư mục gốc repo.

Ví dụ biên dịch phần lõi hiện có trên macOS/Linux:

```sh
mkdir -p build
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src/Types.cpp src/Account.cpp src/FinanceManager.cpp examples/accounts_demo.cpp -o build/finance_accounts_demo
./build/finance_accounts_demo
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src/Types.cpp src/Account.cpp src/FinanceManager.cpp tests/FinanceCoreTests.cpp -o build/FinanceCoreTests
./build/FinanceCoreTests
```

Windows PowerShell dùng cùng lệnh biên dịch, thêm đuôi `.exe` cho file đầu ra và
chạy bằng `.\build\FinanceCoreTests.exe` hoặc `.\build\finance_accounts_demo.exe`.
Tạo thư mục bằng `New-Item -ItemType Directory -Force build`.

## Chạy toàn bộ phần đã có

Để tránh gõ lại các lệnh, có hai script tùy chọn. Chúng chỉ gọi trực tiếp compiler
cho từng executable, sau đó chạy từng file test; không cần học công cụ build khác.

```sh
bash scripts/build.sh
# Dùng Clang nếu muốn:
CXX=clang++ bash scripts/build.sh
```

Windows PowerShell:

```powershell
./scripts/build.ps1
# Chỉ định compiler khác nếu đã cài:
./scripts/build.ps1 -Compiler clang++
```

Mỗi `tests/*Tests.cpp` có `main()` riêng, biên dịch thành `build/<TênFile>`
(Windows có `.exe`). Script dừng khi compiler hoặc test thất bại. Danh sách source
là `src/*.cpp` trừ `src/main.cpp`; mỗi executable chỉ chứa một hàm main. Khi có
`src/main.cpp`, script biên dịch thêm `student_finance`; hiện file này chưa có.
Không dùng file thực thi cũ để kết luận một lần biên dịch bị lỗi đã thành công.

Demo tài khoản tạo tổng 1.500.000 VND. Đối với module trên nhánh riêng, chạy tại
nhánh chứa đầy đủ dependency hoặc tích hợp dependency qua PR trước. Thiếu header
của nhánh khác phải báo rõ, không tạo bản mô phỏng để báo test đã vượt qua.

Workflow `.github/workflows/build.yml` dùng các lệnh biên dịch trực tiếp trên
Windows, macOS và Linux. Kết quả workflow cũ không xác nhận cấu hình mới; xem lần
chạy thực tế sau khi push. Mỗi thành viên chạy lại test liên quan trước khi mở PR.
