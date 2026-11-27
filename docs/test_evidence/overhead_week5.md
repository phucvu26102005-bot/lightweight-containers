# SCRUM-102 — Accounting Overhead Measurement

## Phương pháp (5.1)

### Phiên bản kernel và worktree

- Kernel tuần 3: commit `0718ae5f611454de4d4ace36239ddfad8b293dc0`.
- Kernel hiện tại: worktree HEAD được ghim đúng vào HEAD của `main` sau commit phương pháp 5.1. Hash tuyệt đối của phiên bản đo sẽ được ghi tại kết quả 5.3; trong lúc đo, `main` không được thay đổi.
- Mỗi kernel được checkout trong worktree riêng ngoài repo chính. Mỗi worktree chạy `make clean && make && make fs.img`; artifact build không chia sẻ.
- Cả hai commit đã có `bench_cpu.c`, `bench_mem.c`, `bench_proc.c`, cùng `sysinfo()` cần bởi hai benchmark sau. Không cần chép hay sửa benchmark.
- Benchmark sources ở hai commit chỉ khác định dạng whitespace. Mã và tham số benchmark tương đương.

### Tham số cố định và lịch chạy

- QEMU: `qemu-system-riscv64`, QEMU 10.2.1, machine `virt`, RAM 128 MiB, 3 harts; dùng `QEMUOPTS` trong Makefile và ảnh đĩa riêng của từng worktree.
- `bench_cpu`: thời lượng 100 timer ticks; số vòng lặp là chỉ số throughput.
- `bench_mem`: cấp phát và chạm 32 trang (131072 bytes), sau đó thu hồi; so sánh số byte dùng/thu hồi mà chương trình in. Chương trình không in thời lượng cấp phát.
- `bench_proc`: 100 lần fork/wait; so sánh số fork thành công, elapsed timer ticks, process slots và RAM trước/sau.
- Mỗi lượt là boot QEMU mới. Mỗi boot chạy riêng các lệnh `bench_cpu`, `bench_mem`, `bench_proc` theo thứ tự này.
- Năm cặp lượt chạy xen kẽ để giảm ảnh hưởng drift: kernel cũ lượt 1, HEAD lượt 1, kernel cũ lượt 2, HEAD lượt 2, …, kernel cũ lượt 5, HEAD lượt 5. Tổng 10 boot độc lập; mỗi benchmark có 5 lượt cho từng kernel.
- Lưu stdout/stderr QEMU nguyên trạng tại `overhead_week3_run<N>.txt` và `overhead_head_run<N>.txt`. Bảng log bên dưới ghi kernel hash, thời điểm bắt đầu và lệnh host dùng để chạy từng lượt.

### Trích số và thống kê

- CPU: lấy `Iterations:` từ `bench_cpu`; `Elapsed ticks:` lưu để kiểm tra đạt 100 ticks. Không dùng dòng `Iterations/tick` đã chia số nguyên làm số liệu thống kê chính.
- Memory: lấy `Memory used:` và `Memory recovered:` theo bytes. Đây là số đo lượng bộ nhớ, không phải thời gian hay throughput.
- Process: lấy `Successful forks:`, `Elapsed ticks:`, `Process slots before/after` và `Free memory before/after`. Lượt được giữ nguyên dù có lỗi; nếu QEMU không hoàn tất hoặc benchmark báo FAIL, log được giữ và lượt bù được đánh dấu riêng.
- Với từng metric có ý nghĩa, báo từng lượt, `n`, trung bình mẫu và độ lệch chuẩn mẫu (`ddof=1`, mẫu số `n-1`). Chênh lệch tuyệt đối là `mean(HEAD) - mean(0718ae5)`; phần trăm là chênh lệch chia cho mean kernel cũ. Với metric invariant cố định hoặc mean bằng 0, phần trăm ghi N/A.
- Chỉ gọi chênh lệch phân biệt được với nhiễu khi độ lệch chuẩn và phân bố các lượt hỗ trợ kết luận đó. Nếu độ lệch chuẩn lớn so với chênh lệch giữa hai trung bình, kết luận “không phân biệt được với nhiễu đo”.

### Biến gây nhiễu đã biết

