# SCRUM-109 — Rà soát tích hợp tuần 6

## Phạm vi và snapshot

- Nhánh review: `feat/scrum-109-integration`, tách từ snapshot hiện tại của `main` tại merge commit `69f1533`.
- Mốc tuần 6: `0adebd5` (`docs: prepare SCRUM-106 benchmark environment`). Đã đọc các handoff tuần 6 và đối chiếu lịch sử commit đến snapshot tích hợp.
- Cây Git ban đầu không có thay đổi tracked; các file untracked ở thư mục gốc được giữ nguyên và không đưa vào commit.
- Merge commit `69f1533` có hai parent: dòng `feat/scrum-107-integration` (bao gồm SCRUM-106/107 và nền SCRUM-99/100) cùng `880c215` (`SCRUM-103-105: Add regression and validation evidence`). Trạng thái sau merge không có conflict marker hay thay đổi tracked chưa commit.
- Không tìm thấy commit, handoff hoặc tài liệu SCRUM-108 trong refs/lịch sử hiện có. Vì vậy SCRUM-108 chưa thể được xác nhận trong review này; cần bổ sung snapshot/evidence của hạng mục đó để kết luận.

## Đối chiếu mã nguồn và giao diện

| Thành phần | Kết quả rà soát |
|---|---|
| Syscall container | `cont_create`=24, `cont_enter`=25, `cont_info`=26, `cont_setroot`=29, `cont_set_cpu`=30, `cont_set_mem`=31, `cont_destroy`=32; số hiệu, dispatch kernel và stub user khớp nhau. |
| Lifecycle | `cont_destroy(id)` chỉ hủy container active từ host khi `proc_count == 0` và `pages_used == 0`; `container-run` dọn mặc định, hỗ trợ giữ bằng `-k`, hủy bằng `-d`, tái sử dụng slot. |
| PID namespace | `getpid`, `fork`, `wait`, `kill` dùng PID nhìn thấy theo namespace; PID 1 đóng namespace khi thoát. `pidns_test` trong QEMU đạt. |
| Quota | Memory quota tính trang vật lý và các đường eager/lazy allocation, fork, exec được kiểm tra; CPU quota là soft quota theo runtime, không được mô tả như cận cứng. |
| FD | `container-run` đóng descriptor 3..`NOFILE-1` sau `cont_enter()` và trước `exec()`, giữ FD 0–2. Phạm vi là workload qua launcher; không phải FD isolation toàn kernel. |

## Trạng thái kiểm thử tuần 6

- **SCRUM-104 / T09:** PASS trong phạm vi M01–M04: 4/4 ca, 12/12 lượt có `kalloc() == 0` từ đúng worker, stack/call path được giải mã, rollback/reap và host recovery đạt. Các dạng physical OOM khác chưa được thử riêng.
- **SCRUM-105 / T12:** 45/45 lượt hợp lệ; đỉnh overshoot quan sát 2.988.863, 0/45 vượt mốc tham chiếu D15. F3 đạt 6/6 phiên, đỉnh 7 tick trong ngưỡng 40. Mốc D15 chưa được chứng minh là cận cứng.
- **SCRUM-106:** benchmark 5 lượt/kernel cho CPU, memory và process đã được ghi. Kết quả không đo chi phí trực tiếp PID translation; không kết luận overhead PID namespace.
- **SCRUM-107:** đã có build/regression và handoff theo lịch sử. Ghi chú T09 cũ được chú thích là trạng thái trước SCRUM-104.
- **SCRUM-108:** không có nguồn trong snapshot kiểm tra; chưa xác minh.

## Sửa lệch tài liệu

- `container_run_design.md` và `container_run_guide.md` từng nói không có `cont_destroy`; đã đồng bộ với syscall/lifecycle hiện tại và các cờ launcher.
- `pid_namespace_design.md` từng để trạng thái “not implemented” như hiện hành; đã đánh dấu phần đó là khảo sát lịch sử và dẫn tới mục triển khai SCRUM96.
- `integration_test_matrix.md` từng giữ T09 ở PARTIAL sau SCRUM-104; đã phân biệt lần chạy SCRUM-103 với kết quả T09 hiện tại và liên kết trace/handoff.
- `Scrum107_handoff.md` có ghi chú bổ sung rằng kết quả T09/ma trận trong handoff đó phản ánh thời điểm trước SCRUM-104.

Không phát hiện xung đột mã nguồn trong snapshot tích hợp; các thay đổi của SCRUM-109 tập trung vào đồng bộ tài liệu và bằng chứng review/build. Không sửa code kernel hoặc chương trình user.

## Build và smoke test

`make clean && make -j8 CPUS=3 kernel/kernel fs.img` hoàn tất với `BUILD_EXIT=0`. Makefile cấu hình QEMU `virt`, 3 hart, 128 MiB; filesystem có 4000 blocks và chứa các user binaries.

QEMU smoke trên đúng kernel/image build đạt:

- `test_sysinfo` — PASS.
- `fdprobe launch closed` — `FDPROBE_RESULT expected=closed status=PASS`; FD 0–2 hoạt động.
- `lifetest` — 100 chu kỳ create/enter/exit/destroy và các ca destroy khác, 0 failures.
- `pidns_test` — T03, 0 failures.
- `memquotetest` — 0 failures.
- `roottest` — 0 failures.
- Shell host trả `HOST_OK` sau các bài test.

Transcript đầy đủ: [`week7_integration_build.txt`](week7_integration_build.txt).

## Kiểm tra repository

- `git diff --check`: đạt.
- Build artifacts (`kernel/kernel`, object files, `fs.img`, user binaries) không được stage.
- Nhánh hiện tại là `feat/scrum-109-integration`; `main` không được checkout để sửa, không merge và không push.
- Commit review dùng tiền tố `docs:` theo mẫu lịch sử; không dùng tiền tố `codex/`.
