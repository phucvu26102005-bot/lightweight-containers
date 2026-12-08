# SCRUM-112 — Bàn giao 4.2 và 4.3

**Vũ Hoàng Phúc — Hoàn thành 4.2 và 4.3.** Bảy demo nghiệm thu và một ca áp lực fork bổ sung đều đạt trong một boot. Snapshot đã xác minh là 880c2158084dfae3f1f1048dc4f46c961f37f5cc, nhánh scrum-99-100. Build từ bản xuất git archive và dùng QEMU 3 hart, 128 MiB, ảnh đĩa riêng. [Kịch bản](SCRUM-112_phuc_demo_preparation.md) · [Console](SCRUM-112_phuc_demo_evidence.txt)

## Bảng nghiệm thu

| Mã | Chức năng | Kết quả | Slot được hủy | Chênh lệch sau dọn |
|---|---|---|---|---|
| 4.2-A | Vòng đời container | PASS | 1 (thủ công ở lượt giữ, tự động ở lượt tái sử dụng) | 0 cho mọi chỉ số, HOST_OK |
| 4.2-B | Giới hạn tiến trình | PASS | 1 | 0 cho mọi chỉ số, HOST_OK |
| 4.2-B bổ sung | Áp lực fork có giới hạn | PASS | 1 | 0 cho mọi chỉ số, HOST_OK |
| 4.2-C | PID namespace | PASS | 1, 2, 3 | 0 cho mọi chỉ số, HOST_OK |
| 4.2-D | Cách ly root và quyền host | PASS | 1, 2, 3 | 0 cho mọi chỉ số, HOST_OK |
| 4.2-E | Đóng FD kế thừa | PASS | 1 (launcher tự hủy) | 0 cho mọi chỉ số, HOST_OK |
| 4.3-A | Giới hạn bộ nhớ | PASS | 1, 2 | 0 cho mọi chỉ số, HOST_OK |
| 4.3-B | Giới hạn CPU | PASS (soft quota) | 1 | 0 cho mọi chỉ số, HOST_OK |

Sau mỗi demo, hệ thống trả HOST_OK, RAM trống về **133.251.072 byte**, có **3 slot tiến trình dùng, 61 slot trống**, proc_count host=3, pages_used host=14 và **7/7 slot container trống**. Mọi descriptor còn active đều được kiểm proc_count=0 và pages_used=0 trước khi hủy. Shell trở lại sau mọi lệnh. Không ghi nhận panic hay deadlock trong phạm vi demo.

## Trình diễn trước giảng viên

Có thể chạy trực tiếp cả bảy demo. Bắt đầu bằng setupc1 và đo mốc tài nguyên. Thứ tự đề xuất và lệnh trọng tâm ở dưới. Các lệnh dọn slot và đo lại sau từng phần có trong kịch bản.

| Thứ tự | Chức năng | Lệnh trọng tâm |
|---|---|---|
| 1 | Vòng đời | container-run -k -v -p 3 /c1 /echo SCRUM112_KEEP, container-run -d 1, container-run -v -p 3 /c1 /echo SCRUM112_REUSE |
| 2 | Process quota | ctest |
| 3 | PID namespace | pidns_test |
| 4 | Root và quyền host | roottest, chroottest /c1, ptest_neg |
| 5 | FD kế thừa | mkdir /fdroot, copyfile /fdprobe /fdroot/fdprobe, echo FD_ISOLATION_SENTINEL > /outside.txt, fdprobe launch closed |
| 6 | Memory quota | memquotatest |
| 7 | CPU quota | cputest |

lifetest và forkbombtest là ca bổ sung đã chạy, có thể để dành khi cần thêm bằng chứng. fdprobe xác nhận launcher đóng FD 3. roottest cho thấy FD đã mở trước chroot có thể còn dùng được. CPU 5/20 ghi 111.582.000 vòng lặp trong container, 399.948.000 trên host và tiến triển trong cả 10 cửa sổ của lần đo này.

## Phạm vi xác nhận

- **Physical OOM — NOT RUN trong demo.** Dùng kết quả đã lưu của SCRUM-104/110, mỗi bộ 12/12 lượt. Demo trực tiếp kiểm quota và rollback bằng memquotatest. [Bàn giao SCRUM-110](SCRUM-110_handoff.md)
- **Ma trận 45 lượt CPU — NOT RUN trong demo.** SCRUM-110 giai đoạn B đã ghi 45/45 hợp lệ, hai lượt vượt D15 và đỉnh 3.006.169. Demo mới xác nhận tiến triển của worker và phản hồi host. CPU là soft quota, D15 3.000.000 là tham chiếu thực nghiệm. [Ma trận kiểm thử](../integration_test_matrix.md)
- Phạm vi bàn giao là hai mục 4.2 và 4.3 do Phúc phụ trách.

## Tệp bàn giao

- [SCRUM-112_phuc_demo_preparation.md](SCRUM-112_phuc_demo_preparation.md)
- [SCRUM-112_phuc_demo_evidence.txt](SCRUM-112_phuc_demo_evidence.txt)
- [SCRUM-112_phuc_handoff.md](SCRUM-112_phuc_handoff.md)

Đối chiếu hash của bằng chứng tuần 7 và ma trận có sẵn. Ghi chú về hướng dẫn cũ còn nêu chưa có cont_destroy đã được cập nhật trong kịch bản dựa trên mã và kết quả chạy. Chỉ thêm ba tệp bàn giao. git diff --check đạt.
