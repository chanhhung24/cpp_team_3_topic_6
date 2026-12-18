# Student Finance — Quản lý tài chính cá nhân

Dự án giữa kỳ môn lập trình C++, **Topic 2: Personal Financial Management System**.
Sản phẩm là ứng dụng terminal dùng C++17, OOP, STL và lưu trữ CSV.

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
- [Báo cáo](docs/report.vi.md), [kịch bản và slide demo](docs/slides.vi.md).

## Biên dịch và chạy

Cần trình biên dịch C++17, ví dụ GCC hoặc Clang. Mở terminal tại thư mục gốc repo.

**macOS / Linux**

```sh
bash scripts/build.sh
./build/student_finance --ascii
```

**Windows / PowerShell** với `g++` (MinGW-w64) trong PATH

```powershell
./scripts/build.ps1
chcp 65001
.\build\student_finance.exe --ascii
```

Muốn biên dịch trực tiếp trên macOS/Linux, dùng lệnh sau.

```sh
mkdir -p build
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src/*.cpp -o build/student_finance
```

Hai script biên dịch ứng dụng, demo tài khoản và chạy từng executable kiểm thử.
Chọn trình biên dịch khác bằng `CXX=clang++ bash scripts/build.sh` hoặc
`./scripts/build.ps1 -Compiler clang++`.

## Sử dụng

| Mục | Chức năng |
|---|---|
| 1–2 | Xem số dư và tạo tài khoản Cash, Bank hoặc E-Wallet |
| 3–4 | Nhập thu nhập và chi tiêu bằng VND nguyên |
| 5 | Lọc theo khoảng ngày bao gồm hai đầu, danh mục hoặc tài khoản |
| 6–7 | Đặt hạn mức theo tháng/danh mục và xem mức chi. Vượt hạn mức sẽ có cảnh báo |
| 8–9 | Tạo quy tắc chi hằng tháng và mô phỏng đến ngày chọn |
| 10 | Xem thu, chi, chênh lệch và biểu đồ chi tiêu 12 tháng của một năm |
| 11 | Xuất CSV với cùng bộ lọc như mục 5 |
| 12–13 | Hoàn tác giao dịch thủ công gần nhất trong phiên hoặc lưu lại |
| 0 | Thoát. Nếu còn thay đổi chưa lưu, có thể thử lưu lại hoặc xác nhận bỏ thay đổi |

Ngày nhập theo `YYYY-MM-DD`, tháng theo `YYYY-MM`. Khoảng ngày lọc và ID tài khoản
có thể để trống. Chọn mục 0 ở danh sách danh mục lọc để lấy tất cả.

Chương trình mở `data/state.csv` mặc định và tự lưu sau mỗi thao tác thay đổi.
Dùng `--data PATH` để chọn sổ riêng và `--ascii` để vẽ bằng `#`. Xem
`--help` để đọc các tùy chọn. Nếu file trạng thái lỗi, chương trình dừng để
giữ nguyên dữ liệu. Xem [hướng dẫn phục hồi](docs/storage-format.md).

## Kiểm thử và demo

`ConsoleAppTests` kiểm tra luồng nhập qua menu, số dư, cảnh báo ngân sách,
lọc và xuất CSV, lịch định kỳ sau khi mở lại, hoàn tác, lỗi file và hết đầu vào.
Sáu bộ kiểm thử riêng tiếp tục kiểm tra nghiệp vụ từng module. Workflow CI dùng
hai script trên Windows, macOS và Linux.

Để trình bày, làm theo [kịch bản demo](docs/slides.vi.md) với đường dẫn trạng thái
riêng. Tổng số dư dự kiến là 2.800.000 VND, chi tháng 1 là 1.200.000 VND và chi
tháng 2 là 1.000.000 VND.