- `FSSIZE` khác nhau: 2000 blocks tại `0718ae5`, 4000 blocks tại HEAD. Đây là khác biệt cấu hình filesystem, không đổi QEMU flags hay benchmark parameters.
- Cùng binary QEMU và cùng cấu hình `QEMUOPTS`; host CPU governor được đọc là `powersave`. Khi chụp baseline, load average là `0.21, 0.37, 0.36` trên máy 8 CPU logic. Các giá trị này chỉ là snapshot, không đảm bảo tải nền không đổi trong toàn bộ 10 lượt.
- Chạy QEMU mô phỏng trên cùng một máy. Kết quả không đại diện cho phần cứng thật; timer tick là đơn vị thô. Mẫu nhỏ (`n=5`) có công suất thống kê thấp.
- `bench_cpu` và `bench_proc` chạy trên host container. Vì vậy chúng không đo đường dịch virtual PID của process trong namespace. `bench_mem` báo lượng RAM nhưng không đo thời gian cấp phát; benchmark hiện có không thể định lượng overhead thời gian của page accounting một cách trực tiếp.

## Kết quả đo (5.2–5.3)

### Phiên bản đo và lịch chạy

- Kernel tuần 3: `0718ae5f611454de4d4ace36239ddfad8b293dc0` (`FSSIZE=2000`).
- Kernel HEAD được đo: `52bcb99a5a1c34789dcb65ef6f6dd28eab390923` (`FSSIZE=4000`), HEAD của `main` trong toàn bộ lượt đo. Commit này chỉ thêm phương pháp SCRUM-102; kernel và benchmark code của nó trùng với HEAD code trước đó `d7c22b633bfb9e55cd03c6a93a2f9355752fcfba`.
- Mười lượt hợp lệ chạy xen kẽ ngày 2026-11-27, giờ ICT (UTC+07), theo thứ tự week3-1, HEAD-1, week3-2, HEAD-2, …, week3-5, HEAD-5. Thời gian dưới đây là thời điểm hoàn tất log (filesystem mtime). Mỗi QEMU command dùng `make qemu` trong worktree tương ứng; lệnh QEMU đầy đủ nằm đầu raw log.

| Lượt | Kernel | Thời điểm log (ICT) | Raw log |
|---|---|---|---|
| 1 | week3 | 21:56:44 | [overhead_week3_run1.txt](overhead_week3_run1.txt) |
| 1 | HEAD | 21:57:28 | [overhead_head_run1.txt](overhead_head_run1.txt) |
| 2 | week3 | 21:57:48 | [overhead_week3_run2.txt](overhead_week3_run2.txt) |
| 2 | HEAD | 21:58:08 | [overhead_head_run2.txt](overhead_head_run2.txt) |
| 3 | week3 | 21:58:28 | [overhead_week3_run3.txt](overhead_week3_run3.txt) |
| 3 | HEAD | 21:58:48 | [overhead_head_run3.txt](overhead_head_run3.txt) |
| 4 | week3 | 21:59:08 | [overhead_week3_run4.txt](overhead_week3_run4.txt) |
| 4 | HEAD | 21:59:28 | [overhead_head_run4.txt](overhead_head_run4.txt) |
| 5 | week3 | 21:59:48 | [overhead_week3_run5.txt](overhead_week3_run5.txt) |
| 5 | HEAD | 22:00:08 | [overhead_head_run5.txt](overhead_head_run5.txt) |

An early attempt, [overhead_week3_run1_interrupted.txt](overhead_week3_run1_interrupted.txt), is retained but excluded: the next shell inputs were sent before `bench_cpu` finished; the transcript shows the command text received while the benchmark was still running and QEMU was then closed. It is an input-timing error in the measurement harness, not evidence of a kernel panic. It was replaced by the complete week3 run 1 above. No other runs were excluded; all 10 successful logs contain all three benchmark outputs, and every `bench_proc` reports PASS.

### Bảng so sánh

Mean and sample standard deviation use `n=5`, `ddof=1`. CPU throughput uses the exact `Iterations:` count; every CPU run also reports `Elapsed ticks: 100`.

