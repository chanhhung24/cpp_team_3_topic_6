# Biên bản kiểm thử — Minh Huy

## Phạm vi

- Người phụ trách: Minh Huy. Reviewer: Chánh Hưng. Minh Huy review PR của Tuyết Minh.
- Nhánh: `feature/minh-huy-transactions`. Task MH1 (Date), MH2 (model giao dịch,
  danh mục), MH3 (filter/query), MH4 (biên bản, báo cáo).
- Không sửa core, header dùng chung hay CMake. Không tạo RecurringExpense, Budget,
  Storage hoặc UI.

## File và API

| File | Nội dung |
|---|---|
| `include/finance/Date.h`, `src/Date.cpp` | `Date(y,m,d)`, `parse`, `isLeapYear`, `daysInMonth`, `validateMonth`, getter, `str`, `monthKey`, `<`, `==`, `!=`, `<=` |
| `include/finance/TransactionModels.h`, `src/Transaction.cpp` | `TransactionRecord` (abstract), `Income` (final), `Expense` (không final), `incomeCategories`, `expenseCategories`, `isCategory` |
| `include/finance/TransactionQuery.h`, `src/TransactionQuery.cpp` | `TransactionFilter(from,to,category,accountId)`, `matches`, getter; `TransactionQuery::query` |
| `tests/MinhHuyTests.cpp` | Target CTest `minh_huy_tests`, 16 nhóm kiểm thử |

Bổ sung ngoài hợp đồng (không đổi chữ ký đã chốt): `Date::isLeapYear`,
`Date::operator!=`, `kMinYear/kMaxYear`, getter `from/to/category` của filter.

Quyết định cần nhóm xác nhận:

- `validateMonth` throw `std::invalid_argument` (giống `validateText`), không trả bool.
- Mô tả giao dịch bắt buộc có nội dung (dùng `validateText` của core).
- Filter có `from > to` bị từ chối ở constructor thay vì trả kết quả rỗng.

## Ca kiểm thử và kỳ vọng tính tay

**Date (6 nhóm)**

- Biên: 1900-01-01 và 9999-12-31 hợp lệ; 1899, 10000, năm âm bị từ chối.
- Năm nhuận: 2024, 2000 nhuận; 1900, 2023 không nhuận. 29/02/2024 và 29/02/2000
  hợp lệ; 29/02/2023, 29/02/1900, 30/02 bị từ chối.
- Cận tháng: ngày 0, 32/01, 31 của tháng 4/6/9/11; tháng 0 và 13 bị từ chối.
- Parse chặt: chỉ nhận `YYYY-MM-DD` đủ 10 ký tự. Từ chối `2024-1-05`, `2024/01/05`,
  khoảng trắng đầu/cuối, `+024-01-05`, chữ cái, `20240105`, xuống dòng.
- `validateMonth`: nhận `2024-01`, từ chối `2024-1`, `2024-13`, `1899-12`, `2024-01-01`.
- So sánh qua ranh giới tháng/năm; `str()` thêm số 0 (`2024-03-05`).

**Model giao dịch (5 nhóm + static_assert)**

- `TransactionRecord` abstract, `Expense` không final, `Transaction` có destructor ảo
  (kiểm tra lúc biên dịch).
- Danh mục: 2 loại thu, 6 loại chi, "Khác" thuộc cả hai; so khớp chính xác.
- Income signed dương, Expense signed âm; `ruleId` 0 và `period` rỗng.
- Đa hình qua `unique_ptr<Transaction>`: +300 và −100 cho tổng 200.
- Từ chối: ID/account 0 hoặc âm, tiền 0/âm, danh mục sai loại/không tồn tại, mô tả
  rỗng, chỉ khoảng trắng, có `\n` hoặc `\r`.
- Ghi vào core: ví 0 + thu 5.000.000 − chi 200.000 = **4.800.000**. Undo chi → 5.000.000,
  undo thu → 0, next ID vẫn là 3. Core từ chối ID sai và account không tồn tại.

**Query (5 nhóm)** trên 6 giao dịch ghi không theo thứ tự ngày:

| ID | Ngày | Account | Danh mục |
|---|---|---|---|
| 1 | 2024-09-05 | A | Lương |
| 2 | 2024-09-01 | A | Ăn uống |
| 3 | 2024-09-05 | B | Đi lại |
| 4 | 2024-09-10 | A | Ăn uống |
| 5 | 2024-08-31 | B | Khác |
| 6 | 2024-09-05 | A | Khác |

| Filter | Kỳ vọng |
|---|---|
| rỗng | 5, 2, 1, 3, 6, 4 |
| từ 05/09 đến 05/09 | 1, 3, 6 (cùng ngày, ID tăng) |
| từ 05/09 | 1, 3, 6, 4 |
| đến 01/09 | 5, 2 |
| 06/09–09/09, hoặc từ 2025 | rỗng |
| "Ăn uống" / "Khác" | 2, 4 / 5, 6 |
| account A / B / account không có giao dịch | 2, 1, 6, 4 / 5, 3 / rỗng |
| từ 02/09 + "Ăn uống" + A | 4 |
| "Đi lại" + A | rỗng (AND, không phải OR) |
| 05/09 sau khi undo ID 6 | 1, 3 |
| 10/09 → 01/09, account 99, account 0, danh mục lạ hoặc rỗng | bị từ chối |

## Lệnh và kết quả

Kiểm tra ngày 2026-12-02, build sạch trong thư mục mới:

- Windows 10 Pro 19045, MSVC 19.36.32532 (Visual Studio 2022), CMake 3.26.0, Ninja, Debug.
- Biên dịch với `/W4 /utf-8`: không có warning.
- `ctest -N`: 2 test đã đăng ký, `finance_core_tests` và `minh_huy_tests`.
- CTest: 2/2 vượt qua. `minh_huy_tests` in PASS cho cả 16 nhóm.

```powershell
& "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -SkipAutomaticLocation
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
.\build\minh_huy_tests.exe
```

Chưa kiểm tra trên macOS và chưa có kết quả CI cho nhánh này.

## Việc còn chờ

- Mở PR, chờ CI (Windows/macOS/Linux) và review của Chánh Hưng. PR: —.
- Nhóm xác nhận ba quyết định ở phần "File và API".
- Review PR của Tuyết Minh khi có.
- Bảo Long kế thừa `Expense` cho `RecurringExpense`; Đăng Khoa và Văn Khánh dùng
  `Date::parse`, `isCategory`, `TransactionFilter` khi load/export/nhập liệu.
