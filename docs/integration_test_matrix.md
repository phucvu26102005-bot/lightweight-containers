# Bảng kiểm thử tích hợp tuần 4–5

## 1. Thông tin chung

- Đề tài: Lightweight Containers trên xv6-riscv.
- Nhánh tích hợp được rà soát: `feat/scrum-107-integration`.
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

## 3. Kết quả kiểm thử SCRUM-103

| Mã | Nội dung kiểm thử | Kết quả | Bằng chứng |
|---|---|---|---|
| T01 | Khởi động hệ điều hành | PASS | [SCRUM-103 T01](week5_handoff_files/SCRUM-103_T01.log) |
| T02 | Thực thi chương trình user | PASS | [SCRUM-103 T02](week5_handoff_files/SCRUM-103_T02.log) |
| T03 | Cách ly không gian PID | PASS | [SCRUM-103 T03](week5_handoff_files/SCRUM-103_T03.log) |
| T04 | Giới hạn số lượng tiến trình | PASS | [SCRUM-103 T04](week5_handoff_files/SCRUM-103_T04.log) |
| T05 | Thu hồi quota tiến trình | PASS | [SCRUM-103 T05](week5_handoff_files/SCRUM-103_T05.log) |
| T06 | Ngăn chặn fork bomb có giới hạn | PASS | [SCRUM-103 T06](week5_handoff_files/SCRUM-103_T06.log) |
| T07 | Cấp phát RAM dưới giới hạn | PASS | [SCRUM-103 T07](week5_handoff_files/SCRUM-103_T07.log) |
| T08 | Từ chối cấp phát RAM vượt giới hạn | PASS | [SCRUM-103 T08](week5_handoff_files/SCRUM-103_T08.log) |
| T09 | Thu hồi bộ nhớ và rollback | SCRUM-103: PARTIAL; SCRUM-104 xác minh PHYSICAL PASS (4/4 ca, 12/12 lượt) | [SCRUM-103 T09](week5_handoff_files/SCRUM-103_T09.log); [SCRUM-104](week6_handoff_files/SCRUM-104_handoff.md); [trace và transcript](week6_handoff_files/T09_physical_oom_validation.txt) |
| T10 | Giới hạn thời gian CPU | PASS | [SCRUM-103 T10](week5_handoff_files/SCRUM-103_T10.log) |
| T11 | Làm mới quota CPU theo chu kỳ | PASS | [SCRUM-103 T11](week5_handoff_files/SCRUM-103_T11.log) |
| T12 | An toàn CPU trên nhiều hart | PASS chức năng trong workload; soft quota vượt mốc 3.000.000 ở 3-worker/2-quota (3.002.520) | [SCRUM-103 overshoot matrix](week5_handoff_files/SCRUM-103_T12_cpu_overshoot.log), [runner](week5_handoff_files/SCRUM-103_T12_runner.log) |
| T13 | Ngăn thoát khỏi thư mục gốc | PASS | [SCRUM-103 T13](week5_handoff_files/SCRUM-103_T13.log) |
| T14 | Cách ly nhiều container đồng thời | PASS | [SCRUM-103 T14](week5_handoff_files/SCRUM-103_T14.log) |
| T15 | Hủy và tái sử dụng container | PASS | [SCRUM-103 T15](week5_handoff_files/SCRUM-103_T15.log) |
| T16 | Kiểm thử hồi quy xv6 | PASS — `ALL TESTS PASSED` | [SCRUM-103 T16](week5_handoff_files/SCRUM-103_T16_usertests.log) |
| SCRUM-100.4 | Đóng FD kế thừa từ 3 trở lên qua `container-run` | PASS trong phạm vi launcher | [Regression SCRUM-100](week5_handoff_files/SCRUM-100_integration_regression.txt) |

Bằng chứng chạy lại SCRUM-103 dùng commit `bbf45f0fafda30835a989f450ec03046fee5d466`, cấu hình QEMU 128 MiB/3 harts, cùng filesystem sạch (SHA-256 ghi trong từng log). Lượt chạy với filesystem có fixture còn sót được giữ ở `SCRUM-103_combined_boot_attempt_invalid/` và không được tính. Xem [handoff SCRUM-103](week5_handoff_files/Scrum103_handoff.md).

## 4. Số liệu và kết luận trước SCRUM-103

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

