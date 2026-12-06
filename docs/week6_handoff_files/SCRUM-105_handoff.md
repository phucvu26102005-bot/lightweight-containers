# SCRUM-105 — Kiểm chứng cuối CPU overshoot và inode sleeplock (T12)

**T12 PASS trong phạm vi soft quota.** Trên QEMU 3 hart, ma trận có **45/45 lượt hợp lệ**, đỉnh overshoot **2.988.863** đơn vị bộ đếm thời gian và **0/45 lượt vượt mốc tham chiếu D15**. Sáu phiên F3 hoàn tất với đỉnh **7 tick**, trong ngưỡng 40 tick. [Ma trận và hồi quy](T12_cpu_final_validation.txt) · [Log F3](T12_sleeplock_final.txt)

## Phân tích lần vượt mốc trong SCRUM-103

Log tại HEAD `440141a` ghi quota 5/20, ba worker, lượt 3, chu kỳ chỉ số 5. Runtime đã hạch toán là 8.001.321 trên ngân sách 5.000.000, cho overshoot 3.001.321. Mức vượt thêm so với tham chiếu D15 là 1.321 đơn vị bộ đếm thời gian. [Trace SCRUM-103](../week5_handoff_files/week5_final_regression.txt#L2160)

| Yếu tố đối chiếu | Điều mã cho phép kết luận |
|---|---|
| `r_time()` và timer | `kernel/riscv.h` đọc CSR `time`. `clockintr()` đặt lần ngắt tiếp theo tại `r_time() + 1.000.000`. Chỉ hart 0 tăng `ticks`. Mốc ngắt là danh định. Độ trễ vào handler, vùng tắt ngắt và thời gian từ handler đến `yield()` có thể làm lát dài hơn một tick danh định. |
| Khi nào hạch toán | `scheduler()` lấy timestamp trước `swtch()`. `container_runtime_charge()` lấy timestamp kết thúc sau khi lấy khóa container. Phần chênh lệch có thể gồm chuyển ngữ cảnh, xử lý kernel và thời gian chờ lấy khóa. `cont_enter()` chốt phần runtime với chủ cũ rồi đặt mốc mới. |
| Ba hart đồng thời | `container_cpu_admit()` kiểm tra runtime đã hạch toán khi giữ khóa. Scheduler nhả khóa container trước khi chạy process. Nhiều hart có thể được duyệt dựa trên cùng mức sử dụng trước đó, vì dispatch thường chưa đặt trước ngân sách. Những lát đã được duyệt vẫn được hạch toán sau khi lát khác làm chạm quota. |
| Ranh giới chu kỳ | `container_runtime_refresh()` dùng `r_time()` để dịch mốc và reset. Nếu một lát cắt qua ranh giới, charge refresh rồi chỉ giữ phần thuộc chu kỳ mới. Phần thuộc chu kỳ cũ có thể thiếu trong bộ đếm được trace. |
| Độ phân giải và khả năng quy nguyên nhân | Admission so sánh `cpu_used_runtime` với `quota × 1.000.000`. Phép chia nguyên chỉ tạo `cpu_used_ticks` cho báo cáo. Trace ghi tổng đã hạch toán trước reset và phần đuôi khi tắt quota. Trace gốc thiếu timestamp theo lát, hart, độ trễ chờ khóa và cờ dispatch ngoại lệ. |

D15 dùng mô hình tối đa ba lát thông thường còn phải hạch toán tại lúc chạm ngân sách, mỗi lát có độ dài tối đa giả định một triệu đơn vị. Thời lượng lát và cách ghi nhận qua ranh giới chưa có chứng minh đáp ứng giả định đó. Kernel còn có đường duyệt ngoại lệ để nhả inode sleeplock với tối đa một lượt đang thực thi hoặc chờ charge cho mỗi container và ngưỡng xét allowance 4.000.000. Ngưỡng được kiểm tra trước khi dispatch, runtime ngoại lệ được ghi khi lát kết thúc. Trace tổng hợp không cho biết ngoại lệ có tham gia vào lượt lịch sử hay không. Các cơ chế trên giải thích vì sao phép đo có thể vượt tham chiếu. Chưa đủ bằng chứng để xác định nguyên nhân cụ thể của 1.321 đơn vị, hoặc kết luận có lỗi scheduler cần sửa.

`cpusleeptest` đo độ trễ đầu-cuối của `fstat()` trên inode dùng chung và inode đối chứng theo `uptime()`. Bên giữ khóa báo sẵn sàng ngay trước `read()` dài, nên giao thức tạo điều kiện tranh chấp chứ không ghi trực tiếp thời điểm lấy/nhả khóa. Bằng chứng hoàn tất và thu hồi áp dụng cho workload đã chạy. Các mẫu 0 hoặc 1 tick chịu độ phân giải của `uptime()`.

## Ma trận và tiến triển

| Quota | Worker | Hợp lệ | Đỉnh nhỏ nhất | Đỉnh lớn nhất | Lượt vượt D15 | Chu kỳ vượt D15 |
|---|---:|---:|---:|---:|---:|---:|
| 2/20 | 1 | 5/5 | 360.196 | 986.306 | 0 | 0 |
| 2/20 | 2 | 5/5 | 1.029.137 | 1.973.786 | 0 | 0 |
| 2/20 | 3 | 5/5 | 2.014.453 | 2.988.863 | 0 | 0 |
| 5/20 | 1 | 5/5 | 183.767 | 990.963 | 0 | 0 |
| 5/20 | 2 | 5/5 | 1.216.446 | 1.916.785 | 0 | 0 |
| 5/20 | 3 | 5/5 | 2.017.762 | 2.309.543 | 0 | 0 |
| 10/20 | 1 | 5/5 | 354.587 | 984.429 | 0 | 0 |
| 10/20 | 2 | 5/5 | 1.026.873 | 1.532.291 | 0 | 0 |
| 10/20 | 3 | 5/5 | 2.171.041 | 2.946.335 | 0 | 0 |
Min/max là khoảng của năm đỉnh theo lượt trong mỗi cấu hình. Mỗi đỉnh bao gồm phần đuôi chu kỳ khi kết thúc. Toàn ma trận có 561 mẫu, khoảng 0–2.988.863, trong đó 0 mẫu vượt mốc. Đỉnh thuộc quota 2/20, ba worker, lượt 3, chu kỳ chỉ số 0. Mỗi worker có tiến triển trong lượt và được reap. `cputest` có tiến triển trong cả 10 cửa sổ 20 tick và host vẫn chạy trong tải kiểm thử. `test_sysinfo` trước/sau và `HOST_OK` xác nhận shell tiếp tục phục vụ cả chín phiên ma trận. [Nhật ký chi tiết](T12_cpu_final_validation.txt)

## F3 và hồi quy

Ba phiên hồi quy

| Phiên QEMU | Mẫu | Đỉnh shared quota 0 | Đỉnh shared quota 1/20 | Đỉnh control | Đỉnh chung |
|---|---:|---:|---:|---:|---:|
| 1 | 24 | 7 | 6 | 0 | 7 |
| 2 | 24 | 7 | 7 | 1 | 7 |
| 3 | 24 | 6 | 5 | 0 | 6 |

Ba phiên bổ sung

| Phiên QEMU | Mẫu | Đỉnh shared quota 0 | Đỉnh shared quota 1/20 | Đỉnh control | Đỉnh chung |
|---|---:|---:|---:|---:|---:|
| 1 | 24 | 3 | 4 | 0 | 4 |
| 2 | 24 | 6 | 4 | 0 | 6 |
| 3 | 24 | 5 | 7 | 0 | 7 |

Có đủ 144 phép đo, 36 lượt hoàn tất, dọn fixture và thu hồi holder với `proc_count=0`, `pages_used=0`. Đỉnh trên cấu hình quota 1/20 là 7 tick. Đỉnh inode đối chứng là 1 tick. Không quan sát thấy deadlock hoặc panic. SCRUM-103 có đỉnh 1 tick trong phiên F3 độc lập và 4 tick ở nhóm hồi quy. Chênh lệch giữa các lượt chưa được quy nguyên nhân. [Log F3 mới](T12_sleeplock_final.txt) · [Regression SCRUM-103](../week5_handoff_files/week5_final_regression.txt#L1436)

`cputest`, `cpusafetytest`, `cpuisotest`, `cpulocktest`, `multi_ctest`, `forktest` và `usertests -q` đều đạt. Bản chuẩn, bản trace và ảnh nguồn có SHA-256 trùng SCRUM-103. Mỗi cấu hình hoặc chương trình chạy với ảnh đĩa riêng. Một số phiên QEMU chạy đồng thời trên máy thực thi. Một phiên điều phối của cấu hình 2/20, hai worker bị dừng trước khi đủ năm lượt và được lưu riêng. [Nhật ký và mã băm](T12_cpu_final_validation.txt)

## Thay đổi trong workspace

- `docs/cpu_quota_design.md` bổ sung evidence SCRUM-105 và cách diễn giải mốc D15.
- `docs/integration_test_matrix.md` bổ sung mục xác minh T12 ở tuần 6 sau phần SCRUM-103.
- `docs/week6_handoff_files/T12_cpu_final_validation.txt` lưu ma trận, log và hồi quy.
- `docs/week6_handoff_files/T12_sleeplock_final.txt` lưu sáu phiên F3.
- `docs/week6_handoff_files/SCRUM-105_handoff.md` ghi kết quả và giới hạn.

Mã scheduler giữ nguyên vì chưa xác định lỗi cụ thể cần sửa. Bốn file bằng chứng SCRUM-103/104 có SHA-256 trước và sau trùng nhau. Nội dung sẵn có của ma trận tích hợp được bảo toàn. Chỉ dùng thao tác Git đọc trạng thái và kiểm tra diff. `git diff --check` đạt.

## Tiêu chí chấp nhận

| Tiêu chí | Trạng thái | Bằng chứng |
|---|---|---|
| Xác định lượt 3.001.321, đối chiếu mã về đo, charge, hart, reset và độ chính xác | Đạt | [Phân tích](#phân-tích-lần-vượt-mốc-trong-scrum-103) |
| Ma trận 9 cấu hình × 5 lượt hợp lệ, QEMU 3 hart và ảnh riêng, thống kê vượt mốc | Đạt | [Ma trận](T12_cpu_final_validation.txt) |
| Worker và host tiếp tục tiến triển, cleanup đầy đủ | Đạt | [Ma trận và cputest](T12_cpu_final_validation.txt) |
| F3 ít nhất ba phiên, dưới 40 tick và hoàn tất không deadlock quan sát được | Đạt | [F3](T12_sleeplock_final.txt) |
| Hồi quy các chương trình được yêu cầu | Đạt | [Hồi quy](T12_cpu_final_validation.txt) |
| Bảo toàn thay đổi SCRUM-103/104, ghi file bàn giao, diff sạch | Đạt | [Danh sách file](#thay-đổi-trong-workspace) |
| Quy chính xác nguyên nhân của 1.321 đơn vị vượt mốc hoặc chứng minh cận cứng | Chưa xác minh | [Giới hạn của trace](#phân-tích-lần-vượt-mốc-trong-scrum-103) |
