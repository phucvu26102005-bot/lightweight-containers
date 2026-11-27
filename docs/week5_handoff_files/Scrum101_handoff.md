# SCRUM-101 — Documentation Hygiene and Fixture Fixes

## Kết quả

| Sub-task | Commit | Kết quả |
|---|---|---|
| 4.1 — setupc1 idempotent (F6) | `77e438b` | PASS: chạy `setupc1` hai lần liên tiếp trên cùng `fs.img`; `roottest` và `ctest` đều kết thúc 0 failures. Log: [`F6_setupc1_idempotent.txt`](../test_evidence/F6_setupc1_idempotent.txt). |
| 4.2 — Khôi phục handoff (F8) | `0ca8590` | PASS: `Scrum93_handoff.md` là PID namespace, khôi phục từ `5a26be7`; `Scrum96_handoff.md` giữ nội dung container-run. |
| 4.3 — Số liệu và container-run | `2c4ccbc` | PASS: số liệu tuần 4 được ghi là 14/16 PASS (87,5%), 1 PARTIAL PASS, 1 BLOCKED; container-run S1–S10 PASS. |
| 4.4 — Đồng bộ docs/code (F7) | `2dd3167` | PASS: tên helper, trạng thái CPU quota, lifecycle, FD và kết quả tuần 5 đã đối chiếu code/evidence. |
| 4.5 — clang-format (F9) | `8f0e19c` | PASS: đã format cả `cpuovershoot.c` và các test mới liên quan; `git clang-format` không còn đề xuất thay đổi trên phạm vi mục tiêu; kiểm tra token sau khi bỏ whitespace không có thay đổi hành vi. |

## Bảng đối chiếu handoff SCRUM-92 đến SCRUM-97

Hash được kiểm tra bằng `git cat-file -t`; các hash dưới đây trả về `commit`. Task được xác định bằng nội dung handoff và subject của commit.

| File | Nội dung thực | Task đúng | Hash xác nhận | Trạng thái |
|---|---|---|---|---|
| `Scrum92_handoff.md` | Container root isolation / F1 | SCRUM-92 — Root Isolation | `64af7a0` — `fix: Implement fix` | Khớp; hash tồn tại và thuộc triển khai root isolation. |
| `Scrum93_handoff.md` | PID namespace | SCRUM-93 — Virtual PID Namespace | `f3beffb` — `feat: Implement virtual PID data structures`; nội dung phục hồi tại `5a26be7` | Khớp sau phục hồi. Commit `ec20c0d`, `62bd5df` và `5a26be7` cũng được liệt kê trong handoff PID namespace. |
| `Scrum94_handoff.md` | Memory quota enforcement | SCRUM-94 — Memory Quota | `e3a7fc7` — `SCRUM-94: Prevent overflow in memory quota reservation` | Khớp; hash tồn tại. |
| `Scrum95_handoff.md` | CPU quota runtime, safety và locking | SCRUM-95 — CPU Quota | `89210d3` — `SCRUM-95: Implement runtime-based CPU quota accounting` | Khớp; hash tồn tại. |
| `Scrum96_handoff.md` | User-space container-run, S1–S10 | SCRUM-96 — Container Run Tool | `1f2d682`, `fb0ff5c`, `848a066` | Khớp; cả ba commit tồn tại và được handoff SCRUM-96 ghi nhận. |
| `Scrum97_handoff.md` | Tích hợp và regression tuần 4 | SCRUM-97 — Integration and Regression | `6cd8647` — `SCRUM-97: Finalize week 4 integration and technical documentation` | Khớp; hash tồn tại. |

Lịch sử cho thấy `Scrum96_handoff.md` từng chứa nội dung PID namespace ở `5a26be7`. Nội dung đó được khôi phục nguyên văn về `Scrum93_handoff.md`, chỉ đổi tiêu đề SCRUM96 thành SCRUM-93. Bản Scrum93 bị đặt nhầm trước khi sửa là bản nháp SCRUM-96; các tiêu chí, sub-task, demo S1–S10 và kết quả đã được đối chiếu với bản Scrum96 đầy đủ hiện hành, không có thông tin SCRUM-96 riêng nào bị bỏ khỏi handoff đúng.

## Tên hàm tài liệu và code (F7)

| Tên cũ trong tài liệu | Tên trong code | Vị trí đã sửa |
|---|---|---|
| `kcontainer_reserve_pages()` | `container_reserve_pages()` tại `kernel/proc.c:153` | `docs/week4_handoff_files/Scrum96_handoff.md:55` (S6); `Week4_Integrated_Handoff.md:65`. |
| `kcontainer_release_pages()` | `container_release_pages()` tại `kernel/proc.c:177` | `docs/week4_handoff_files/Week4_Integrated_Handoff.md:66`. |

Kiểm tra `rg` trên tài liệu sau khi sửa không còn hai tên helper sai. Phần CPU quota ban đầu trong `cpu_quota_design.md` được đánh dấu là thiết kế lịch sử; mục 11–12 mô tả runtime accounting hiện hành. Mốc overshoot 3.000.000 được giữ là mốc tham chiếu, không ghi thành cận cứng: log SCRUM-99.6 có một lượt đạt 3.001.804. SCRUM-99.3 vẫn chưa triển khai.

