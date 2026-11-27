# TUẦN 4: BÁO CÁO BÀN GIAO TÍCH HỢP TOÀN DIỆN (INTEGRATED HANDOFF)
## Đề tài: Lightweight Containers trên Hệ điều hành xv6-riscv

---

## 1. Tổng quan & Trạng thái Tích hợp Tuần 4

Trong tuần 4, nhóm đã hoàn thành toàn bộ các khối chức năng cô lập và giới hạn tài nguyên cốt lõi của lightweight container:
- **Root Isolation (SCRUM-92):** Khắc phục triệt để lỗi ranh giới filesystem (F1) khi container chưa cấu hình root.
- **PID Namespace (SCRUM-93):** Cung cấp không gian định danh PID ảo độc lập cho từng container, giữ nguyên Global PID cho kernel.
- **Memory Quota Enforcement (SCRUM-94):** Kiểm soát và thực thi trần bộ nhớ vật lý (trang 4 KB) cho container trên toàn bộ vòng đời tiến trình.
- **CPU Quota Safety & Runtime (SCRUM-95):** Đo lường thời gian thực tế (`r_time()`), hỗ trợ sub-tick accounting và kiểm soát tranh chấp đa hart.
- **Container Run Tool Prototype (SCRUM-96):** Xây dựng công cụ dòng lệnh `container-run` trong user-space, bảo đảm an toàn với quy trình 7 bước (0–6).
- **Integration & Final Regression (SCRUM-97):** Tích hợp toàn diện, mở rộng dung lượng filesystem (`FSSIZE = 4000`) và xác nhận 100% bài kiểm thử hồi quy.

### Trạng thái ma trận kiểm thử (T01 – T16):
- **PASS:** 14/16 test suites (14 PASS, 1 PARTIAL PASS, 1 BLOCKED; T15 bị BLOCKED).
  Nguồn: `docs/integration_test_matrix.md` tại commit `cded322`, bảng kiểm thử tuần 4, mục 5 (T01–T16).
- **PARTIAL PASS:** 1/16 (T12 - CPU soft quota trên môi trường đa hart).
- **Tỷ lệ PASS theo ma trận tuần 4:** 87,5% (14/16 test suites).
  Nguồn: `docs/integration_test_matrix.md` tại commit `cded322`, mục 5.

---

## 2. Bảng Ma Trận Công Việc Tuần 4 (Traceability Matrix)

| Task ID | Tên nhiệm vụ | Thành viên phụ trách | Trạng thái | Commit tiêu biểu | Bằng chứng kiểm thử chính |
|---|---|---|---|---|---|
| **SCRUM-92** | Container Root Isolation (Fix F1) | Nguyen Anh Tuan | Hoàn tất | `64af7a0`, `8f3a35f`, `267da59` | `T13_f1_enforcement.txt`, `F1_regression.txt` |
| **SCRUM-93** | Virtual PID Namespace | Nguyen Anh Tuan | Hoàn tất | `f3beffb`, `ec20c0d`, `62bd5df`, `5a26be7` | `T03_pid_namespace.txt`, `PID_namespace_regression.txt` |
| **SCRUM-94** | Memory Quota Enforcement | Vu Hoang Phuc | Hoàn tất | `e3a7fc7`, `d247973`, `1904330`, `9b23ab8` | `scrum94_memory_quota.log`, `scrum94_regression.log` |
| **SCRUM-95** | CPU Quota Safety & Runtime | Vu Hoang Phuc | Hoàn tất | `10407eb`, `89210d3`, `bb0fb1f`, `16da09e`, `1c09e0e` | `scrum95_cpu_runtime.log`, `scrum95_cpu_safety.log` |
| **SCRUM-96** | Container Run Tool Prototype | Nguyen Anh Tuan | Hoàn tất | `cda2e28`, `1f2d682`, `fb0ff5c`, `848a066` | `container_run_demo.txt`, `container_run_guide.md` |
| **SCRUM-97** | Integration & Final Regression | Vu Hoang Phuc | Hoàn tất | `5ebcbea`, `0b0a7e6`, `8b9b7c9`, `4de9a01`, `6cd8647` | `scrum97_final_build.log`, `scrum97_final_usertests.log` |

