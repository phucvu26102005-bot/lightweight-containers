# Bảng kiểm thử tích hợp tuần 4–5

## 1. Thông tin chung

- Đề tài: Lightweight Containers trên xv6-riscv.
- Nhánh phát triển: main.
- Hệ điều hành phát triển: Ubuntu.
- Môi trường kiểm thử: QEMU RISC-V.
- Bộ nhớ RAM: 128 MiB.
- Số hart: 3.
- Kích thước trang bộ nhớ: 4096 byte.
- Kích thước filesystem sau điều chỉnh: 4000 blocks.

## 2. Quy ước đánh giá

- PASS: Đạt yêu cầu trong phạm vi đã kiểm thử.
- PARTIAL: Đã kiểm chứng một phần tiêu chí.
- INCONCLUSIVE: Chưa đủ bằng chứng để kết luận.
- FAIL: Đã thực hiện kiểm thử nhưng không đạt.
- BLOCKED: Chưa thể hoàn thành do thiếu chức năng.
- NOT RUN: Chưa thực hiện kiểm thử.

## 3. Kết quả kiểm thử

| Mã | Nội dung kiểm thử | Kết quả | Bằng chứng |
|---|---|---|---|
| T01 | Khởi động hệ điều hành | PASS | scrum97_final_build.log |
| T02 | Thực thi chương trình user | PASS | scrum97_final_build.log |
| T03 | Cách ly không gian PID | PASS | scrum97_final_cpu_pid.log, [regression SCRUM-100](week5_handoff_files/SCRUM-100_integration_regression.txt) |
| T04 | Giới hạn số lượng tiến trình | PASS | scrum97_final_build.log |
| T05 | Thu hồi quota tiến trình | PASS | scrum97_final_build.log |
| T06 | Ngăn chặn fork bomb có giới hạn | PASS | scrum97_T06_forkbomb.log, [regression SCRUM-100](week5_handoff_files/SCRUM-100_integration_regression.txt) |
| T07 | Cấp phát RAM dưới giới hạn | PASS | scrum94_memory_quota.log, [regression SCRUM-100](week5_handoff_files/SCRUM-100_integration_regression.txt) |
| T08 | Từ chối cấp phát RAM vượt giới hạn | PASS | scrum94_memory_quota.log, [regression SCRUM-100](week5_handoff_files/SCRUM-100_integration_regression.txt) |
| T09 | Thu hồi bộ nhớ và rollback | PARTIAL · quota PASS, PHYSICAL OOM INCONCLUSIVE | [Regression](week5_handoff_files/SCRUM-100_integration_regression.txt), [handoff SCRUM-100](week5_handoff_files/SCRUM-100_handoff.md) |
| T10 | Giới hạn thời gian CPU | PASS | [Regression SCRUM-99](week5_handoff_files/SCRUM-99_integration_regression.txt) |
| T11 | Làm mới quota CPU theo chu kỳ | PASS | [Ma trận overshoot](week5_handoff_files/SCRUM-99_integration_overshoot.txt) |
| T12 | An toàn CPU trên nhiều hart | PASS chức năng trong workload đã kiểm thử; mốc tham chiếu 3.000.000 vượt 1 lần (3.001.804); quota vẫn soft | [F3](week5_handoff_files/SCRUM-99_integration_regression.txt), [ma trận tích hợp](week5_handoff_files/SCRUM-99_integration_overshoot.txt), [SCRUM-99.6 log](week5_handoff_files/SCRUM-99.6_cpu_overshoot.txt), [regression](week5_handoff_files/SCRUM-99.6_final_regression.txt) |
| T13 | Ngăn thoát khỏi thư mục gốc | PASS | scrum97_T13_root.log |
| T14 | Cách ly nhiều container đồng thời | PASS | scrum97_T14_multi.log, [regression](week5_handoff_files/SCRUM-99_integration_regression.txt) |
| T15 | Hủy và tái sử dụng container | PASS | T15_container_lifecycle.txt; T15_full_transcript.log, [lifetest trên bản tích hợp](week5_handoff_files/SCRUM-99_integration_regression.txt) |
| T16 | Kiểm thử hồi quy xv6 | PASS | scrum97_final_usertests.log, [regression](week5_handoff_files/SCRUM-99_integration_regression.txt) |
| SCRUM-100.4 | Đóng FD kế thừa từ 3 trở lên qua `container-run` | PASS trong phạm vi launcher | [Regression SCRUM-100](week5_handoff_files/SCRUM-100_integration_regression.txt) |

