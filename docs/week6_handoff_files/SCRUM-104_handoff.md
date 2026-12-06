# SCRUM-104 — Complete Physical Memory Fault Verification (T09)

**Kết quả T09 PHYSICAL: PASS 4/4 ca, 12/12 lượt độc lập.** Trên QEMU 3 hart, 128 MiB, mỗi lượt ghi được đúng một lần `kalloc() == 0` trong worker đích. Tất cả lượt đạt tiêu chí rollback, thu hồi trang và slot tiến trình, và shell tiếp tục chạy sau cleanup. [Transcript, giải mã stack và cách tái lập](T09_physical_oom_validation.txt)

| Ca | Đường gọi nhận `kalloc() == 0` | Kết quả quan sát | Kết luận |
|---|---|---|---|
| M01 — eager `sbrk` | `sys_sbrk → growproc → uvmalloc_accounted → uvmalloc` | Cấp và map 512 trang trước lỗi. `sbrk` trả lỗi, break và sentinel giữ nguyên. | PASS 3/3 |
| M02 — `fork` | `sys_fork → kfork → uvmcopy_accounted → uvmcopy` | Sao chép 506 trang trước lỗi tại VA `0x1fa000`. `fork` trả lỗi, dữ liệu cha giữ nguyên và `wait` xác nhận không có child để reap. | PASS 3/3 |
| M03 — `exec` | `sys_exec → kexec → uvmalloc_accounted → uvmalloc` | Map 500 trang của segment đang dựng trước lỗi. `exec` trả lỗi, image cũ tiếp tục chạy, break và sentinel giữ nguyên. | PASS 3/3 |
| M04 — lazy store fault | `usertrap → vmfault` | VA `0x306000` khớp đích harness và `stval`. Reservation được trả trước khi worker thoát với status `-1`. | PASS 3/3 |

## Vì sao bằng chứng tuần 5 chưa đủ

- SCRUM-100.2 từng dùng RAM trống và kết quả syscall để suy ra physical OOM. Phiên GDB ghi timeout với M01/M02, đối chứng quota M03 báo lỗi, M04 còn 17.889 trang dù nhắm 0, và log debugger có lỗi ngắt kết nối. Phiên này chưa ghi được lần allocator trả 0 đúng PID và stack. Bản tích hợp SCRUM-100 chạy lại CONTROL, QUOTA, WATCHDOG nhưng bỏ qua PHYSICAL. [Bàn giao SCRUM-100](../week5_handoff_files/SCRUM-100_handoff.md) · [Log GDB](../week5_handoff_files/SCRUM-100.2_gdb_confirmed.log)
- SCRUM-103 chạy một lượt PHYSICAL mỗi ca. M01–M03 từ chối thao tác từ mốc 512 trang trống. M04 báo 0 trang tại barrier rồi chết do store page fault. Cả bốn có cleanup sạch. Các mẫu trước và sau syscall, kể cả mẫu 0 trang của M04, chưa xác định được lần `kalloc()` thất bại ở vị trí nào. Harness in `evidence=GDB_REQUIRED` và giữ nhãn INCONCLUSIVE theo thiết kế. [Regression SCRUM-103](../week5_handoff_files/week5_final_regression.txt) · [Ma trận tích hợp](../integration_test_matrix.md)

## Phương pháp và thu hồi tài nguyên

`memhog` giữ trang vật lý thật trong guest. M01–M03 bắt đầu thao tác với 512 trang dự phòng để đi qua setup và cấp phát một phần. M04 dùng cửa sổ cạn sâu giới hạn 8 tick của hog. Kernel chẩn đoán chỉ ghi trace sau khi `kalloc()` đọc freelist rỗng dưới lock. Trace ghi PID toàn cục, container và các địa chỉ trả về trong kernel stack. Giải mã bằng ELF của đúng build để xác định call site. Fault injection chủ động trả 0 khi có thể vẫn còn trang và chỉ xác minh đường xử lý lỗi. Các lượt này dùng physical OOM thật trong allocator xv6.

- M01–M03 có B2/B3 trùng nhau về `pages_used`, `proc_count`, slot toàn cục và số trang trống. B2/B3 lần lượt có `pages_used=774/1542/774` theo ca, `proc_count=1`, `nproc=6` và 512 trang trống.
- M04 có B2 là 0 trang trống. Ngay sau khi trả reservation, trace ghi `pages_used=774` và `proc_count=1` bằng B2. Sau reap, guest có 781 trang trống và 5 slot. Container về `pages_used=0`, `proc_count=0` sau reap trong cả bốn ca.
- B0/B4 trùng nhau trong cả 12 lượt: 31.761 trang trống, 3 slot, host `pages_used=783`, host `proc_count=3`. Probe cấp phát, chạm và trả một trang thành công. Hai lệnh `test_sysinfo` trước/sau cho cùng 133.251.072 byte và 3 slot. Shell trả `HOST_OK`.

## Regression trên build chẩn đoán

CONTROL và QUOTA đạt 12/12 lượt cho mỗi chế độ. WATCHDOG đạt 4/4, `memquotatest` báo 0 lỗi, `forktest` và `test_sysinfo` đạt. Lượt đầu `usertests -q` chạm giới hạn chờ console 150 giây tại `lazy_alloc`. Lượt chạy lại dùng ảnh riêng và giới hạn 900 giây, trả `ALL TESTS PASSED` và `HOST_OK`. [Transcript regression](T09_physical_oom_validation.txt)

## Phạm vi và file bàn giao

Các ca T09 đã chạy đạt tiêu chí. Các biến thể OOM ở cấp bảng trang, trapframe, trang argv, hoặc kill cưỡng bức khi guest đang cạn RAM thật chưa được thử riêng. WATCHDOG dùng đối chứng RAM dư để kiểm tra timeout và cleanup. Kết luận PASS của đợt này dựa trên trace đã kiểm chứng cùng transcript. Harness gốc vẫn in INCONCLUSIVE cho pha PHYSICAL vì không tự đọc trace.

Nhánh làm việc hiện có là `scrum-99-100`, HEAD `440141a`. Build lấy mã từ workspace hiện tại để bảo toàn ngữ cảnh SCRUM-103. Chỉ bản sao dưới `/tmp` có thay đổi ở `kernel/kalloc.c`, `kernel/vm.c` và thứ tự in log trong `user/memfaulttest.c`. Mỗi guest dùng một bản sao riêng của ảnh thử mới build. Workspace chỉ thêm hai file bàn giao trong `docs/week6_handoff_files/` gồm báo cáo này và `T09_physical_oom_validation.txt`.
