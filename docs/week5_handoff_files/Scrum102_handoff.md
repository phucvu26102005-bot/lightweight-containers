# SCRUM-102 — Accounting Overhead Measurement

## Trạng thái

**PARTIAL — chuyển sang tuần sau phần đo overhead cô lập theo từng cơ chế.** Đã hoàn tất phương pháp, chạy đủ 5 lượt hợp lệ trên mỗi kernel và ghi bảng so sánh. Bộ benchmark sẵn có không đo thời gian cấp phát bộ nhớ và chạy `bench_proc` trong host, không qua PID namespace; do đó chưa thể kết luận chi phí trực tiếp của page accounting hoặc PID translation.

## Commit theo sub-task

| Sub-task | Commit | Trạng thái |
|---|---|---|
| 5.1 Define benchmark comparison method | `52bcb99` — `docs: Define benchmark comparison method` | Hoàn tất. Phương pháp, tham số, lịch xen kẽ và biến gây nhiễu tại [`overhead_week5.md`](../test_evidence/overhead_week5.md). |
| 5.2 Run benchmarks on both kernels | `bd45128` — `test: Run benchmarks on both kernels` | Hoàn tất. Commit chỉ chứa raw logs; có 10 lượt hợp lệ và 1 lượt ngắt được lưu riêng. |
| 5.3 Record comparison table and analysis | `629f459` — `docs: Record comparison table and analysis` | Hoàn tất trong giới hạn số liệu hiện có; không khẳng định overhead theo cơ chế. |

## Kernel đã đo và cách chạy lại

- Kernel tuần 3: `0718ae5f611454de4d4ace36239ddfad8b293dc0`, `FSSIZE=2000`.
- Kernel HEAD: `52bcb99a5a1c34789dcb65ef6f6dd28eab390923`, `FSSIZE=4000`. Đây là HEAD của main trong lúc đo; code benchmark và kernel ở `d7c22b6` giống nhau, commit 5.1 chỉ thêm tài liệu.
- Tạo worktree riêng cho mỗi hash, rồi trong từng worktree chạy `make clean && make && make fs.img`. Mỗi lượt chạy bằng boot QEMU mới (`make qemu`, `-smp 3`, 128 MiB); chạy riêng `bench_cpu`, đợi hoàn tất 100 ticks, sau đó `bench_mem`, rồi `bench_proc`. Xen kẽ cũ/HEAD cho năm cặp.
- Lệnh QEMU đầy đủ có trong đầu từng raw log; thời gian hoàn tất từng log và kết quả nằm trong [`overhead_week5.md`](../test_evidence/overhead_week5.md). Hai worktree đã được dọn sau đo.

## Kết quả tóm tắt

Mean ± sample SD (`ddof=1`), `n=5` mỗi kernel:

| Metric | `0718ae5` | HEAD | HEAD so với `0718ae5` | Kết luận |
|---|---:|---:|---:|---|
| CPU iterations / 100 ticks | 615665.8 ± 9485.46 | 624045 ± 6931.82 | +8379.2 (+1.3610%) | Không phân biệt được với nhiễu đo. |
| Memory used / recovered | 131072 ± 0 bytes / 131072 ± 0 bytes | 131072 ± 0 / 131072 ± 0 | 0 bytes (0%) cho cả hai | Workload và thu hồi khớp; đây là byte count, không phải thời gian. |
| Process elapsed timer ticks | 0.6 ± 0.54772 | 0.8 ± 0.44721 | +0.2 ticks (+33.3333%) | Tick thô và SD lớn; không phân biệt được với nhiễu đo. |
| Successful fork / 100 | 100 ± 0 | 100 ± 0 | 0 (0%) | Tất cả lượt PASS, process slots trở về 3. |

Free RAM trước `bench_mem` thấp hơn 4096 bytes trên HEAD (133251072 so với 133255168; −0.003074%). Không đủ dữ liệu để quy thay đổi này cho một cơ chế cụ thể. So với rerun tuần 3, CPU mean trên kernel cũ lệch +2.2575%, nằm trong độ biến thiên quan sát; memory và process elapsed mean nhất quán.

## Raw logs và lượt bị loại

- Hợp lệ: [`week3 run 1`](../test_evidence/overhead_week3_run1.txt), [`HEAD run 1`](../test_evidence/overhead_head_run1.txt), …, `run2`–`run5` cho mỗi kernel trong `docs/test_evidence/overhead_*_runN.txt`.
- Lượt ngắt giữ tại [`overhead_week3_run1_interrupted.txt`](../test_evidence/overhead_week3_run1_interrupted.txt). Lệnh shell kế tiếp được gửi khi `bench_cpu` chưa xong; log không có output hoàn chỉnh của ba benchmark và QEMU được đóng bởi harness. Lượt này không tính vào `n`; được thay bằng week3 run 1 hợp lệ. Không có panic hoặc lượt hợp lệ nào khác bị loại.
- DEFECT-01 không tái hiện trong các boot đo. Không suy đoán nguyên nhân ngoài lỗi thời điểm gửi input của lượt ngắt.

## Giới hạn và việc chuyển tuần sau

- Một máy, QEMU 10.2.1, timer tick thô, `n=5`; kết quả không đại diện phần cứng thật. Host load và governor có thể thay đổi. `FSSIZE` khác nhau giữa hai kernel.
- CPU chênh lệch nhỏ hơn độ nhiễu. `bench_mem` không in thời gian cấp phát; `bench_proc` chạy ở host, nên không đo virtual PID translation. Không thể tách riêng chi phí `r_time()` hoặc đếm trang từ các số này.
- **Chuyển sang tuần sau:** thiết kế benchmark có đo thời gian cho cấp phát/truy hồi trang và PID lookup trong container; lặp với tải được kiểm soát và đủ mẫu để đánh giá nhiễu. Chỉ quy nguyên nhân khi có phép đo cô lập.