---

## 3. Kiến Trúc Kỹ Thuật Đạt Được & Chi Tiết Triển Khai Kernel

### 3.1. Phân hệ Cô lập Hệ thống tệp (Root Isolation & F1 Bug Fix - SCRUM-92)
- **Cơ chế phân giải đường dẫn (`kernel/fs.c: namex`):**
  - Mọi đường dẫn tuyệt đối (bắt đầu bằng `/`) trong tiến trình được đổi từ việc tham chiếu root toàn cục sang tham chiếu `p->root` của tiến trình (`p->root == 0` mặc định trỏ về root host).
  - Ngăn chặn vượt ranh giới qua thư mục cha (`..`): Khi tiến trình đang đứng tại thư mục `p->root`, thao tác phân giải `..` được ép giữ nguyên tại `p->root`, triệt tiêu hoàn toàn khả năng lùi về cây thư mục cha của host.
- **Khắc phục triệt để lỗ hổng F1 (`kernel/proc.c`):**
  - *Lỗ hổng cũ:* Trước tuần 4, tiến trình gọi `cont_enter()` vào container chưa được gán root (`c->root == 0`) vẫn thành công, khiến tiến trình ở trong container nhưng vẫn dùng root/cwd của host.
  - *Giải pháp kernel:* Trong `kcontainer_enter()`, kiểm tra dưới khóa `c->lock`: nếu `c->root == 0`, trả về `-1` ngay lập tức trước khi trừ quota hoặc gán `p->container`.
  - Trong `kcontainer_setroot()`, kernel áp đặt quy tắc bất biến: chỉ cho phép cấu hình root khi container chưa có bất kỳ tiến trình nào bên trong (`c->proc_count == 0`) và ID > 0, ngăn ngừa việc thay đổi ranh giới filesystem khi tiến trình đang chạy.

### 3.2. Phân hệ Không gian định danh tiến trình (Virtual PID Namespace - SCRUM-93)
- **Mô hình định danh 2 tầng:**
  - `p->pid` (Global PID): Tiếp tục là số nguyên duy nhất trên toàn hệ thống để kernel quản lý bảng `proc[64]`, lập lịch CPU và đồng bộ hóa qua lock.
  - `p->virtual_pid` (Virtual PID): Số hiệu tiến trình nhìn thấy từ bên trong container. Host container (ID 0) có `virtual_pid == pid` để giữ tương thích 100% với các công cụ hệ thống.
- **Cấp phát & Ánh xạ Virtual PID:**
  - Trong `struct container`, trường `next_virtual_pid` tăng đơn điệu (bắt đầu từ 1). Tiến trình đầu tiên vào container luôn nhận Virtual PID = 1 (`namespace-init`).
  - Hàm `process_visible_pid(viewer, target)`: Nếu `viewer` thuộc host, nhìn thấy `target->pid`. Nếu cùng container, nhìn thấy `target->virtual_pid`. Nếu khác container, trả về `-1`.
  - Hàm `global_pid_from_visible(viewer, vpid)`: Dịch Virtual PID mà tiến trình container truyền vào thành Global PID thực tế để kernel thực thi `kill()` hoặc `wait()`.
- **Vòng đời & Đóng Namespace an toàn:**
  - Các syscall `getpid()`, `wait()`, `kill()` đều được ánh xạ qua bộ dịch PID. Tiến trình trong container không thể can thiệp tiến trình container khác.
  - Khi tiến trình `namespace-init` (PID 1) gọi `kexit()`, kernel nhận diện lãnh đạo namespace kết thúc: đóng bộ cấp phát (`next_virtual_pid = 0`), gửi tín hiệu kết thúc các tiến trình còn lại trong container, và chuyển con mồ côi (orphans) về cho `init` của host thu hồi.

