# SCRUM-106 — Benchmark overhead tuần 6

## Mục tiêu và phạm vi

So sánh kernel baseline tuần 3 tại `0718ae5f611454de4d4ace36239ddfad8b293dc0` với kernel tích hợp tại `006f1273bd3a8e902f84e4eeb348acaec4c09dc4`. Mỗi phiên bản được build trong worktree riêng, không dùng chung object hoặc disk image. Baseline tạm chuẩn hóa `FSSIZE` từ 2000 lên 4000 blocks để khớp kernel tích hợp; thay đổi chỉ nằm trong worktree tạm và không làm thay đổi commit baseline.

## Cấu hình và phương pháp

- Cùng host, QEMU 10.2.1, machine `virt`, RAM 128 MiB, 3 harts, `-bios none`, `-nographic`, virtio-mmio và disk riêng từng worktree.
- Cùng toolchain RISC-V và build flags của Makefile. Mỗi kernel chạy `make clean && make -j2 && make fs.img`.
- Năm boot mới cho mỗi kernel, chạy xen kẽ baseline/integrated; trong mỗi boot chạy `bench_cpu`, `bench_mem`, `bench_proc`.
- `bench_cpu`: 100 ticks. `bench_mem`: cấp phát/chạm/thu hồi 32 trang (131072 bytes). `bench_proc`: 100 lần fork/wait.
- Trung bình số học và độ lệch chuẩn mẫu (`n=5`, `ddof=1`). Chênh lệch tương đối = `(integrated mean - baseline mean) / baseline mean × 100%`; số đo count invariant được giữ trong bảng nhưng không xem là thời gian.
- Các log đầy đủ: [`week3 run 1`](scrum106_week3_run1.txt) … [`week3 run 5`](scrum106_week3_run5.txt), [`integrated run 1`](scrum106_integrated_run1.txt) … [`integrated run 5`](scrum106_integrated_run5.txt).

## Số liệu

| Chỉ số | Baseline 0718ae5 (từng lượt) | Mean ± SD | Integrated 006f127 (từng lượt) | Mean ± SD | Chênh lệch trung bình | Tương đối |
|---|---|---:|---|---:|---:|---:|
| `bench_cpu` iterations / 100 ticks | 597922, 613291, 614338, 573059, 565906 | 592903.2 ± 22488.57 | 636960, 626893, 633530, 580393, 589047 | 613364.6 ± 26574.78 | +20461.4 iterations | +3.451% |
| `bench_cpu` elapsed ticks | 100, 100, 100, 100, 100 | 100 ± 0 | 100, 100, 100, 100, 100 | 100 ± 0 | 0 ticks | 0% |
| `bench_mem` bytes used | 131072 × 5 | 131072 ± 0 | 131072 × 5 | 131072 ± 0 | 0 bytes | 0% |
| `bench_mem` bytes recovered | 131072 × 5 | 131072 ± 0 | 131072 × 5 | 131072 ± 0 | 0 bytes | 0% |
| `bench_mem` free RAM before allocation | 133255168 × 5 | 133255168 ± 0 | 133251072 × 5 | 133251072 ± 0 | −4096 bytes | −0.003074% |
| `bench_proc` elapsed ticks | 1, 1, 1, 1, 1 | 1 ± 0 | 1, 1, 1, 1, 1 | 1 ± 0 | 0 ticks | 0% |
| `bench_proc` successful forks / 100 | 100 × 5 | 100 ± 0 | 100 × 5 | 100 ± 0 | 0 forks | 0% |

Tất cả lượt `bench_mem` dùng và thu hồi đúng 131072 bytes. `bench_proc` đều báo 0 fork lỗi, process slots 3 trước/sau và free RAM trước/sau không đổi; cả 10 lượt đều PASS. `bench_cpu` đều hoàn tất đủ 100 ticks.

## Phân tích và giới hạn

CPU throughput tăng 3.450% theo trung bình, trong khi SD mẫu của từng nhóm lần lượt khoảng 3.79% và 4.33% mean. Với 5 mẫu và độ phân tán quan sát được, kết quả này **không phân biệt rõ với nhiễu đo**. Không suy ra tác động nhân quả từ cơ chế runtime accounting.

Memory benchmark xác nhận lượng trang được cấp phát/thu hồi, nhưng không đo thời gian cấp phát hay chi phí của quota check. Chênh lệch free RAM ban đầu 4096 bytes được quan sát ổn định giữa hai build; phép đo này không xác định được nguyên nhân. `bench_proc` cho thời gian nguyên tick và số đo ở đây bằng nhau, nhưng benchmark được chạy từ host, không bên trong PID namespace/container. Vì vậy không định lượng overhead của PID translation hoặc CPU accounting trong workload container.

Mã nguồn kernel tích hợp có các đường mới/được mở rộng cho runtime accounting (`container_runtime_charge`, `container_cpu_admit` trong `kernel/proc.c`), page quota accounting (`container_reserve_pages` trong `kernel/proc.c` và các đường cấp phát accounted trong `kernel/vm.c`) và PID namespace (`global_pid_from_visible`/`process_visible_pid` trong `kernel/proc.c`). Các đường này xác định nơi cần benchmark cô lập tiếp; dữ liệu hiện tại không đo thời gian từng đường và không hỗ trợ kết luận overhead theo nguyên nhân.

Giới hạn: một host, QEMU, 5 mẫu mỗi kernel, tick timer thô; hai kernel có nhiều thay đổi chức năng ngoài accounting. `FSSIZE` được chuẩn hóa khi build baseline như mô tả trên. Bộ đo không cung cấp wall-clock độ phân giải cao cho `bench_proc`, cũng không có benchmark allocation latency hay container PID lookup riêng.

## Subtask 3.3 — process/container coverage

`bench_proc` thực hiện đúng 100 fork/wait lặp lại và báo các invariant về số process/RAM. Nó được gọi trực tiếp từ shell host, không qua `container-run`; do đó số liệu process ở trên là chi phí của workload host trong kernel tích hợp, không phải phép so sánh lookup virtual PID. Trong mã, `global_pid_from_visible` quét bảng process và `process_visible_pid` chọn PID quan sát được, nhưng lượt benchmark này không đi qua các API đó theo namespace.

Task yêu cầu có `bench_proc` 100 lần; phạm vi này đã đủ và được lặp 5 lần/kernel. Không có chỉ số thời gian allocation trong `bench_mem`, cũng không có một workload container PID riêng trong bộ benchmark được yêu cầu. Vì vậy không tạo số liệu container giả định từ benchmark host. Đo overhead định lượng của PID namespace cần một lượt `bench_proc` chạy trong container (hoặc benchmark lookup chuyên biệt) với thời gian độ phân giải cao hơn tick.
