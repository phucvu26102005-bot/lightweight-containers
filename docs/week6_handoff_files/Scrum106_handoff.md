# SCRUM-106 — Accounting Overhead and Performance Benchmark

## Trạng thái

Đã chạy đủ 5 boot độc lập trên mỗi kernel cho `bench_cpu`, `bench_mem`, `bench_proc`; đã build hai phiên bản riêng, ghi log, thống kê và phân tích giới hạn. Không chạy trong container nên không kết luận overhead PID namespace.

## Kernel và cấu hình

- Baseline tuần 3: `0718ae5f611454de4d4ace36239ddfad8b293dc0`.
- Kernel tích hợp đo: `006f1273bd3a8e902f84e4eeb348acaec4c09dc4`.
- Hai worktree build độc lập; cùng QEMU 10.2.1, 128 MiB, 3 harts, QEMU flags theo Makefile, `FSSIZE=4000`. Baseline được chuẩn hóa từ 2000 lên 4000 blocks trong worktree tạm; commit gốc không đổi.
- Mỗi lượt boot QEMU mới; thứ tự kernel xen kẽ. CPU 100 ticks, memory 32 trang, process 100 fork/wait.

## Kết quả chính (`n=5`, trung bình ± sample SD)

| Metric | Baseline | Integrated | Chênh lệch tương đối |
|---|---:|---:|---:|
| CPU iterations/100 ticks | 592903.2 ± 22488.57 | 613364.6 ± 26574.78 | +3.451% |
| Memory used/recovered | 131072 ± 0 / 131072 ± 0 bytes | 131072 ± 0 / 131072 ± 0 bytes | 0% |
| Process elapsed | 1 ± 0 tick | 1 ± 0 tick | 0% |
| Successful forks | 100 ± 0 | 100 ± 0 | 0% |

CPU chênh lệch nhỏ hơn SD của từng nhóm và chưa phân biệt được với nhiễu đo. `bench_mem` không đo thời gian cấp phát; `bench_proc` chạy trên host nên không đo PID translation. Không kết luận nguyên nhân overhead.

## Evidence và commits

- Báo cáo đầy đủ và giới hạn: [`overhead_week6.md`](../test_evidence/overhead_week6.md).
- Raw logs: `docs/test_evidence/scrum106_week3_run1..5.txt` và `scrum106_integrated_run1..5.txt`.
- `3.1` `0adebd5` — `docs: prepare SCRUM-106 benchmark environment`.
- `3.2` `47acb8f` — `test: record SCRUM-106 benchmark runs`.
- `3.3` `7edafb6` — `test: assess SCRUM-106 process and container coverage`.
- `3.4` `16252eb` — `docs: analyze SCRUM-106 benchmark results`; handoff `8e39786`.
- Chuẩn hóa newline log: `67832ed`; sửa độ chênh tính toán: `5379756`.

Handoff dữ liệu gốc theo tên SCRUM-106: [`SCRUM-106_benchmark.txt`](SCRUM-106_benchmark.txt).
