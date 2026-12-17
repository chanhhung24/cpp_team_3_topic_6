# Báo cáo kiểm tra và review — Đăng Khoa

## Thông tin chung
* **Người phụ trách:** Đăng Khoa
* **Nhánh:** `feature/dang-khoa-storage`
* **Nhiệm vụ:** Lưu/tải trạng thái, xuất CSV và phục hồi dữ liệu (CSV, persistence/export, phục hồi)
* **Pull Request:** PR #8 (`Create DangKhoaTests.cpp`), đã chuyển sang Ready for review và merge vào `main` (commit `85fb782`)

## API và file thay đổi
* **Mã nguồn / header:** `FinanceStorage.h`, `FinanceStorage.cpp` (`exportTransactions`, `formatExportCsvV1`, `validateExportTarget`, `writeAtomicLfFile`)
* **Kiểm thử:** `DangKhoaTests.cpp` (đối chiếu bảng phân công: `tests/DangKhoaTests.cpp`)

## Ca kiểm thử và kỳ vọng tính tay
* **Ghi và cập nhật trạng thái:** Ghi nội dung `v1`, sau đó ghi đè `v2` bằng `writeAtomicLfFile` (`maintainBackup = true`, `protectedStatePath = {}`) -> file đích chứa nội dung `v2`, file `.bak` tồn tại và giữ bản `v1`.
* **Chặn ghi đè `.bak` khi thiếu file chính:** Xóa file chính khi đang có `.bak`, gọi `writeAtomicLfFile` ghi dữ liệu mới -> ném `StorageError` (`blockedOverwriteBackup = true`), giữ nguyên nội dung `v1` trong `.bak`.
* **Chặn ghi khi `.tmp` là thư mục:** Khôi phục file chính từ `.bak`, tạo thư mục tại đường dẫn `tmpFile`, gọi `writeAtomicLfFile` -> ném `StorageError` (`blockedTmpDir = true`), giữ nguyên trạng thái file chính.
* **Chặn xuất CSV trùng hoặc là alias của file state:** Gọi `validateExportTarget` với đường dẫn trùng file state hoặc alias (ví dụ `temp.path() / "." / "state.csv"`) -> ném `StorageError` (`blockedExact = true`, `blockedAlias = true`).
* **Xuất CSV hợp lệ:** Gọi `validateExportTarget` + `writeAtomicLfFile` -> file xuất có header 10 cột (`id,date,type,amount_vnd,account_id,account_name,category,description,rule_id,period`), chứa dữ liệu định dạng (ví dụ `"Bun cha, trua"`), và file state không bị thay đổi.

## Lệnh, kết quả và môi trường
* **CI GitHub Actions (`Build and test C++`):** Build #46 và #47 đạt toàn bộ **6/6 checks passed** trên PR #8 trước khi merge vào `main`.
* **Compiler / OS:**
  * Môi trường CI: đã vượt qua 6/6 checks trên PR #8; điền chi tiết OS/compiler theo log workflow nếu cần.
  * Môi trường local: chưa ghi nhận kết quả chạy tay riêng trên máy cá nhân; khi chạy local thực tế (theo hướng dẫn repo dùng `bash scripts/build.sh` hoặc `./scripts/build.ps1`), chỉ điền OS, compiler và lệnh/kết quả sau khi đã chạy xong.

## Dependency còn chờ và review vòng
* **Dependency còn chờ:** Đã hoàn thành phần lưu/tải trạng thái, xuất CSV, phục hồi dữ liệu và unit test độc lập; cần phối hợp với phần lõi/tích hợp chung (liên quan đến `full-state round trip` và tích hợp các module trên `main`).
* **Review vòng (`Đăng Khoa -> Văn Khánh`):** Đã đối chiếu biên bản của Văn Khánh (`InputHelper.h/.cpp`, `ReportService.h/.cpp`, `tests/VanKhanhTests.cpp`, PR #4 trên `feature/van-khanh-console` đạt 6/6 CI và phần `ConsoleApp.h/.cpp` / `src/main.cpp` chờ tích hợp sau khi các module vào `main`). Chưa ghi nhận thao tác tự chạy/review code trực tiếp cho Văn Khánh; nếu có kiểm tra thực tế và góp ý/approve trên PR của Văn Khánh thì bổ sung kết quả thực tế sau khi làm.

## Checklist
* [x] Hoàn thiện lưu/tải trạng thái, xuất CSV và phục hồi dữ liệu.
* [x] Sửa `protectedStatePath` trong `DangKhoaTests.cpp` để tránh `StorageError` ngoài ý muốn.
* [x] Vượt qua 6/6 checks trên CI và merge PR #8 vào `main`.
* [ ] Hoàn tất kiểm tra/review thực tế cho Văn Khánh và phối hợp tích hợp `full-state round trip` khi ghép nối toàn hệ thống.
