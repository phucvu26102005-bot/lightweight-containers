# SCRUM-112 — Kịch bản trình diễn 4.2 và 4.3

Phụ trách **Vũ Hoàng Phúc**. Chạy trên QEMU RISC-V virt, **3 hart, 128 MiB**, với ảnh đĩa thử riêng. Bản dựng lấy từ commit `880c2158084dfae3f1f1048dc4f46c961f37f5cc` đã được SCRUM-109 duyệt theo xác nhận chuyển tiếp trong SCRUM-110. [Bằng chứng chạy thử](SCRUM-112_phuc_demo_evidence.txt)

## Chuẩn bị trước buổi demo

Chạy khối này từ repository `~/lightweight-containers-scrum-99-100` trên máy host. `fs.img` là ảnh nguồn sau khi build, còn QEMU sử dụng `demo.img`.

```bash
set -eo pipefail
demo_dir=$(mktemp -d /tmp/scrum112-demo.XXXXXX)
git archive 880c2158084dfae3f1f1048dc4f46c961f37f5cc | tar -x -C "$demo_dir"
cd "$demo_dir"
make -j4 CPUS=3 kernel/kernel fs.img
cp fs.img demo.img
qemu-system-riscv64 -machine virt -bios none -kernel kernel/kernel \
  -m 128M -smp 3 -nographic -global virtio-mmio.force-legacy=false \
  -drive file=demo.img,if=none,format=raw,id=x0 \
  -device virtio-blk-device,drive=x0,bus=virtio-mmio-bus.0
```

Trong xv6, chạy `setupc1` một lần trên ảnh mới. Lệnh tạo `/c1/test.txt`, `/c1/echo` và `/outside.txt` với nội dung `secret`. Chạy khối đo tài nguyên dưới đây lúc bắt đầu và sau từng demo, sau khi xử lý các descriptor còn active.

```text
test_sysinfo
container-run -l
echo HOST_OK
```

Mốc trên ảnh thử là 133.251.072 byte RAM trống, 3 slot tiến trình đang dùng, 61 slot trống, hàng host ID 0 có `proc_count=3` và `pages_used=14`, 7/7 slot container trống. Nếu danh sách còn container active, chỉ hủy ID có cả hai bộ đếm bằng 0. Nếu tài nguyên khác mốc, ghi chênh lệch và dừng trước demo kế tiếp. Nếu console bị treo hoặc có panic, lưu log, đóng guest và boot bằng bản sao mới của `fs.img`. Với QEMU `-nographic`, dùng `Ctrl-a x` để thoát. Giữ ảnh cũ nếu cần chẩn đoán.

## Thứ tự trình diễn đề xuất

Chạy một boot theo thứ tự **lifecycle → process quota → PID namespace → root → FD → RAM → CPU**. Có thể trình diễn trực tiếp cả bảy phần. Nếu thời gian ngắn, dùng `container-run` cho lifecycle, `ctest` cho process quota và giữ `lifetest`, `forkbombtest` làm bằng chứng dự phòng đã chạy thử. `cputest` đo trong 10 cửa sổ 20 tick và mất khoảng 22 giây trên guest.

### 4.2-A — Vòng đời container

Chứng minh container tạo được, chạy `/echo`, trả tài nguyên khi workload thoát và tái sử dụng ID sau khi hủy.

```text
container-run -k -v -p 3 /c1 /echo SCRUM112_KEEP
container-run -l
container-run -d 1
container-run -v -p 3 /c1 /echo SCRUM112_REUSE
lifetest
```

`-k` giữ descriptor sau khi lệnh thoát. `-v` in số tiến trình và trang còn dùng. Hàng ID 1 có `0/3` tiến trình và `0/0` trang trước khi hủy. Lần tạo tiếp theo dùng lại ID 1 và launcher tự hủy. `lifetest` thêm 100 chu kỳ và kiểm từ chối hủy khi còn tiến trình sống hoặc zombie. Nếu `-d 1` bị từ chối, xem lại ID và bộ đếm. `-i` chỉ dùng được khi PID 1 còn sống. Phạm vi là bảy slot container ngoài host, với hủy chỉ áp dụng cho container rỗng.

### 4.2-B — Giới hạn tiến trình

```text
ctest
container-run -l
container-run -d 1
```

`ctest` tự tạo container root `/` với quota 3. Tiến trình chính chiếm một chỗ, hai fork đầu thành công, fork thứ ba bị chặn. Sau hai lượt reap, count về 1 và fork lại thành công. Nếu cần kiểm thêm tải có kiểm soát, chạy `forkbombtest`, rồi `container-run -l` và `container-run -d 1` khi rỗng. Bài bổ sung tự đặt quota 8 và giới hạn độ sâu 5. Khi demo lỗi, dùng bảng slot để xác định descriptor, chờ tiến trình kết thúc và kiểm bộ đếm trước khi hủy. Kết quả áp dụng cho quota tiến trình đồng thời của từng container.

