# SCRUM-100 — Bàn giao regression và bằng chứng

**Trạng thái Jira đề xuất: PARTIAL, chưa đủ điều kiện đóng.** Bản tích hợp chuyển FD isolation sang `container-run` của upstream. Tiêu chí physical OOM của M01–M04 còn thiếu bằng chứng trực tiếp từ allocator.

## Kết quả theo hạng mục

| Hạng mục | Kết quả | Bằng chứng |
|---|---|---|
| SCRUM-100.1 — Thiết kế D16 | Hoàn thành thiết kế mốc đo, điều kiện xác nhận OOM và quy trình thu hồi | [D16](../memory_accounting.md#9-d16--thiết-kế-fault-injection-bộ-nhớ-vật-lý-scrum-1001) |
| SCRUM-100.2 — Harness M01–M04 | CONTROL, QUOTA và WATCHDOG PASS. PHYSICAL INCONCLUSIVE | [Xác minh harness](SCRUM-100.2_harness_fix_verified.log) · [Regression T09](T09_memory_fault_injection.txt) |
| SCRUM-100.3 — Đóng FD kế thừa | `container-run` đóng FD 3 đến `NOFILE-1` sau `cont_enter()` và trước `exec()` | [Launcher](../../user/container-run.c) |
| SCRUM-100.4 — FD isolation | PASS ở cả đối chứng kế thừa và bản launcher đóng FD. FD 0–2 dùng được | [Đối chứng trước tích hợp](fd_isolation.txt) |
| SCRUM-100.5 — Regression và bàn giao | PASS cho các nhóm chạy trong đợt này. Không chạy lại PHYSICAL | [Regression T09](T09_memory_fault_injection.txt) · [FD regression](fd_isolation_regression.txt) |

## Regression trên upstream `d72e9d19`

Build `make -j8 CPUS=3 kernel/kernel fs.img`. Mỗi nhóm dùng ảnh đĩa thử riêng trên QEMU 3 hart, RAM 128 MiB. `fdprobe` gọi `/container-run -p 4 /fdroot /fdprobe closed`. Kết quả của launcher cũ nằm trong mục lịch sử bên dưới.

[Transcript regression trên bản tích hợp](SCRUM-100_integration_regression.txt). PHYSICAL giữ trạng thái INCONCLUSIVE và không chạy lại trong đợt này.

## Kết quả trước tích hợp với prototype `crun`

Build sạch bằng `make -j8 CPUS=3 kernel/kernel fs.img`. Mỗi nhóm dùng một bản sao ảnh đĩa riêng trên QEMU 3 hart, 128 MiB. Timeout phía host là 35 giây cho mỗi lần chờ console và 240 giây cho toàn bộ đợt chạy. So sánh SHA-256 xác nhận ảnh đĩa làm việc và log FD gốc giữ nguyên.

| Bài kiểm thử | Kết quả |
|---|---|
| `memquotatest` | PASS, 0 failures. Quota RAM, từ chối entry vượt quota và thu hồi container đạt |
| `forktest` | PASS, fork bị từ chối khi đầy bảng tiến trình và các child được reap |
| M01 — eager sbrk | CONTROL PASS · QUOTA PASS · WATCHDOG PASS · PHYSICAL INCONCLUSIVE |
| M02 — fork rollback | CONTROL PASS · QUOTA PASS · WATCHDOG PASS · PHYSICAL INCONCLUSIVE |
| M03 — exec rollback | CONTROL PASS · QUOTA PASS · WATCHDOG PASS · PHYSICAL INCONCLUSIVE |
| M04 — lazy allocation | CONTROL PASS · QUOTA PASS · WATCHDOG PASS · PHYSICAL INCONCLUSIVE |
| `pidns_test` | PASS, PID namespace độc lập, kill/wait đúng phạm vi và thu hồi sau khi namespace-init thoát |
| `forkbombtest` | PASS, giới hạn số tiến trình và thu hồi tài nguyên |
| `fdprobe launch closed` | PASS, `read(3)` và `fstat(3)` trả `-1`, FD 0–2 vẫn dùng được |
| `crun` với executable không tồn tại | PASS, trả status 127 và thu hồi container |

Sau mỗi nhóm, shell trả marker `REGRESSION_HOST_OK`. Không quan sát thấy kernel panic hoặc deadlock. Mẫu trước/sau có cùng **133.255.168 byte RAM trống và 3 slot tiến trình** khi chạy `test_sysinfo`. Ở mốc shell rảnh, QEMU monitor đọc các bộ đếm kernel theo layout ELF và xác nhận host có `proc_count=2`, `pages_used=9` ở cả hai mốc. Mọi container thử nghiệm active về `proc_count=0`, `pages_used=0`. Bảng file toàn cục trở về đúng một slot console với 6 tham chiếu, bằng baseline của shell và init. Đây là kiểm tra rò rỉ quan sát được ở cuối từng nhóm. Các descriptor container được cấp trong đợt thử vẫn tồn tại đến khi guest khởi động lại. [Transcript và snapshot](T09_memory_fault_injection.txt) · [Cleanup FD](fd_isolation_regression.txt)

## Bằng chứng giữ lại

- [Transcript regression T09](T09_memory_fault_injection.txt) và [transcript FD regression](fd_isolation_regression.txt) ghi kết quả trước tích hợp và snapshot trước/sau.
- [FD isolation gốc](fd_isolation.txt) ghi đối chứng đọc được 22 byte từ FD 3 và ca đóng FD trả lỗi.
- [Log harness đã sửa](SCRUM-100.2_harness_fix_verified.log) và [đối chứng trung gian](SCRUM-100.2_harness_fix_controls.log) ghi kết quả khi RAM còn dư.
- [Các lần thử physical ban đầu](SCRUM-100.2_initial_qemu.log), [log thiết lập GDB](SCRUM-100.2_gdb.log) và [phiên chẩn đoán GDB](SCRUM-100.2_gdb_confirmed.log) được giữ để truy vết. Nhãn PASS do harness cũ in dựa trên suy luận từ số trang trống. Phiên GDB chưa bắt được nhánh trả 0 của đúng worker.

## Tiêu chí còn thiếu và rủi ro

- Cần chạy chẩn đoán riêng theo D16, ghi PID/container, stack và điểm `kalloc() == 0` cho từng ca. M01 cần phân biệt cấp trang dữ liệu và bảng trang. M02 cần định vị lỗi dựng child hoặc sao chép image. M03 cần phân biệt cấp trang argv với dựng image. M04 cần khớp địa chỉ fault với worker và phân biệt thiếu trang dữ liệu với lỗi mapping.
- Cửa sổ 0 trang của M04 trên harness hiện tại và nhánh watchdog buộc dừng supervisor sau thời gian ân hạn chưa được kiểm chứng. Các lượt WATCHDOG trong đợt này giữ 16 trang khi RAM còn dư.
- FD 0–2 vẫn được kế thừa và có thể trỏ đến tài nguyên host. Workload khởi chạy ngoài `container-run` nằm ngoài phạm vi bảo vệ của launcher. Biện pháp ở launcher không thay thế cô lập FD ở cấp kernel.
- T15 của SCRUM-98 đã triển khai destroy/reuse. Launcher tích hợp giữ cơ chế cleanup của upstream.

Regression hiện chưa cho thấy lỗi đòi hỏi sửa kernel, cơ chế CPU quota hoặc sleeplock safeguard. Bước còn thiếu là thu bằng chứng physical OOM. Chỉ xem xét thay đổi kernel nếu phép đo tái hiện lỗi rollback, hoặc nếu yêu cầu cô lập FD được mở rộng sang mọi đường khởi chạy.