Bằng chứng cũ nằm trong `docs/test_evidence/`. Kết quả chạy lại tuần 5 có liên kết riêng trong bảng.

## 4. Kết quả nổi bật

### T06 – Ngăn chặn fork bomb

- Giới hạn: 8 tiến trình.
- Số lần fork thành công: 7.
- Số lần fork bị từ chối: 9.
- Số tiến trình lớn nhất quan sát được: 8.
- Số trang bộ nhớ lớn nhất quan sát được: 32.
- Host vẫn có tiến triển trong quá trình kiểm thử.
- Tài nguyên được thu hồi sau khi tiến trình kết thúc.
- Kết quả: 0 failures.

### T07–T09 – Giới hạn bộ nhớ

- Giới hạn kiểm thử: 32 trang.
- Bộ nhớ ban đầu: 5 trang.
- Sau cấp phát eager: 9 trang.
- Sau thu hồi: 5 trang.
- Lazy allocation chỉ tính các trang đã truy cập.
- Fork, exec và cấp phát vượt giới hạn bị từ chối.
- Bộ nhớ trở về 0 sau khi container kết thúc.
- Kết quả: 0 failures.

SCRUM-100 chạy lại `memquotatest` và các pha CONTROL, QUOTA, WATCHDOG của M01–M04. PHYSICAL giữ trạng thái INCONCLUSIVE vì thiếu dấu vết trực tiếp từ allocator. T09 vẫn PARTIAL cho đến khi có bằng chứng physical OOM theo D16; không tính kết quả quota hoặc suy luận từ RAM thấp là bằng chứng OOM.

### T10–T12 – Giới hạn CPU

- Thay thế cơ chế đếm timer interrupt bằng runtime accounting.
- Ghi nhận được thời gian thực thi nhỏ hơn một CPU-tick.
- Kiểm thử CPU quota thành công.
- Kiểm thử nhiều tiến trình dùng chung quota thành công.
- Hai container có quota riêng biệt hoạt động bình thường.
- Vẫn tồn tại hiện tượng vượt quota tạm thời trên nhiều hart. Trong lượt SCRUM-99.6, một cấu hình 5/20 với 3 worker ghi nhận 3.001.804 đơn vị runtime, vượt mốc tham chiếu 3.000.000 đúng 1.804; đây là soft quota và mốc tham chiếu chưa được chứng minh là cận cứng. Nguồn: [log SCRUM-99.6](week5_handoff_files/SCRUM-99.6_cpu_overshoot.txt), [phân tích](cpu_quota_design.md), mục 12.4.
- SCRUM-99 dành một lượt dispatch ngoại lệ tại một thời điểm cho mỗi container để tiến trình có thể nhả inode sleeplock. Bài F3 và ma trận overshoot dùng QEMU 3 hart và bản sao ảnh đĩa riêng.

### T13 – Cách ly thư mục gốc

- Chặn truy cập đường dẫn bên ngoài root.
- Chặn thoát root bằng đường dẫn cha.
- Tiến trình con kế thừa root.
- Thực thi chương trình bên trong root thành công.
- Kiểm thử quyền cấu hình container thành công.
- Root test: 0 failures.
- Permission test: 0 failures.