### 4.2-C — PID namespace

```text
pidns_test
container-run -l
container-run -d 1
container-run -d 2
container-run -d 3
```

Bộ test tự dựng ba container root `/`. Hai namespace có leader tự thấy PID 1 và cùng có worker PID 2. A kill/wait worker của A trước khi B kill/wait PID 2 của B. Ca thứ ba kiểm thu hồi khi namespace-init thoát. Nếu test treo, lưu console và thử lại trên ảnh mới. Dùng bộ test để đồng bộ các worker. Phạm vi gồm PID nhìn thấy qua `getpid`, PID được cấp qua fork và tra cứu kill/wait trong các namespace được dựng.

### 4.2-D — Cách ly root và quyền host

```text
roottest
chroottest /c1
ptest_neg
container-run -l
container-run -d 1
container-run -d 2
container-run -d 3
```

`roottest` cần fixture `setupc1`, đọc `/test.txt` và thử đường dẫn tuyệt đối lẫn `..` tới file host. `chroottest` nhận đúng một đối số root rồi đổi cwd sang `/`. `ptest_neg` kiểm quyền tạo và cấu hình container từ tiến trình đã vào container. Nếu fixture sai, dùng ảnh mới và chạy lại `setupc1`. Chạy phần này trước FD vì FD cần ghi lại `/outside.txt` trên ảnh thử. Root giới hạn phân giải đường dẫn. Descriptor đã mở trước chroot có thể còn dùng được, như chính `roottest` xác nhận.

### 4.2-E — Đóng FD kế thừa qua launcher

```text
mkdir /fdroot
copyfile /fdprobe /fdroot/fdprobe
echo FD_ISOLATION_SENTINEL > /outside.txt
fdprobe launch closed
```

Dạng `launch closed` mở file host trên FD 3 trước khi gọi `container-run`; chế độ probe trong container gọi `read` và `fstat` trên FD đó trước khi mở file khác. Cả hai trả `-1`; FD 0–2 vẫn hoạt động. Kiểm `FDPROBE_SETUP` để xác nhận fixture trước khi kết luận. Nếu fixture sai hoặc đã chạy lại `mkdir`, khởi động từ ảnh sạch. Đây là hành vi của `container-run`, đóng FD từ 3 trở lên sau `cont_enter` và trước `exec`. Phạm vi là workload đi qua launcher, còn đường gọi trực tiếp `chroot` hoặc `cont_enter` có hành vi FD riêng.

### 4.3-A — Giới hạn bộ nhớ

```text
memquotatest
container-run -l
container-run -d 1
container-run -d 2
```

Bộ test không nhận tham số, tự đặt quota 32 trang cho container chính và quota 1 trang cho ca từ chối entry. Kiểm cấp phát eager, trang lazy đã chạm, từ chối cấp phát/fork/exec vượt quota và thu hồi về 0 sau khi reap. Nếu kiểm tra lỗi, đọc dòng `FAIL` đầu tiên và đối chiếu `pages_used` trước khi quyết định hủy. Phạm vi trình diễn là từ chối do quota và rollback. Physical OOM dùng bằng chứng SCRUM-104/110 đã lưu, ngoài lượt chạy trực tiếp. [Bằng chứng Physical OOM](../week6_handoff_files/T09_physical_oom_validation.txt)

### 4.3-B — Giới hạn CPU

```text
cputest
container-run -l
container-run -d 1
```

Bộ test tự đặt quota 5/20 tick, chạy workload đối chiếu ở host và in tiến triển trong 10 cửa sổ. Khi chiếu, nhìn `HOST_PROGRESS`, số vòng lặp của A/B và `zero_windows=0`. Nếu thiếu cửa sổ, host đứng hoặc kết quả báo lỗi, lưu log và chạy lại ở guest riêng. Số vòng lặp thay đổi giữa lần chạy. CPU là soft quota. SCRUM-110 ghi 45/45 lượt đo hợp lệ, có hai lượt vượt mốc tham chiếu D15 3.000.000 và đỉnh 3.006.169. Cận cứng chưa được xác minh. [Bàn giao SCRUM-110](SCRUM-110_handoff.md)

## Ghi chú cú pháp

