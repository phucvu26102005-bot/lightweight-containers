# SCRUM-96: Container Run Tool Prototype — Handoff

## 1. Mục tiêu & Acceptance Criteria

### Mục tiêu
Xây dựng công cụ tiện ích user-space `container-run` để tạo, cấu hình tài nguyên và khởi chạy chương trình bên trong lightweight container từ xv6 shell.

### Acceptance Criteria
- [x] **AC-1:** Có thể tạo và chạy chương trình trong container qua công cụ user-space (Bằng chứng: S1, S4, S5, S6, S8).
- [x] **AC-2:** Container root được thiết lập an toàn trước khi tiến trình đi vào (Bằng chứng: S1, S8, `roottest`).
- [x] **AC-3:** Cấu hình process, CPU và memory quota được truyền đúng qua API (Bằng chứng: S4, S5, S6).
- [x] **AC-4:** Trường hợp lỗi được xử lý an toàn, không làm hỏng shell host (Bằng chứng: S2, S3, S7, S10).
- [x] **AC-5:** Có đầy đủ demo, mã nguồn, log và tài liệu hướng dẫn (Bằng chứng: `user/container-run.c`, `docs/container_run_design.md`, `docs/test_evidence/container_run_demo.txt`, `docs/container_run_guide.md`).

---

## 2. Trạng thái Sub-tasks

| Sub-task | Trạng thái | Commit | Ghi chú |
|---|---|---|---|
| 5.1 Design CLI | Hoàn tất | `cda2e28` | Thiết kế chi tiết CLI, quy trình an toàn 0-6, xử lý edge case tại `docs/container_run_design.md`. |
| 5.2 Implement container-run | Hoàn tất | `1f2d682` | Cài đặt `user/container-run.c` đầy đủ tính năng; build sạch và kiểm thử cơ bản PASS. |
| 5.3 Integration demo | Hoàn tất | `fb0ff5c` | Thực nghiệm đầy đủ 10 kịch bản S1–S10 và regression tests, log lưu tại `docs/test_evidence/container_run_demo.txt`. |
| 5.4 Documentation | Hoàn tất | `848a066` | Soạn thảo toàn văn hướng dẫn sử dụng `docs/container_run_guide.md` và hoàn tất handoff. |

---

## 3. Quyết định Kỹ thuật Chính

1. **Quy trình an toàn 7 bước (0–6):**
   - Tách biệt kiểm tra cú pháp và pre-flight check phía host trước khi gọi `cont_create`. Điều này ngăn chặn việc lãng phí 7 slot container do lỗi gõ lệnh hoặc file không tồn tại.
   - Luôn thiết lập `cont_setroot` trước khi `fork` và `cont_enter`.
   - Tiến trình cha tuyệt đối không bao giờ gọi `cont_enter` để giữ toàn vẹn quyền hạn host.
2. **Quy ước Quota CPU $0:period$:**
   - Được xác định là **hợp lệ** và biểu thị trạng thái **không giới hạn CPU (unthrottled)**, hoàn toàn khớp với logic kernel `limit = cpu_quota_ticks * CPU_TICK_RUNTIME = 0` (bỏ qua throttle).
3. **Mở rộng tính năng `-i <id>` và `-l`:**
   - Triển khai `-l` để quan sát trạng thái 8 slot container qua `cont_info`.
   - Triển khai `-i <id>` cho phép chạy thêm tiến trình vào container đã tạo sẵn, giúp tiết kiệm slot trong các kịch bản demo phức tạp.

---

## 4. Bằng chứng & Log Kiểm thử Chi tiết

