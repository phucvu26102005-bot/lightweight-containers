# SCRUM-110 — Hồi quy cuối và ổn định tài nguyên

Giai đoạn B đạt **16/16 ca hồi quy và 3/3 vòng soak**. Snapshot là commit 880c2158084dfae3f1f1048dc4f46c961f37f5cc trên nhánh scrum-99-100. Người yêu cầu chuyển tiếp xác nhận của đồng đội rằng commit đã được SCRUM-109 rà soát và chấp thuận. SHA đã được xác minh trong Git local. [Regression](week7_final_regression.txt) · [Soak](week7_soak_test.txt)

## Tiêu chí nghiệm thu

| Tiêu chí | Kết quả | Bằng chứng |
|---|---|---|
| Xác minh snapshot SCRUM-109 | Đạt | SHA trùng HEAD, xuất bằng git archive vào /tmp. |
| Build kernel và user programs | Đạt | QEMU 3 hart, RAM 128 MiB, ảnh đĩa riêng. Hash bản chuẩn và trace CPU khớp giai đoạn A. |
| T01–T16 và hồi quy bổ sung | Đạt | 16/16 PASS. forktest, usertests -q và fdprobe launch closed đạt. |
| T09 Physical OOM | Đạt theo bằng chứng đối chiếu | Bằng chứng đã lưu của SCRUM-104 và giai đoạn A đều đạt 12/12 lượt Physical OOM, mỗi ca M01–M04 đạt 3/3. Bộ xác minh được chạy lại trên cả hai bộ transcript. Giai đoạn B chạy mới 12/12 lượt CONTROL/QUOTA/WATCHDOG. [SCRUM-104](../week6_handoff_files/T09_physical_oom_validation.txt) |
| T12 soft quota | Đạt trong phạm vi soft quota | F3 6/6, đỉnh 5 tick trong ngưỡng 40 tick. Ma trận CPU 45/45 lượt hợp lệ, đỉnh 3.006.169, 2/45 lượt và 2/559 mẫu vượt D15. |
| Soak và tài nguyên | Đạt | 3/3 vòng trong cùng boot. Mỗi vòng trả HOST_OK và mọi chỉ số về baseline. |
| Tài liệu và Git | Đạt | Đã lưu hai log, báo cáo và bổ sung mục tuần 7 vào ma trận. Mã production, log preliminary và sửa đổi có sẵn được giữ nguyên. |

## So sánh với giai đoạn A

| Chỉ số | Giai đoạn A | Giai đoạn B |
|---|---|---|
| T01–T16 | 16/16 PASS | 16/16 PASS |
| Soak | 3/3 PASS | 3/3 PASS |
| F3 | 6/6, đỉnh 22 tick | 6/6, đỉnh 5 tick |
| Ma trận CPU | 45/45 hợp lệ | 45/45 hợp lệ |
| Overshoot cao nhất | 3.005.869 | 3.006.169 |
| Lượt vượt D15 | 1/45 | 2/45 |
| Mẫu vượt D15 | 1/560 | 2/559 |

Giai đoạn A có 1/45 lượt và 1/560 mẫu vượt D15. Quota 10/20, 3 worker, lượt 2, chu kỳ chỉ số 0 ghi runtime 13.005.869 và overshoot 3.005.869. [Regression giai đoạn A](SCRUM-110_preliminary_regression.txt)

- Quota 2/20, 3 worker, lượt 1, chu kỳ 1, runtime 5.003.947, overshoot 3.003.947.
- Quota 2/20, 3 worker, lượt 5, chu kỳ 0, runtime 5.006.169, overshoot 3.006.169.
Đợt CPU đầu dùng nhầm baseline RAM bản chuẩn. Khi khởi chạy lại, hai bộ chạy còn dùng trùng tên ảnh đĩa và log. Ma trận chính thức được chuyển sang thư mục riêng. Các log thử đọc được được giữ ở cuối tệp, ngoài thống kê 45 lượt. Bản trace khởi động với 133.246.976 byte như giai đoạn A. Ma trận chính thức đo baseline trên từng boot trace, xác nhận 5 descriptor rỗng, hủy chúng và kiểm lại đủ slot, RAM và HOST_OK.
Các mẫu đọc được từ các log chạy thử đều nằm trong mốc D15.

Các nhóm hồi quy, soak, ma trận CPU và usertests có một phần thời gian chạy đồng thời trên host. Ma trận CPU chạy tối đa sáu QEMU của ma trận chính thức đồng thời, trên 9 boot riêng, mỗi boot đo 5 lượt nối tiếp. Các giá trị đỉnh là số đo theo từng đợt. Lần đầu T13, bộ chạy tìm nhầm token CHROOT khi guest đã báo chroot và chdir thành công. Đã sửa điều kiện trong /tmp, chạy lại toàn bộ T13 trên ảnh mới và lưu cả hai transcript.

## Tài nguyên sau mỗi vòng

| Vòng | RAM trống (byte) | Slot tiến trình dùng | Slot tiến trình trống | proc_count host | pages_used host | Slot container trống | HOST_OK |
|---|---|---|---|---|---|---|---|
| baseline | 133.251.072 | 3 | 61 | 3 | 14 | 7/7 | Có |
| 1 | 133.251.072 | 3 | 61 | 3 | 14 | 7/7 | Có |
| 2 | 133.251.072 | 3 | 61 | 3 | 14 | 7/7 | Có |
| 3 | 133.251.072 | 3 | 61 | 3 | 14 | 7/7 | Có |

Mỗi vòng kiểm và hủy 9/9 descriptor trống. multi_ctest tự xác minh thu hồi và hủy hai container. [Soak giai đoạn B](week7_soak_test.txt)

## Tệp thay đổi

- [week7_final_regression.txt](week7_final_regression.txt)
- [week7_soak_test.txt](week7_soak_test.txt)
- [SCRUM-110_handoff.md](SCRUM-110_handoff.md)
- [integration_test_matrix.md](../integration_test_matrix.md)

## Vấn đề còn lại

- T12 đạt trong phạm vi soft quota. D15 3.000.000 đơn vị CSR time là mốc tham chiếu thực nghiệm. Cận cứng chưa được chứng minh. Bằng chứng hiện tại chưa xác định nguyên nhân phần vượt mốc ở giai đoạn A.
- Kết luận ổn định tài nguyên áp dụng cho ba vòng và workload đã ghi.
