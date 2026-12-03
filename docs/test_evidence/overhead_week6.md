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
