# SCRUM98 — Task 1: Container Lifecycle / cont_destroy and Slot Reuse

Ngày hoàn tất: 2026-11-25. Phạm vi handoff này chỉ gồm SCRUM98 Task 1.

## 1. Trạng thái từng sub-task

| Sub-task | Trạng thái | Commit | Kết quả |
|---|---|---|---|
| 1.1 Record D13/D14 | Hoàn tất | `c09a8ce` | Thiết kế lifecycle và tương tác lock/root reference tại `docs/container_lifecycle_design.md`. |
| 1.2 Implement `cont_destroy` | Hoàn tất | `bedef4a` | Syscall 32; kiểm tra host, slot, tiến trình và pages; giải phóng root ngoài container lock. Clean build, ctest, forktest, usertests -q đều đạt. |
| 1.3 `container-run` cleanup | Hoàn tất | `50dc51f` | Mặc định tự dọn trong thời hạn 10 tick; hỗ trợ `-k`, `-d`, số slot trống; guide và S10 cập nhật. |
| 1.4 T15 lifecycle tests | Hoàn tất | `ebf7075` | `lifetest`: 8 nhóm PASS, gồm 100 vòng lặp; không panic do inode cạn. |
| 1.5 Regression/evidence | Hoàn tất | `dffd5e9` | Log thật tại `docs/test_evidence/T15_container_lifecycle.txt` và `T15_full_transcript.log`; bổ sung cleanup root cho `multi_ctest`. |

Commit tài liệu bổ sung sau khi đối chiếu transcript: `a39677c` —
`docs: Record SCRUM98 S10 result` (đồng bộ trạng thái S10 thành PASS).

## 2. Files đã thay đổi

- `docs/container_lifecycle_design.md`
- `kernel/proc.c`, `kernel/defs.h`
- `kernel/syscall.h`, `kernel/syscall.c`, `kernel/sysproc.c`
- `user/user.h`, `user/usys.pl`, `user/container-run.c`, `user/lifetest.c`, `user/multi_ctest.c`
- `Makefile`
- `docs/container_run_guide.md`
- `docs/week4_handoff_files/Scrum96_handoff.md` (chỉ cập nhật kịch bản S10 dùng `-k`)
- `docs/integration_test_matrix.md`
- `docs/test_evidence/T15_container_lifecycle.txt`, `docs/test_evidence/T15_full_transcript.log`

## 3. Quyết định và xác nhận kỹ thuật

- `SYS_cont_set_mem` là 31; syscall mới dùng số 32.
- `kcontainer_destroy(id)` chỉ nhận ID 1..7 và host caller. Dưới `c->lock`, hàm từ chối inactive, `proc_count != 0` hoặc `pages_used != 0`; sau đó tách `root`, đánh dấu inactive, đặt `root = 0`, xóa quotas về mặc định và đóng `next_virtual_pid`. `iput(root)` chạy trong transaction sau khi nhả lock.
- `proc_count` chỉ giảm khi `freeproc()` reap zombie; do đó destroy từ chối cả zombie chưa được wait.
- `cont_enter` tăng `proc_count` trong lúc giữ container lock trước khi nhả con trỏ root; destroy không thể iput root trong khoảng trước `idup`. `cont_setroot`, create và destroy tuần tự hóa trên cùng slot lock.
- Kiểm tra tham chiếu: `kcontainer_setroot` nhận tham chiếu `namei()` và chuyển quyền cho slot khi thành công; khi thất bại, `sys_cont_setroot` iput tham chiếu. `cont_enter` idup root hai lần cho `p->root`/`p->cwd`; fork idup cả hai; `kexit` iput cả hai; `namex` idup/iput lookup tạm. Khi `proc_count` về 0 sau reap, không còn process reference; destroy iput tham chiếu cấu hình còn lại.
- Slot mới được `kcontainer_create()` khởi tạo lại hoàn toàn: root unset, quota mặc định, pages 0 và virtual PID kế tiếp là 1.
- `cont_info()` không xuất cờ root-set. T15 kiểm tra root unset gián tiếp bằng cách xác nhận `cont_enter` thất bại trước `cont_setroot`.
- `container-run -i` giữ cú pháp cũ; chỉ dùng được khi PID 1 của namespace còn sống. `-i` cũng theo chính sách tự dọn mặc định sau command; thêm `-k` để giữ slot.
- Code ban đầu có initializer sai cú pháp `[SYS_sysinfo] sys_sysinfo`; đã sửa thành `[SYS_sysinfo] = sys_sysinfo` trong commit syscall để file đăng ký syscall biên dịch được.
- `multi_ctest` trước đó unlink hai thư mục root mà không hủy container, để lại inode orphan đến reboot. Test hiện hủy hai container rỗng trước unlink; lần chạy lại qua và reboot kế tiếp không còn cảnh báo orphan.