### 3.3. Phân hệ Giới hạn Bộ nhớ Vật lý (Physical Memory Quota Enforcement - SCRUM-94)
- **Kế toán trang nhớ theo Container (`kernel/proc.h`, `kernel/vm.c`):**
  - Mở rộng `struct container` với 2 trường: `max_pages` (ngưỡng tối đa, 0 = không giới hạn) và `pages_used` (số trang RAM vật lý 4 KB đang chiếm dụng). Bảo vệ bằng spinlock `c->lock`.
- **Các hàm điều phối trang nhớ:**
  - `kcontainer_reserve_pages(c, n)`: Kiểm tra an toàn chống tràn số nguyên (`pages_used + n < pages_used`). Nếu `max_pages > 0` và `pages_used + n > max_pages`, từ chối cấp phát (trả về `-1`). Nếu hợp lệ, tăng `pages_used` và trả về 0.
  - `kcontainer_release_pages(c, n)`: Giảm `pages_used` an toàn (không để số âm) khi trang được giải phóng.
- **Tích hợp toàn diện vào vòng đời bộ nhớ:**
  - *Cấp phát tĩnh (Eager Allocation):* Kiểm tra trong `growproc()` khi mở rộng heap bằng `sbrk()`.
  - *Cấp phát lười (Lazy Allocation):* Tích hợp vào `vmfault()`. Nếu container hết quota khi xảy ra page fault, trap handler sẽ từ chối cấp trang và đánh dấu process bị tiêu diệt (`killed = 1`).
  - *Nhân bản tiến trình (`kfork`):* Tính toán kích thước bộ nhớ cha `uvmcopy()`; nếu không đủ quota cho con, `kfork()` trả về `-1` ngay.
  - *Nạp chương trình (`kexec`):* Kiểm tra dung lượng ELF + stack + guard page; từ chối `exec` nếu vượt hạn mức.
  - *Thu hồi bộ nhớ (`freeproc`):* Giải phóng toàn bộ trang nhớ và hoàn trả quota tương ứng cho container.

### 3.4. Phân hệ Quản lý Thời gian CPU & Khóa an toàn (CPU Runtime Quota & Locking - SCRUM-95)
- **Đo lường thời gian thực (Runtime-based Accounting):**
  - Thay thế cơ chế đếm timer interrupt thô sơ bằng việc đọc trực tiếp thanh ghi chu kỳ thời gian phần cứng thông qua hàm `r_time()`.
  - Cho phép ghi nhận chính xác thời gian CPU của tiến trình ngay cả khi tiến trình thực thi nhỏ hơn 1 timer tick (`sub-tick accounting`).
- **Lập lịch bóp băng thông CPU (Throttling Scheduler):**
  - Trong `kernel/proc.c: scheduler()`, hàm `container_runtime_refresh()` cập nhật thời gian chạy tích lũy `cpu_used_runtime` và làm mới chu kỳ khi qua `cpu_period_ticks`.
  - Khi `cpu_used_runtime >= limit`, scheduler tự động bỏ qua (skip) các tiến trình thuộc container đó, nhường CPU cho host và các container khác.
- **Thứ tự khóa an toàn (Lock Ordering):**
  - Áp đặt thứ tự bất biến: `wait_lock` $\rightarrow$ `p->lock` $\rightarrow$ `c->lock`.
  - Tuyệt đối không giữ `c->lock` khi thực hiện các thao tác có thể sleep hoặc thao tác disk I/O (`iput`, `begin_op`, `kalloc`, `swtch`, `yield`).

