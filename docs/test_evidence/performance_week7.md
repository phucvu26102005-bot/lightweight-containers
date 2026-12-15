# SCRUM-111 — Đánh giá hiệu năng cuối tuần 7

## Phạm vi và các phiên bản

Đối chiếu baseline cuối tuần 3 `0718ae5f611454de4d4ace36239ddfad8b293dc0` với kernel tích hợp được đo trong SCRUM-106, `006f1273bd3a8e902f84e4eeb348acaec4c09dc4`. Snapshot hiện tại cuối tuần 7 là `fecee36`; các file `kernel/`, `user/` và `Makefile` trùng với phiên bản `006f127` đã benchmark. Vì vậy số liệu tuần 6 áp dụng cho mã nguồn kernel cuối tuần 7 mà không cần chạy lại benchmark.

## Môi trường và phương pháp

- Cả hai phiên bản dùng QEMU 10.2.1, machine `virt`, RAM 128 MiB, 3 harts, `-bios none`, `-nographic`, virtio-mmio và cùng toolchain/flags Makefile.
- Mỗi kernel được build trong worktree riêng. Do baseline đặt `FSSIZE=2000` còn bản tích hợp đặt `FSSIZE=4000`, cấu hình baseline trong worktree tạm được đặt thành 4000 để thống nhất image filesystem; commit baseline không bị sửa.
- Mỗi phiên bản có 5 lần boot QEMU độc lập, thứ tự baseline/integrated được xen kẽ. Mỗi boot chạy `bench_cpu` (100 ticks), `bench_mem` (32 trang = 131072 bytes) và `bench_proc` (100 fork/wait).
- Thống kê dùng trung bình số học và độ lệch chuẩn mẫu (`n=5`, `ddof=1`). Chênh lệch tương đối = `(mean integrated − mean baseline) / mean baseline × 100%`.
- Log từng lượt: [baseline run 1](scrum106_week3_run1.txt), [run 2](scrum106_week3_run2.txt), [run 3](scrum106_week3_run3.txt), [run 4](scrum106_week3_run4.txt), [run 5](scrum106_week3_run5.txt); [integrated run 1](scrum106_integrated_run1.txt), [run 2](scrum106_integrated_run2.txt), [run 3](scrum106_integrated_run3.txt), [run 4](scrum106_integrated_run4.txt), [run 5](scrum106_integrated_run5.txt).

## Kết quả

| Benchmark / chỉ số | Baseline mean ± SD | Tích hợp mean ± SD | Chênh lệch tương đối |
|---|---:|---:|---:|
| `bench_cpu`: iterations / 100 ticks | 592903.2 ± 22488.57 | 613364.6 ± 26574.78 | +3.451% |
| `bench_cpu`: elapsed ticks | 100 ± 0 | 100 ± 0 | 0% |
| `bench_mem`: bytes used | 131072 ± 0 | 131072 ± 0 | 0% |
| `bench_mem`: bytes recovered | 131072 ± 0 | 131072 ± 0 | 0% |
| `bench_mem`: free RAM trước cấp phát | 133255168 ± 0 | 133251072 ± 0 | −0.003074% |
| `bench_proc`: fork thành công / 100 | 100 ± 0 | 100 ± 0 | 0% |
| `bench_proc`: elapsed ticks | 1 ± 0 | 1 ± 0 | 0% |

Ở cả 10 lượt, benchmark memory thu hồi đủ 32 trang; benchmark process hoàn tất 100/100 fork/wait và giữ nguyên process slots/free RAM trước-sau như ghi trong raw log.

## Nhận xét

- CPU throughput trung bình ở bản tích hợp cao hơn 20461.4 iterations/100 ticks (+3.451%). Độ lệch chuẩn mẫu từng nhóm (22488.57 và 26574.78) lớn hơn mức chênh mean; với năm mẫu mỗi nhóm, chưa thể tách chênh lệch này khỏi độ dao động quan sát được.
- `bench_mem` cho thấy lượng cấp phát/thu hồi giống nhau. Chênh lệch free RAM nền là 4096 bytes (−0.003074%); dữ liệu chỉ ghi nhận chênh lệch, không đủ bằng chứng xác định nguyên nhân.
- `bench_proc` có cùng thời gian thô 1 tick và 100 fork thành công cho cả hai phiên bản. Độ phân giải nguyên tick và thời gian rất ngắn khiến phép đo này không nhạy với chi phí nhỏ.
- Các kết quả mô tả hiệu năng của hai snapshot kernel với workload đã nêu. Chúng không cô lập tác động nhân quả của CPU runtime accounting hay memory quota; `bench_mem` không đo latency cấp phát. `bench_proc` chạy từ host, không trong PID namespace, nên không đo overhead dịch PID. Không đưa ra kết luận định lượng cho PID namespace.

## Kết luận và nguồn

Đạt yêu cầu số lượt, cấu hình QEMU và kích thước workload. CPU có mức trung bình quan sát cao hơn nhẹ; memory accounting và fork/wait giữ nguyên các chỉ số kiểm tra được. Phương pháp và cỡ mẫu không hỗ trợ kết luận nguyên nhân hoặc xác nhận chênh lệch CPU là do accounting.

Nguồn thống kê ban đầu và phân tích giới hạn: [overhead_week6.md](overhead_week6.md) và [SCRUM-106 handoff](../week6_handoff_files/Scrum106_handoff.md). Transcript SCRUM-111: [SCRUM-111_benchmark.txt](../week7_handoff_files/SCRUM-111_benchmark.txt).