## 4. Kiểm thử

Kết quả và output có trong `docs/test_evidence/T15_container_lifecycle.txt`; transcript lệnh/console đầy đủ tại `docs/test_evidence/T15_full_transcript.log`.

| Ca | Kết quả |
|---|---|
| `make clean`, `make` | PASS |
| `lifetest` (a–g, gồm 100 chu kỳ) | PASS, 0 failures |
| `forktest` | PASS |
| `usertests -q` | PASS, `ALL TESTS PASSED` |
| `ctest`, `ptest_neg`, `roottest`, `memquotatest`, `pidns_test`, `multi_ctest` | PASS, 0 failures |
| container-run S1–S10 | PASS; S10 lấp đủ 7 slot, lần tạo thứ 8 bị từ chối, `-l` báo 0/7; `-d` thành công |
| reboot sau lần chạy `multi_ctest` cuối | PASS; không thấy lại orphan inode |

Đã thấy `ireclaim: orphaned inode 54/55` ở reboot sau lần chạy `multi_ctest` cũ trước khi bổ sung cleanup. Root cause là hai container còn giữ root reference khi test unlink fixture; đã sửa và xác nhận không còn cảnh báo ở reboot sau lần chạy mới.

## 5. Giới hạn còn lại và điểm cần theo dõi

- `container-run` chỉ chờ khoảng 10 tick. Nếu child để lại tiến trình chưa thoát hoặc accounting pages khác 0, chương trình in cảnh báo và giữ container; quản trị viên cần dùng `-l` rồi xử lý/hủy bằng `-d` khi slot rỗng.
- T15 kiểm tra thứ tự các thao tác destroy/enter/setroot qua lock và test từ chối khi tiến trình sống/zombie; chưa có stress test chạy các syscall đồng thời trên nhiều hart.
- CPU benchmark có biến thiên giữa các lần chạy; tiêu chí ở đây là lệnh chạy, cleanup và quota test cũ không hồi quy.
- DEFECT-01 (nhập console làm gián đoạn QEMU) không tái hiện trong các lượt nhập lệnh này; không suy luận nguyên nhân.

## 6. Lưu ý cho Task 3.3 khi sửa `container-run.c`

- Giữ helper `cleanup_container()` nhỏ, chỉ gọi sau khi parent đã `wait()`/reap child. Không gọi `cont_destroy` khi `proc_count` còn khác 0; giữ giới hạn chờ để CLI không treo.
- `-k` phải tiếp tục vô hiệu hóa tự hủy cho cả lệnh chạy root mới và `-i`; S10 dựa vào hành vi này để lấp slot.
- `-d <id>` là thao tác riêng; kernel là nguồn quyết định cuối về active/proc/pages. Giữ thông báo lỗi phân biệt inactive với container chưa rỗng.
- Không đổi ý nghĩa `-i`: PID 1 phải còn sống. `cont_info` không cho biết namespace PID kế tiếp, vì vậy `cont_enter` trong child vẫn là kiểm tra có thẩm quyền.
- `-l` đếm slot 1..7; `cont_info` trả lỗi cho slot inactive, nên lỗi lookup ở các ID này biểu thị slot trống.