### 3.5. Công cụ Quản trị Dòng lệnh trong User-space (`container-run` - SCRUM-96)
- **Quy trình an toàn 7 bước (0 – 6):**
  - Bước 0: Parse và kiểm tra tính hợp lệ của tham số dòng lệnh.
  - Bước 1: Pre-flight check phía host (`open` và `fstat` kiểm tra `<root>` là `T_DIR`, `<root>/<cmd>` là `T_FILE`). Nếu lỗi, dừng ngay và **không gọi `cont_create`**, bảo vệ nguyên vẹn 7 slot container.
  - Bước 2: Tạo container `cont_create(max_proc)`.
  - Bước 3: Cấu hình tài nguyên `cont_set_mem` và `cont_set_cpu`.
  - Bước 4: Thiết lập root `cont_setroot`. Khóa cứng ranh giới filesystem trước khi có tiến trình bước vào.
  - Bước 5: `fork()`. Con gọi `cont_enter` và `exec`. Cha tuyệt đối không gọi `cont_enter` để giữ quyền host.
  - Bước 6: Cha `wait(&status)` thu hồi con, in thống kê và trả mã thoát chuẩn.
- **Tính năng mở rộng:** Cờ `-l` giám sát 8 slot container; cờ `-i <id>` cho phép chạy tiếp trong container đang active.

### 3.6. Mở rộng Dung lượng Filesystem (SCRUM-97)
- Phát hiện bài kiểm thử `writebig` trong `usertests` làm cạn kiệt block ổ đĩa do hệ thống bổ sung nhiều binary kiểm thử mới.
- Khắc phục triệt để bằng cách nâng tham số `FSSIZE` trong `kernel/param.h` từ `2000` lên `4000` blocks, bảo đảm toàn bộ suite kiểm thử hồi quy chạy mượt mà.

---

## 4. Ma Trận Kiểm Thử Tích Hợp Toàn Bộ Hệ Thống (T01 – T16)

| Mã | Hạng mục kiểm thử | Công cụ / Test Case | Kết quả | Ghi chú kỹ thuật |
|---|---|---|---|---|
| **T01** | Tạo container & proc count | `ctest` | **PASS** | Tạo container thành công, ID 1..7 |
| **T02** | Giới hạn số tiến trình | `ctest`, `bench_proc`, `forkbombtest` | **PASS** | Bị chặn chính xác khi đạt `max_proc` |
| **T03** | PID Namespace độc lập | `pidns_test` | **PASS** | Hai container cùng có PID 1 ảo; cô lập kill |
| **T04** | Kế thừa Container qua fork | `ctest`, `roottest` | **PASS** | Tiến trình con tự động thuộc container cha |
| **T05** | Thu hồi Process Quota | `ctest` | **PASS** | Quota được hoàn trả ngay khi tiến trình thoát |
| **T06** | Ngăn chặn Fork Bomb | `forkbombtest` | **PASS** | Giam giữ fork bomb, host duy trì 100% ổn định |
| **T07** | Cấp phát bộ nhớ dưới Quota | `memquotatest` | **PASS** | Cấp phát trong hạn mức hoạt động bình thường |
| **T08** | Chặn cấp phát vượt Memory | `memquotatest`, `container-run -m` | **PASS** | `sbrk` và `exec` bị từ chối khi vượt `max_pages` |
| **T09** | Thu hồi Memory Quota | `memquotatest` | **PASS** | `pages_used` giảm về 0 sau khi process giải phóng |
| **T10** | Giới hạn CPU Quota | `cputest`, `container-run -c` | **PASS** | Bóp băng thông CPU chính xác theo tỷ lệ ticks |
| **T11** | Độc lập chu kỳ CPU giữa các cont | `cpuisotest` | **PASS** | Hai container chạy CPU quota độc lập |
| **T12** | An toàn CPU Quota đa hart | `cpusafetytest`, `cpulocktest` | **PARTIAL** | Soft quota; có độ lệch nhỏ trên 3 harts |
| **T13** | Cô lập Filesystem Root | `roottest`, `ptest_neg`, `container-run` | **PASS** | Chặn đứng `..`, chặn đường dẫn host |
| **T14** | Đa Container đồng thời | `multi_ctest` | **PASS** | Chạy song song 2 container khác root & quota |
| **T15** | Tái sử dụng Container ID | - | **BLOCKED** | xv6 chưa có syscall `cont_destroy` |
| **T16** | Kiểm thử hồi quy toàn diện | `usertests -q` | **PASS** | `ALL TESTS PASSED`, `HOST_OK` |

