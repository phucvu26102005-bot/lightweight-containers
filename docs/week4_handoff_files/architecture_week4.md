# Kiến trúc Lightweight Containers – Tuần 4

## 1. Mục tiêu

Xây dựng cơ chế container nhẹ trên xv6-riscv
nhằm cách ly tiến trình, thư mục gốc và giới hạn
tài nguyên sử dụng.

## 2. Kiến trúc tổng thể

Hệ thống gồm các thành phần:

- Giao diện user-space.
- Giao diện system call.
- Bộ quản lý container.
- Bộ quản lý tiến trình.
- PID namespace.
- Bộ quản lý bộ nhớ.
- Bộ lập lịch CPU.
- Hệ thống tập tin.

Các container sử dụng chung kernel xv6.

## 3. Giao diện system call

- cont_create(): Tạo container.
- cont_enter(): Đưa tiến trình vào container.
- cont_info(): Truy vấn trạng thái container.
- cont_setroot(): Cấu hình thư mục gốc.
- cont_set_mem(): Cấu hình giới hạn RAM.
- cont_set_cpu(): Cấu hình giới hạn CPU.
- cont_destroy(): Hủy container rỗng và giải phóng slot để tái sử dụng.

## 4. Quản lý tiến trình

Mỗi container quản lý số lượng tiến trình
thông qua proc_count và max_proc.

Yêu cầu fork bị từ chối khi vượt giới hạn.

Slot tiến trình được thu hồi khi wait()
hoàn thành quá trình reap.

## 5. PID namespace

Mỗi container có không gian PID riêng.

Tiến trình đầu tiên có virtual PID bằng 1.

Kernel sử dụng PID toàn cục để quản lý
tiến trình ở mức hệ thống.

## 6. Quản lý bộ nhớ

Bộ đếm pages_used phản ánh số trang vật lý
thuộc image tiến trình trong container.

Giới hạn được kiểm tra trước khi cấp phát.

Hỗ trợ eager allocation, lazy allocation,
fork, exec và thu hồi bộ nhớ.

## 7. Quản lý CPU

CPU runtime được đo bằng r_time().

Runtime được cộng dồn giữa các lần context switch.

Container hết ngân sách sẽ bị scheduler
tạm thời bỏ qua cho đến chu kỳ tiếp theo.

Timer interrupt vẫn thực hiện chức năng preemption.

Host container không bị throttle.

## 8. Cách ly hệ thống tập tin

Mỗi container có thư mục root riêng.

Các đường dẫn được phân giải trong giới hạn root.

Tiến trình con kế thừa root của tiến trình cha.

Container chưa cấu hình root không được phép enter.

## 9. Đồng bộ và khóa

Các bộ đếm tài nguyên được bảo vệ bằng
container spinlock.

Không giữ container lock qua swtch().

Thứ tự khóa liên quan:

    wait_lock -> p->lock -> container->lock

## 10. Môi trường thực thi

- QEMU RISC-V.
- 3 hart.
- RAM: 128 MiB.
- Filesystem: 4000 blocks sau điều chỉnh.

## 11. Giới hạn của kiến trúc

- Chưa hỗ trợ strict CPU quota.
- Chưa loại bỏ hoàn toàn rủi ro sleeplock.
- File descriptor chỉ được lọc qua launcher `container-run`; chưa có cách ly ở cấp kernel cho mọi đường khởi chạy.
- Memory quota không tính toàn bộ kernel overhead.

## 12. Kết luận

Kiến trúc tuần 4 đã tích hợp các chức năng chính
của Lightweight Containers và có bằng chứng
kiểm thử cho phần lớn yêu cầu kỹ thuật.

Các hạn chế được ghi nhận để tiếp tục phát triển
trong những tuần tiếp theo.

## 13. Cập nhật vòng đời container và launcher (tuần 5)

- `cont_destroy(id)` chỉ thành công với container active nhưng không còn process và không còn trang user được tính quota. Kernel tách root reference và đánh dấu slot inactive dưới lock, sau đó thả inode reference ngoài lock. `kcontainer_create()` có thể khởi tạo lại slot đã hủy. Nguồn: `kernel/proc.c`, `kcontainer_destroy()`/`kcontainer_create()`; [SCRUM98 handoff](../week5_handoff_files/Scrum98_handoff.md), mục 3–4.
- `container-run` tự dọn container sau khi child đã kết thúc và được reap; thời hạn chờ cleanup là 10 tick. `-k` giữ slot, `-d <id>` hủy slot rỗng và `-l` liệt kê trạng thái/slot trống. Nếu cleanup timeout hoặc accounting chưa về 0, launcher báo và giữ container. Nguồn: `user/container-run.c`; [SCRUM98 handoff](../week5_handoff_files/Scrum98_handoff.md), mục 1 và 5.
- Việc đóng FD kế thừa diễn ra trong user-space: launcher gọi `cont_enter()`, đóng FD 3 đến `NOFILE-1`, rồi `exec()`. FD 0–2 tiếp tục được kế thừa. Kernel chưa thêm chính sách đóng FD theo container. Nguồn: `user/container-run.c`; [SCRUM-100 handoff](../week5_handoff_files/SCRUM-100_handoff.md), mục 3.

## 14. Kết quả tuần 5 và trạng thái còn lại

- Lifecycle destroy/reuse và `lifetest` đã merge; T15 đạt PASS. Nguồn: `docs/week5_handoff_files/Scrum98_handoff.md`, commits `bedef4a`, `ebf7075`, `dffd5e9`.
- CPU runtime được tính bằng `r_time()` quanh các lần chuyển ngữ cảnh; quota vẫn là soft quota. Trong SCRUM-99.6 có một lượt vượt mốc tham chiếu 3.000.000 đơn vị runtime (đỉnh 3.001.804), nên mốc này chưa được chứng minh là cận cứng. SCRUM-99.3 vẫn có điều kiện và chưa triển khai. Nguồn: `docs/cpu_quota_design.md`, mục 12.4; `docs/week5_handoff_files/SCRUM-99.6_cpu_overshoot.txt`.
- SCRUM-100 FD isolation đạt PASS trong phạm vi `container-run`. Các bài physical OOM M01–M04 vẫn INCONCLUSIVE vì thiếu bằng chứng trực tiếp từ allocator. Nguồn: `docs/week5_handoff_files/SCRUM-100_handoff.md`, mục 1–2; `docs/integration_test_matrix.md`, T09 và SCRUM-100.4.
- Các hạng mục 2.3, 2.5 và Task 5 chưa làm; không có commit hoặc evidence trong handoff tuần 5 xác nhận hoàn thành các hạng mục này.