## Tài liệu đã cập nhật và nguồn xác nhận

| File | Trước | Sau | Nguồn xác nhận |
|---|---|---|---|
| `user/setupc1.c` | `mkdir("/c1")` thất bại khi thư mục đã tồn tại | `stat()` chấp nhận `/c1` nếu là `T_DIR`; từ chối loại file khác; fixture files mở với `O_TRUNC` | Code `user/setupc1.c`; runtime log F6. |
| `Scrum93_handoff.md` | Chứa bản nháp container-run | PID namespace, lấy từ lịch sử `5a26be7` | Git history của handoff và các commit PID namespace trong log. |
| `Week4_Integrated_Handoff.md` | Tóm tắt sai 15/16 và tỷ lệ 93,75% | 14/16 PASS, 87,5%, 1 PARTIAL và 1 BLOCKED | Ma trận tại `cded322`, mục 5: T12 PARTIAL, T15 BLOCKED; đếm 14 PASS. |
| `Week4_Progress_Report.md` | Container-run còn ghi chưa xác nhận | SCRUM-96 S1–S10 PASS | `Scrum96_handoff.md`, `1f2d682`, `fb0ff5c`, `848a066`. |
| `integration_test_matrix.md` | Chưa có ghi chú tách kết quả lịch sử tuần 4 | Bổ sung mục 6 ghi riêng thống kê tuần 4 và SCRUM-96 S1–S10 | Ma trận lịch sử `cded322`; handoff SCRUM-96 và log demo. |
| `Scrum96_handoff.md`, `Week4_Integrated_Handoff.md` | Sai tiền tố `kcontainer_` ở tên memory helper; mô tả reserve cũ | Đồng bộ tên helper và hành vi overflow/underflow theo code | `kernel/proc.c:153`, `kernel/proc.c:177`; F7. |
| `architecture_week4.md` | Thiếu lifecycle, cleanup, FD launcher; container-run chưa xác nhận | Thêm `cont_destroy`, reuse, cleanup, `-k`, `-d`, `-l`, FD user-space và kết quả tuần 5 | `kernel/proc.c`, `user/container-run.c`, Scrum98/SCRUM-99/SCRUM-100 handoffs và evidence. |
| `kernel/proc.c`, `user/cpuovershoot.c`, `user/cpusleeptest.c`, `user/fdprobe.c`, `user/memfaulttest.c`, `user/memhog.c` | Các dòng mới chưa theo clang-format | Chỉ định dạng diff kể từ `d72e9d1` theo `.clang-format` | `git clang-format --diff d72e9d1` trả “clang-format did not modify any files”; đối chiếu token không whitespace PASS. |

## Kiểm thử

- Sau `make clean && make`, tạo filesystem mới bằng `make fs.img`. Trên cùng ảnh filesystem, khởi động lại QEMU và chạy riêng từng lệnh: `setupc1`, `setupc1`, `roottest`, `ctest`. Hai lần setup đều in `PASS: /c1 root fixture ready`; `roottest` kết thúc `ROOT TEST FINISHED: 0 failures`; `ctest` kết thúc `Container Test Finished: 0 failures`. Log: [`F6_setupc1_idempotent.txt`](../test_evidence/F6_setupc1_idempotent.txt).
- Sau clang-format, `make clean && make` và `make fs.img` thành công. Chạy `ctest` trong QEMU, kết thúc `Container Test Finished: 0 failures`. Log: [`F9_clean_build_ctest.txt`](../test_evidence/F9_clean_build_ctest.txt).
- `git diff -w` vẫn hiển thị một số thay đổi do clang-format đổi chỗ xuống dòng. So sánh luồng ký tự sau khi loại bỏ toàn bộ whitespace giữa từng file trước/sau xác nhận token giống nhau, nên khác biệt chỉ là whitespace. `git clang-format --diff d72e9d1` hiện không đề xuất chỉnh sửa thêm.

## Chưa xác nhận và giới hạn

- Thống kê 14/16 là kết quả tích lũy tuần 4 tại `cded322`. Ma trận hiện tại chứa cập nhật tuần 5 (T09, T12, T15); mục 6 nêu rõ không dùng các kết quả tuần 5 thay cho thống kê lịch sử tuần 4.
- T09 physical OOM ở SCRUM-100 còn INCONCLUSIVE; không có bằng chứng allocator trực tiếp. T12 vẫn là soft quota và mốc 3.000.000 chưa được chứng minh là cận trên. SCRUM-99.3 chưa triển khai.
- Các hạng mục 2.3, 2.5 và Task 5 chưa làm, đúng theo giới hạn được ghi trong `architecture_week4.md`.
- DEFECT-01 không tái hiện trong các lượt QEMU riêng lệnh trên. Không có nguyên nhân nào được suy đoán.
- Không khôi phục lại nội dung PID từ `Scrum93_handoff.md` sai vị trí theo kiểu giữ nguyên bản nháp trạng thái cũ; nội dung SCRUM-96 tương ứng đã được đối chiếu và bảo toàn trong `Scrum96_handoff.md` hiện hành.
