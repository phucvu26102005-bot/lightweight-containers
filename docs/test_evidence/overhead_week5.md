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

Sẽ được điền sau khi hoàn tất các lượt xen kẽ. Không có lượt nào được loại khỏi thống kê; mọi lượt lỗi và lượt bù (nếu có) sẽ được liệt kê riêng kèm lý do.