Cú pháp được đối chiếu trực tiếp với mã. `container-run` hỗ trợ `-k`, `-v`, `-p`, `-m`, `-c quota:period`, `-l`, `-d ID` và `-i ID` khi namespace-init còn sống. `lifetest`, `ctest`, `forkbombtest`, `pidns_test`, `roottest`, `ptest_neg`, `memquotatest` và `cputest` chạy như bộ test tự động, không có đối số demo. `chroottest /c1` và `fdprobe launch closed` dùng đối số rõ ràng. Phần giới hạn trong hướng dẫn cũ còn ghi chưa có `cont_destroy`; mã tại snapshot và transcript bên dưới xác nhận `-d` hoạt động. [Hướng dẫn container-run](../container_run_guide.md)

## Kết quả và trích đoạn console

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

### 4.2-A — Vòng đời container

```
container-run: container 1 created
SCRUM112_KEEP
container-run: container 1 finished (proc_count=0, cpu_used=0, pages_used=0)
container-run: container 1 destroyed
container-run: container 1 created
SCRUM112_REUSE
container-run: container 1 finished (proc_count=0, cpu_used=0, pages_used=0)
container-run: container 1 destroyed
PASS create-destroy-reuse
PASS 100-create-enter-exit-destroy-cycles
```

### 4.2-B — Giới hạn tiến trình

```
Container 1: count=1, max=3, active=1, max_pages=64, pages_used=5
Created child PID 2
Created child PID 3
fork returned -1 at attempt 3
Container 1: count=3, max=3, active=1, max_pages=64, pages_used=15
Child reaped
Child reaped
Container 1: count=1, max=3, active=1, max_pages=64, pages_used=5
PASS: fork succeeded after quota release
Container 1: count=1, max=3, active=1, max_pages=64, pages_used=5
=== Container Test Finished: 0 failures ===
```

### 4.2-B bổ sung — Áp lực fork có giới hạn

```
FORK_RESULT: accepted=7 rejected=9 peak=8
PASS: process and memory recovered
=== T06 FORK BOMB TEST: 0 failures ===
```

### 4.2-C — PID namespace

```
T03-01 distinct host-visible leader PIDs: PASS
T03-02 two independent namespace PID 1s: PASS
T03-05/06 namespace A kill and wait: PASS
T03-06/08 namespace B isolation and kill: PASS
T03-07 namespace-init exit/reap: PASS
=== T03 result: 0 failure(s) ===
```

### 4.2-D — Cách ly root và quyền host

```
PASS: open /test.txt
PASS: blocked /outside.txt
PASS: blocked ../outside.txt
PASS: chdir .. stays at container root
PASS: pre-opened fd remains usable after chroot
PASS: open /test.txt
PASS: blocked /outside.txt
PASS: open /test.txt
PASS: blocked /outside.txt
=== ROOT TEST FINISHED: 0 failures ===
chroot succeeded
chdir to new root succeeded
PASS: container cannot set CPU quota
=== PERMISSION TEST FINISHED: 0 failures ===
```

### 4.2-E — Đóng FD kế thừa

```
FDPROBE_SETUP path=/outside.txt fd=3 inode=53 bytes=22
FDPROBE_FD3 read=-1 fstat=-1 inode=-1 marker_match=0
FDPROBE_CHECK stdin=1 stdout=1 stderr=1 outside_hidden=1
FDPROBE_RESULT expected=closed status=PASS
container-run: container 1 destroyed
```

### 4.3-A — Giới hạn bộ nhớ

```
PASS: Accounting increased by 4 pages
PASS: Only 2 touched pages accounted
PASS: Allocation above quota rejected
PASS: No quota leak after rejected fork
PASS: Old image preserved after exec failure
PASS: Container pages_used returned to zero
PASS: Container proc_count returned to zero
=== MEMORY QUOTA TEST: 0 failures ===
```

### 4.3-B — Giới hạn CPU

```
HOST_PROGRESS: tick 440
HOST_PROGRESS: tick 460
HOST_PROGRESS: tick 480
HOST_PROGRESS: tick 500
HOST_PROGRESS: tick 520
HOST_PROGRESS: tick 540
HOST_PROGRESS: tick 560
HOST_PROGRESS: tick 580
HOST_PROGRESS: tick 600
HOST_PROGRESS: tick 620
A window 1 (20 ticks): 12280000 iterations
A window 2 (20 ticks): 9681000 iterations
A window 3 (20 ticks): 11763000 iterations
A window 4 (20 ticks): 10638000 iterations
A window 5 (20 ticks): 11931000 iterations
A window 6 (20 ticks): 10285000 iterations
A window 7 (20 ticks): 10109000 iterations
A window 8 (20 ticks): 12469000 iterations
A window 9 (20 ticks): 11703000 iterations
A window 10 (20 ticks): 10723000 iterations
RESULT: container A iterations=111582000 zero_windows=0
RESULT: host B iterations=399948000
=== CPU QUOTA TEST PASS ===
```

[Transcript đầy đủ](SCRUM-112_phuc_demo_evidence.txt)