SCRUM-100 chạy lại `memquotatest` và các pha CONTROL, QUOTA, WATCHDOG của M01–M04. Ở thời điểm đó PHYSICAL còn INCONCLUSIVE vì thiếu dấu vết trực tiếp từ allocator. SCRUM-104 sau đó ghi nhận `kalloc() == 0` từ đúng worker và call path, giải mã stack của build tương ứng, cùng rollback và cleanup trong 12/12 lượt độc lập. Vì vậy T09 hiện PASS trong phạm vi bốn trường hợp M01–M04 đã chạy; các biến thể OOM khác vẫn chưa được kiểm thử riêng. Xem [bàn giao SCRUM-104](week6_handoff_files/SCRUM-104_handoff.md).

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

## 5. Tổng kết SCRUM-103

- T01–T16 có 15 PASS, 1 PARTIAL, 0 FAIL, 0 BLOCKED, 0 INCONCLUSIVE. PHYSICAL là tiêu chí con của T09. Kết quả riêng: 4/4 INCONCLUSIVE.
- Overshoot: 45/45 lượt đo hợp lệ, đỉnh 3.001.321 đơn vị runtime, 1 lượt vượt mốc tham chiếu 3.000.000. Mốc D15 chưa được chứng minh là cận cứng.
- Soak: 3/3 vòng PASS trong cùng một boot. Mỗi vòng chạy lifecycle, bounded fork pressure, multi-container và CONTROL/QUOTA của M01–M04. Bộ đếm container được kiểm tra trước khi hủy descriptor trống. Sau mỗi vòng, host trả `HOST_OK`, RAM trống về 133.251.072 byte, có 3 slot tiến trình đang dùng và 7/7 slot container trống. [Log soak test](week5_handoff_files/week5_soak_test.txt)
- PHYSICAL được chạy độc lập trong regression, mỗi ca một lượt. M04 đo được 0 trang trống tại B2. D16 vẫn cần bằng chứng `kalloc() == 0` từ đúng worker và đường gọi, cùng tối thiểu ba lượt độc lập mỗi ca.

## 6. Hạn chế còn tồn tại

- CPU quota vẫn là soft quota.
- Có thể vượt ngân sách CPU trên nhiều hart.
- Tiến trình giữ inode sleeplock có thể bị throttle khi hết allowance. Ngưỡng 40 tick của F3 áp dụng cho các workload đã chạy.
- T15 lifecycle destroy/reuse đã triển khai và kiểm thử; xem log SCRUM98.
- Tại thời điểm SCRUM-103, physical OOM của M01–M04 còn thiếu bằng chứng allocator; SCRUM-104 sau đó xác minh 12/12 lượt. Các biến thể OOM khác chưa có kiểm thử riêng.
- `container-run` có tạo, dọn tự động, giữ bằng `-k`, hủy bằng `-d`, và liệt kê slot trống bằng `-l`; S1–S10 được ghi trong bằng chứng SCRUM98.

## 6. Kết quả container-run tuần 4 và số liệu tuần 4

SCRUM-96 hoàn thành các kịch bản S1–S10: PASS. Các commit thực hiện và kiểm thử là `1f2d682`, `fb0ff5c`, `848a066`; cả ba hash được xác nhận là commit của SCRUM-96. Nguồn: `docs/week4_handoff_files/Scrum96_handoff.md`, mục 2 và 4, cùng `docs/test_evidence/container_run_demo.txt`.

Thống kê tổng hợp của tuần 4: 14/16 PASS (87,5%), 1 PARTIAL PASS và 1 BLOCKED. Nguồn: phiên bản ma trận tại commit `cded322`, mục 5. Đây là số liệu tuần 4; không bao gồm kết quả cập nhật tuần 5 ở các hàng T09, T12 và T15 phía trên.

## 7. Kết luận

Các chức năng quản lý tiến trình, PID namespace,
cách ly thư mục gốc, giới hạn RAM và giới hạn CPU
đã được tích hợp và kiểm thử.

Hệ thống đã đạt phần lớn mục tiêu kỹ thuật tuần 4.

SCRUM-103 chạy lại T01–T16 và soak trên commit `440141a`. CPU quota vẫn là soft quota.

SCRUM-100 giữ trạng thái PARTIAL. Xem [báo cáo bàn giao](week5_handoff_files/SCRUM-100_handoff.md).

## 8. Kiểm chứng T12 tuần 6 — SCRUM-105

| Mã | Kết quả | Bằng chứng mới |
|---|---|---|
| T12 | PASS trong phạm vi soft quota | 45/45 lượt hợp lệ trên QEMU 3 hart. Đỉnh 2.988.863, 0/45 lượt vượt mốc tham chiếu D15. F3 đạt 6/6 phiên, đỉnh 7 tick trong ngưỡng 40 tick. [Overshoot và hồi quy](week6_handoff_files/T12_cpu_final_validation.txt) · [F3](week6_handoff_files/T12_sleeplock_final.txt) |