`container-run` đóng FD 3 đến `NOFILE-1` sau `cont_enter()` và trước `exec()`. FD 0–2 vẫn được kế thừa. Thay đổi áp dụng cho workload qua launcher.

### T14 – Nhiều container đồng thời

Container A:

- Root: /t14a.
- Giới hạn tiến trình: 4.
- Giới hạn RAM: 32 trang.
- CPU quota: 2/20 ticks.
- Số vòng lặp CPU: 31730000.

Container B:

- Root: /t14b.
- Giới hạn tiến trình: 6.
- Giới hạn RAM: 64 trang.
- CPU quota: 10/20 ticks.
- Số vòng lặp CPU: 202355000.

Hai container có PID namespace riêng, root riêng
và cấu hình giới hạn tài nguyên độc lập.

Sau kiểm thử, tài nguyên tiến trình và bộ nhớ
được thu hồi đầy đủ.

Kết quả: 0 failures.

### T16 – Kiểm thử hồi quy

Lần kiểm thử đầu tiên gặp lỗi hết block filesystem
tại bài kiểm thử writebig.

Đã tăng FSSIZE từ 2000 lên 4000 blocks,
tạo lại filesystem và kiểm thử lại.

Kết quả cuối cùng:

ALL TESTS PASSED
HOST_OK

## 5. Thống kê

- Tổng số mục kiểm thử: 17.
- PASS: 16.
- PARTIAL: 1 (T09).
- Tỷ lệ PASS: 94,12% trong phạm vi từng mục kiểm thử.

Thống kê tích lũy gồm bằng chứng tuần 4, T15 của SCRUM-98 và T10–T12 của SCRUM-99 và phạm vi bổ sung của SCRUM-100. Chỉ các mục có bằng chứng tích hợp mới được xem là đã chạy lại trên nhánh mới.

## 6. Hạn chế còn tồn tại

- CPU quota vẫn là soft quota.
- Có thể vượt ngân sách CPU trên nhiều hart.
- Tiến trình giữ inode sleeplock có thể bị throttle khi hết allowance. Ngưỡng 40 tick của F3 áp dụng cho các workload đã chạy.
- T15 lifecycle destroy/reuse đã triển khai và kiểm thử; xem log SCRUM98.
- Physical OOM của M01–M04 còn thiếu bằng chứng allocator theo D16.
- `container-run` có tạo, dọn tự động, giữ bằng `-k`, hủy bằng `-d`, và liệt kê slot trống bằng `-l`; S1–S10 được ghi trong bằng chứng SCRUM98.

## 6. Kết quả container-run tuần 4 và số liệu tuần 4

SCRUM-96 hoàn thành các kịch bản S1–S10: PASS. Các commit thực hiện và kiểm thử là `1f2d682`, `fb0ff5c`, `848a066`; cả ba hash được xác nhận là commit của SCRUM-96. Nguồn: `docs/week4_handoff_files/Scrum96_handoff.md`, mục 2 và 4, cùng `docs/test_evidence/container_run_demo.txt`.

Thống kê tổng hợp của tuần 4: 14/16 PASS (87,5%), 1 PARTIAL PASS và 1 BLOCKED. Nguồn: phiên bản ma trận tại commit `cded322`, mục 5. Đây là số liệu tuần 4; không bao gồm kết quả cập nhật tuần 5 ở các hàng T09, T12 và T15 phía trên.

## 7. Kết luận

Các chức năng quản lý tiến trình, PID namespace,
cách ly thư mục gốc, giới hạn RAM và giới hạn CPU
đã được tích hợp và kiểm thử.

Hệ thống đã đạt phần lớn mục tiêu kỹ thuật tuần 4.

T10–T12 đã được chạy lại trên nhánh tích hợp. CPU quota vẫn là soft quota.

SCRUM-100 giữ trạng thái PARTIAL. Xem [báo cáo bàn giao](week5_handoff_files/SCRUM-100_handoff.md).