Toàn văn log thực nghiệm được lưu tại: [docs/test_evidence/container_run_demo.txt](file:///home/tuan/xv6_lab/xv6-riscv/docs/test_evidence/container_run_demo.txt).

### 4.1. Bảng Chi Tiết 10 Kịch Bản Kiểm Thử Tích Hợp (S1 – S10)

| Kịch bản | Kịch bản làm gì | Thứ tự các lệnh thực hiện | Giải thích các lệnh & Cơ chế thực thi | Kết quả thực tế & Trạng thái |
|---|---|---|---|---|
| **Kịch bản 1 (S1): Khởi chạy cơ bản** | Tạo container mới và chạy chương trình `/echo` bên trong container với root `/c1`. Không giới hạn tài nguyên. | 1. `$ setupc1`<br/>2. `$ container-run /c1 /echo hello` | - `setupc1`: Khởi tạo fixture `/c1`, `/c1/echo`, `/outside.txt`.<br/>- `container-run`: Pre-flight kiểm tra `/c1` và `/c1/echo` tồn tại $\rightarrow$ gọi `cont_create(0)` nhận ID 1 $\rightarrow$ `cont_setroot(1, "/c1")` $\rightarrow$ `fork()` $\rightarrow$ con gọi `cont_enter(1)` và `exec("/echo")` $\rightarrow$ cha `wait()` nhận exit code 0. | In `hello`<br/>Mã thoát: 0<br/>**PASS** |
| **Kịch bản 2 (S2): Root không hợp lệ** | Kiểm tra cơ chế an toàn pre-flight khi người dùng chỉ định thư mục root không tồn tại. | 1. `$ container-run /no_such_dir /echo`<br/>2. `$ container-run -l` | - Lệnh 1: Bước pre-flight dùng `open("/no_such_dir", O_RDONLY)` thất bại. Công cụ báo lỗi và `exit(1)` ngay, **chưa gọi `cont_create`**.<br/>- Lệnh 2: Liệt kê danh sách slot container để chứng minh slot không bị mất lãng phí. | Báo lỗi `root '/no_such_dir' does not exist`.<br/>Bảng container không tăng thêm ID nào.<br/>**PASS** |
| **Kịch bản 3 (S3): Thiếu binary trong Root** | Kiểm tra cơ chế an toàn pre-flight khi lệnh không có sẵn bên trong thư mục root. | 1. `$ container-run /c1 /no_such_cmd`<br/>2. `$ container-run -l` | - Lệnh 1: Pre-flight ghép đường dẫn `/c1/no_such_cmd` và mở file từ host. File không tồn tại $\rightarrow$ báo lỗi và dừng, không gọi `cont_create`.<br/>- Lệnh 2: Kiểm tra bảng slot container qua `cont_info`. | Báo lỗi `command '/no_such_cmd' not found in root '/c1'`.<br/>Số slot container bảo toàn nguyên vẹn.<br/>**PASS** |
| **Kịch bản 4 (S4): Giới hạn Process Quota** | Áp đặt hạn mức tối đa 1 tiến trình (`max_proc = 1`) và kiểm tra khả năng chặn `fork` bên trong container. | 1. `$ copyfile /bench_proc /c1/bench_proc`<br/>2. `$ container-run -p 1 /c1 /bench_proc` | - `copyfile`: Sao chép binary benchmark từ host vào `/c1`.<br/>- `container-run -p 1`: Tạo container với `max_proc = 1`. Tiến trình chính chạy `bench_proc` chiếm 1 slot (`proc_count = 1`). Khi `bench_proc` gọi `fork()` 100 lần, kernel kiểm tra `proc_count >= max_proc` (1 >= 1) nên từ chối toàn bộ 100 lần. | In kết quả benchmark:<br/>`Fork attempts: 100`<br/>`Successful forks: 0`<br/>`Failed forks: 100`<br/>**PASS** |
| **Kịch bản 5 (S5): Giới hạn CPU Quota** | Áp đặt giới hạn CPU quota 5 ticks trên chu kỳ 20 ticks (tỷ lệ 25%) và so sánh tốc độ xử lý với host. | 1. `$ copyfile /bench_cpu /c1/bench_cpu`<br/>2. `$ bench_cpu` (chạy trên host)<br/>3. `$ container-run -c 5:20 /c1 /bench_cpu` | - Lệnh 2: Đo hiệu năng baseline tại host.<br/>- Lệnh 3: CLI gọi `cont_set_cpu(cid, 5, 20)`. Trong kernel, `scheduler()` theo dõi thời gian chạy thực tế `cpu_used_runtime`. Khi container dùng hết 5 ticks ngân sách trong chu kỳ 20 ticks, scheduler sẽ bỏ qua không cấp CPU cho container đến chu kỳ kế. | Host: 6019 it/tick.<br/>Container: 1555 it/tick.<br/>Tỷ lệ: $1555 / 6019 = 25.83\%$ (khớp tỷ lệ bóp 25%).<br/>**PASS** |
| **Kịch bản 6 (S6): Giới hạn Memory Quota** | Đặt trần bộ nhớ vật lý `max_pages = 8` (32 KB) và chạy chương trình đòi hỏi nhiều RAM hơn hạn mức. | 1. `$ copyfile /bench_mem /c1/bench_mem`<br/>2. `$ container-run -v -m 8 /c1 /bench_mem` | - `container-run -v -m 8`: Thiết lập `max_pages = 8`. Tiến trình con gọi `exec("/bench_mem")`. Binary `bench_mem` có kích thước ~36 KB đòi hỏi ít nhất 11 trang RAM (code + data + stack + guard). Khi `exec` gọi cấp phát trang, `kcontainer_reserve_pages()` phát hiện vượt quá 8 trang nên từ chối, hủy `exec`. | Báo lỗi `exec '/bench_mem' failed in container 4`.<br/>Kernel ngăn chặn vượt bộ nhớ ngay từ bước nạp binary.<br/>**PASS** |
| **Kịch bản 7 (S7): Tham số sai quy cách** | Kiểm tra tính bền vững của bộ parser tham số và bảo vệ shell host không bị ảnh hưởng. | 1. `$ container-run -c 30:20 /c1 /echo`<br/>2. `$ container-run -p -1 /c1 /echo`<br/>3. `$ container-run`<br/>4. `$ ls` | - Lệnh 1: Bắt lỗi logic $quota > period$ (30 > 20).<br/>- Lệnh 2: Bắt lỗi số âm cho `max_proc`.<br/>- Lệnh 3: Bắt lỗi thiếu tham số bắt buộc, in Usage.<br/>- Lệnh 4: Xác nhận shell host vẫn nguyên vẹn, nhận lệnh và chạy bình thường. | Lệnh 1: Báo `invalid cpu quota:period`.<br/>Lệnh 2: Báo `invalid max_proc`.<br/>Lệnh 3: In Usage.<br/>Lệnh 4: `ls` chạy bình thường.<br/>**PASS** |
| **Kịch bản 8 (S8): Cô lập Filesystem** | Kiểm tra ranh giới filesystem: tiến trình trong container không thể truy cập tập tin nằm ngoài thư mục root. | 1. `$ copyfile /cat /c1/cat`<br/>2. `$ cat /outside.txt` (host)<br/>3. `$ container-run /c1 /cat /outside.txt` | - Lệnh 2: Host mở `/outside.txt` bình thường vì file nằm ở root host.<br/>- Lệnh 3: Tiến trình con đã chuyển `p->root` sang `/c1`. Hàm `namex()` phân giải `/outside.txt` bắt đầu từ `/c1`. Do `/c1/outside.txt` không tồn tại, syscall `open` trả về `-1`. | Host in: `secret`.<br/>Container in: `cat: cannot open /outside.txt`.<br/>**PASS** |
| **Kịch bản 9 (S9): Liệt kê & Quản lý (-l)** | Kiểm tra chức năng giám sát trạng thái 8 slot container của hệ thống mà không cần đụng mã kernel. | 1. `$ container-run -l` | - Duyệt từ slot 0 đến 7, gọi `cont_info()`. Đọc và xuất các trường `id`, `active`, `proc_count/max_proc`, `cpu_quota/period`, `pages_used/max_pages`. | In bảng trực quan chi tiết toàn bộ các container đã tạo từ S1 đến S8.<br/>**PASS** |
| **Kịch bản 10 (S10): Xử lý Cạn slot Container** | Kiểm tra phản ứng an toàn của hệ thống khi sử dụng hết toàn bộ 7 slot container khả dụng của xv6. | 1. `$ container-run /c1 /echo slot5`<br/>2. `$ container-run /c1 /echo slot6`<br/>3. `$ container-run /c1 /echo slot7`<br/>4. `$ container-run /c1 /echo slot8_fail`<br/>5. `$ ls` | - Lệnh 1-2: Sử dụng nốt các slot 6 và 7 (slot 1..5 đã dùng ở các bài test trước).<br/>- Lệnh 3-4: Đã hết 7 slot container, `cont_create()` trả về `-1`. CLI bắt mã lỗi `-1`, không crash, in cảnh báo hết slot và `exit(1)`.<br/>- Lệnh 5: Xác nhận shell host hoàn toàn ổn định. | Báo lỗi `cannot create container: no free slots available or not host`.<br/>Shell host vẫn nhận lệnh `ls` bình thường.<br/>**PASS** |

---

### 4.2. Bảng kết quả kiểm thử hồi quy (Regression Verification)

| Bộ kiểm thử | Số ca lỗi | Trạng thái |
|---|---|---|
| `roottest` | 0 failures | **PASS** |
| `chroottest /c1` | 0 failures | **PASS** |
| `ptest_neg` | 0 failures | **PASS** |
| `ctest` | 0 failures | **PASS** |
| `forktest` | 0 failures | **PASS** |

---

### 4.3. Hướng Dẫn Chạy Nhanh Các Lệnh Demo Tiêu Biểu

#### 1. Khởi động môi trường:
```bash
make fs.img && make qemu
```

#### 2. Kịch bản chạy cơ bản (`/c1 /echo hello`):
```text
$ setupc1
PASS: /c1 root fixture ready

$ container-run /c1 /echo hello
hello
```

#### 3. Kịch bản giới hạn tiến trình (`-p 1 /c1 /bench_proc`):
```text
$ copyfile /bench_proc /c1/bench_proc
Copy completed

$ container-run -p 1 /c1 /bench_proc
=== PROCESS BENCHMARK ===
Fork attempts: 100
Successful forks: 0
Failed forks: 100
Elapsed ticks: 1
CHECK: process benchmark
```
*(Giải thích: `copyfile` đưa binary vào `/c1/bench_proc`. Khi chạy với `-p 1`, tiến trình chính đã chiếm quota 1 process nên toàn bộ 100 lần `fork()` bên trong bị kernel từ chối).*

#### 4. Kịch bản giới hạn CPU Quota (`-c 5:20 /c1 /bench_cpu`):
```text
$ copyfile /bench_cpu /c1/bench_cpu
Copy completed

$ container-run -c 5:20 /c1 /bench_cpu
=== CPU BENCHMARK ===
Elapsed ticks: 101
Iterations: 157059
Iterations/tick: 1555
```
*(Giải thích: Tốc độ xử lý giảm từ ~6019 it/tick xuống ~1555 it/tick, bám sát hạn mức 25% CPU).*

#### 5. Quan sát trạng thái các container:
```text
$ container-run -l
```

---

## 5. Rủi ro & Phát hiện Kỹ thuật
- Khi container process (PID 1 trong namespace) kết thúc, namespace bị đóng theo thiết kế SCRUM-93. Cờ `-i <id>` sẽ bị từ chối vào container nếu PID 1 của container đó đã exit.
- `exec` của xv6 yêu cầu tối thiểu số trang tương ứng kích thước ELF + stack + guard page. Với `-m 8`, các binary lớn hơn 8 trang (như `bench_mem` ~ 36 KB) sẽ bị chặn ngay tại bước `exec`.

---

## 6. Tổng kết Danh sách Commit Task SCRUM-96

1. `cda2e28` - `docs: Design CLI` (Thiết kế chi tiết CLI, quy trình an toàn 0-6)
2. `1f2d682` - `feat: Implement container-run` (Hiện thực mã nguồn `user/container-run.c` và tích hợp `Makefile`)
3. `fb0ff5c` - `test: Integration demo` (Bằng chứng thực nghiệm 10 kịch bản S1–S10 và regression tests)
4. `848a066` - `docs: Documentation` (Tài liệu hướng dẫn sử dụng và hoàn tất handoff)

*Trạng thái:* Toàn bộ 4 sub-tasks và 5 Acceptance Criteria của task SCRUM-96 đã hoàn thành xuất sắc. Nhánh `main` sạch sẽ và sẵn sàng để người dùng push và cập nhật Jira.