Worker tiến triển trong mọi lượt hợp lệ, `cputest` đạt 10/10 cửa sổ, và host phản hồi sau mỗi phiên. Các bài `cputest`, `cpusafetytest`, `cpuisotest`, `cpulocktest`, `multi_ctest`, `forktest` và `usertests -q` đều đạt trong đợt xác minh T12. Mốc 3.000.000 là tham chiếu D15. Cận cứng lý thuyết vẫn chưa được xác minh. [Bàn giao tuần 6](week6_handoff_files/SCRUM-105_handoff.md)

## 9. Cập nhật T09 tuần 6 — SCRUM-104

SCRUM-104 hoàn tất bằng chứng physical OOM còn thiếu của SCRUM-103. Bốn ca M01–M04 đạt 3/3 lượt mỗi ca trên QEMU 3 hart, 128 MiB. Mỗi lượt ghi nhận một lần `kalloc() == 0` trong worker đích, đường gọi được đối chiếu bằng stack trace của đúng build, và kiểm tra rollback/reap cùng khả năng tiếp tục của shell. Kết luận này thay thế trạng thái INCONCLUSIVE lịch sử của SCRUM-103; harness gốc vẫn in nhãn INCONCLUSIVE do không tiêu thụ trace chẩn đoán. Xem [handoff](week6_handoff_files/SCRUM-104_handoff.md) và [bằng chứng đầy đủ](week6_handoff_files/T09_physical_oom_validation.txt).
## 10. Hồi quy cuối và ổn định tài nguyên tuần 7 — SCRUM-110 giai đoạn B

Snapshot 880c2158084dfae3f1f1048dc4f46c961f37f5cc trên nhánh scrum-99-100 đã được SCRUM-109 chấp thuận theo xác nhận của đồng đội do người yêu cầu chuyển tiếp. Kernel và user programs được build từ bản xuất git archive. Guest chạy QEMU 3 hart, RAM 128 MiB, ảnh đĩa thử riêng. [Bàn giao SCRUM-110](week7_handoff_files/SCRUM-110_handoff.md)

| Phạm vi | Kết quả giai đoạn B | Bằng chứng |
|---|---|---|
| T01–T16 | 16/16 PASS | usertests -q trả ALL TESTS PASSED và HOST_OK. forktest và fdprobe launch closed đạt. [Regression](week7_handoff_files/week7_final_regression.txt) |
| T09 | PASS, Physical OOM theo bằng chứng đã lưu | 12/12 lượt CONTROL/QUOTA/WATCHDOG trên bản chuẩn. Bằng chứng đã lưu của SCRUM-104 và giai đoạn A đều đạt 12/12 lượt Physical OOM, mỗi ca M01–M04 đạt 3/3. Bộ xác minh được chạy lại trên cả hai bộ transcript. [Regression và đối chiếu](week7_handoff_files/week7_final_regression.txt) |
| T12 | PASS trong phạm vi soft quota | F3 6/6, đỉnh 5 tick trong ngưỡng 40 tick. Ma trận CPU 45/45 lượt hợp lệ, đỉnh 3.006.169, 2/45 lượt và 2/559 mẫu vượt D15. Giai đoạn A có một lượt vượt, đỉnh 3.005.869. Mốc 3.000.000 là tham chiếu D15. [Trace CPU](week7_handoff_files/week7_final_regression.txt) |
| Soak | 3/3 vòng PASS cùng boot | Sau mỗi vòng, RAM trống 133.251.072 byte, 3 slot tiến trình dùng và 61 slot trống, proc_count=3, pages_used=14, 7/7 slot container trống, HOST_OK. [Soak](week7_handoff_files/week7_soak_test.txt) |

### Phạm vi snapshot của SCRUM-110

Raw logs/handoff SCRUM-110 ghi snapshot `880c215`. Snapshot đó khác mã nguồn kernel và user hiện tại ở `fecee36` (bao gồm các thay đổi được nhập từ nhánh SCRUM-99/100). Vì vậy kết quả 16/16 và soak 3/3 ở trên chỉ áp dụng cho `880c215`; không dùng chúng để khẳng định full regression trên snapshot cuối tuần 7. Bản hiện tại có build/QEMU smoke SCRUM-109 và benchmark SCRUM-111 riêng.