| Benchmark metric | Kernel | n | Từng lượt | Mean ± sample SD | HEAD − week3 | Tương đối |
|---|---|---:|---|---:|---:|---:|
| `bench_cpu` iterations / 100 ticks | week3 | 5 | 628611, 608678, 605570, 613673, 621797 | 615665.8 ± 9485.46 |  |  |
|  | HEAD | 5 | 611761, 625968, 628382, 626486, 627628 | 624045 ± 6931.82 | +8379.2 iterations | +1.3610% |
| `bench_mem` bytes used | week3 | 5 | 131072, 131072, 131072, 131072, 131072 | 131072 ± 0 |  |  |
|  | HEAD | 5 | 131072, 131072, 131072, 131072, 131072 | 131072 ± 0 | 0 bytes | 0% |
| `bench_mem` bytes recovered | week3 | 5 | 131072, 131072, 131072, 131072, 131072 | 131072 ± 0 |  |  |
|  | HEAD | 5 | 131072, 131072, 131072, 131072, 131072 | 131072 ± 0 | 0 bytes | 0% |
| `bench_mem` free RAM before allocation | week3 | 5 | 133255168 × 5 | 133255168 ± 0 |  |  |
|  | HEAD | 5 | 133251072 × 5 | 133251072 ± 0 | −4096 bytes | −0.003074% |
| `bench_proc` elapsed timer ticks | week3 | 5 | 1, 0, 1, 0, 1 | 0.6 ± 0.54772 |  |  |
|  | HEAD | 5 | 1, 1, 1, 0, 1 | 0.8 ± 0.44721 | +0.2 ticks | +33.3333% |
| `bench_proc` successful forks / 100 | week3 | 5 | 100, 100, 100, 100, 100 | 100 ± 0 |  |  |
|  | HEAD | 5 | 100, 100, 100, 100, 100 | 100 ± 0 | 0 forks | 0% |

Across all process runs, process slots were 3 before and 3 after, and free RAM before and after `bench_proc` was equal within each run. All five runs on both kernels report zero failed forks. Percentage is N/A for zero-valued or invariant baseline metrics.

### So sánh với lần rerun tuần 3

`benchmark_rerun_week3.md` ghi `bench_cpu` mean 602074 iterations / 100 ticks and population SD 13742.01 (`ddof=0`). Recomputing its five raw values with the sample formula gives SD 15364.04. The week3 kernel measured here averages 615665.8, or +13591.8 (+2.2575%) against that earlier mean. That difference is smaller than the earlier run's population SD and the current week3 sample SD (9485.46); the two reruns are consistent within the observed run-to-run variation.

The previous report's `bench_mem` used/recovered values are also 131072 bytes, matching every current run. Its process elapsed ticks were 0, 0, 2, 1, 0 (mean 0.6), matching the current week3 mean of 0.6 ticks. These elapsed values are quantized in whole timer ticks and should not be interpreted as sub-tick timing.

### Phân tích và độ chắc chắn

- CPU throughput is +1.3610% on HEAD, but this is smaller than both groups' sample SD and the samples overlap substantially. Conclusion: **không phân biệt được với nhiễu đo**. Runtime accounting with `r_time()` around context switches is a possible contributor to cost, but this experiment does not demonstrate an increase or isolate its cost.
- Memory bytes used and recovered match exactly. This confirms the same 32-page workload and recovery invariant; it does not measure allocation latency because `bench_mem` prints no elapsed time. The 4096-byte lower free-RAM baseline on HEAD is stable across these boots, but the experiment cannot attribute it to PID/runtime/page-accounting data structures versus other kernel image changes. `FSSIZE` differs too, though it is disk capacity rather than RAM.
- Process elapsed ticks rise from 0.6 to 0.8 on average, but the difference is 0.2 whole ticks while the sample SDs are 0.45–0.55 ticks and both groups include 0 and 1. Conclusion: **không phân biệt được với nhiễu đo**. The 100 fork/wait operations succeed in every run, with no process-slot or RAM leak.
- `bench_cpu` and `bench_proc` run in the host container and therefore do not exercise virtual PID lookup/translation. The test set supplies no direct estimate of PID translation overhead. `bench_mem` lacks timing, so direct page-accounting latency is also unmeasured. No mechanism-specific causal claim is supported.

### Giới hạn và tuần 6

The measurement is timer/coarse-output based, on one host and QEMU 10.2.1, with only five samples per kernel. Host load and governor can vary; the captured environment snapshot was `powersave`, 8 logical CPUs, load average 0.21/0.37/0.36. `FSSIZE` is 2000 versus 4000 blocks. These results are a baseline, not hardware performance data.

Directly isolating page-accounting time and virtual PID translation requires a benchmark that times these paths (including a container workload) and changes to the benchmark design. That work is **chuyển sang tuần sau**; this task does not claim mechanism-level overhead was measured.