---

## 5. Hướng Dẫn Vận Hành & Demo Toàn Bộ Hệ Thống

### 5.1. Build và khởi động QEMU
```bash
make clean
make fs.img
make qemu
```

### 5.2. Khởi tạo Fixture cơ bản
```text
$ setupc1
PASS: /c1 root fixture ready
```

### 5.3. Chuẩn bị các chương trình thử nghiệm vào `/c1`
```text
$ copyfile /cat /c1/cat
$ copyfile /ls /c1/ls
$ copyfile /bench_proc /c1/bench_proc
$ copyfile /bench_cpu /c1/bench_cpu
$ copyfile /bench_mem /c1/bench_mem
```

### 5.4. Các lệnh kiểm thử tính năng tiêu biểu
- **Khởi chạy cơ bản:**
  ```text
  $ container-run /c1 /echo hello
  hello
  ```
- **Kiểm thử giới hạn Process Quota:**
  ```text
  $ container-run -p 1 /c1 /bench_proc
  (Kết quả: 100/100 lần fork bị từ chối)
  ```
- **Kiểm thử giới hạn CPU Quota (Throttle 25%):**
  ```text
  $ container-run -c 5:20 /c1 /bench_cpu
  (Kết quả: tốc độ xử lý giảm tương ứng tỷ lệ 5/20)
  ```
- **Kiểm thử cô lập Filesystem:**
  ```text
  $ container-run /c1 /cat /outside.txt
  cat: cannot open /outside.txt
  ```
- **Giám sát trạng thái 8 slot container:**
  ```text
  $ container-run -l
  ```

---

## 6. Danh Mục Hồ Sơ & Tài Liệu Bàn Giao Tuần 4

- **Tài liệu kiến trúc & thiết kế:**
  - [docs/week4_handoff_files/architecture_week4.md](file:///home/tuan/xv6_lab/xv6-riscv/docs/week4_handoff_files/architecture_week4.md)
  - [docs/container_run_design.md](file:///home/tuan/xv6_lab/xv6-riscv/docs/container_run_design.md)
  - [docs/pid_namespace_design.md](file:///home/tuan/xv6_lab/xv6-riscv/docs/pid_namespace_design.md)
  - [docs/memory_accounting.md](file:///home/tuan/xv6_lab/xv6-riscv/docs/memory_accounting.md)
  - [docs/cpu_quota_design.md](file:///home/tuan/xv6_lab/xv6-riscv/docs/cpu_quota_design.md)
- **Tài liệu hướng dẫn sử dụng:**
  - [docs/container_run_guide.md](file:///home/tuan/xv6_lab/xv6-riscv/docs/container_run_guide.md)
- **Báo cáo tiến độ tổng kết:**
  - [docs/week4_handoff_files/Week4_Progress_Report.md](file:///home/tuan/xv6_lab/xv6-riscv/docs/week4_handoff_files/Week4_Progress_Report.md)
- **Hồ sơ bàn giao chi tiết từng nhiệm vụ:**
  - [Scrum92_handoff.md](file:///home/tuan/xv6_lab/xv6-riscv/docs/week4_handoff_files/Scrum92_handoff.md)
  - [Scrum93_handoff.md](file:///home/tuan/xv6_lab/xv6-riscv/docs/week4_handoff_files/Scrum93_handoff.md)
  - [Scrum94_handoff.md](file:///home/tuan/xv6_lab/xv6-riscv/docs/week4_handoff_files/Scrum94_handoff.md)
  - [Scrum95_handoff.md](file:///home/tuan/xv6_lab/xv6-riscv/docs/week4_handoff_files/Scrum95_handoff.md)
  - [Scrum96_handoff.md](file:///home/tuan/xv6_lab/xv6-riscv/docs/week4_handoff_files/Scrum96_handoff.md)
  - [Scrum97_handoff.md](file:///home/tuan/xv6_lab/xv6-riscv/docs/week4_handoff_files/Scrum97_handoff.md)
