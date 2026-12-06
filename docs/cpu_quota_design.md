# SCRUM-64.3 - CPU Quota Design

> Các mục 1–10 là bản thiết kế ban đầu và ghi lại trạng thái tại thời điểm soạn. Phần triển khai hiện hành được mô tả ở các mục 11–12 và đối chiếu với `kernel/proc.c`; mục 10 không còn là trạng thái hiện tại.

## 1. Muc tieu

Chot thiet ke co che gioi han CPU theo container trong xv6-riscv.
Cac truong du lieu va API user da co khung tu SCRUM-89; accounting,
period reset va scheduler enforcement chua duoc trien khai.

## 2. Trang thai kernel hien tai

- QEMU su dung 3 hart.
- Moi hart khoi tao timer trong kernel/start.c.
- Timer duoc xu ly boi devintr() va clockintr().
- Chi hart 0 tang bien ticks toan cuc.
- usertrap() va kerneltrap() goi yield() khi co timer interrupt.
- scheduler() chon tien trinh RUNNABLE.
- struct container da co cac truong cpu_period_ticks, cpu_quota_ticks,
  cpu_used_ticks va cpu_period_start; logic accounting va enforcement
  chua duoc trien khai.

## 3. Muc tieu accounting

Phan biet:
- Wall-clock ticks: ticks toan cuc, dung cho chu ky quota.
- CPU-ticks: thoi gian CPU tieu thu tren mot hart.

CPU usage cua container la tong CPU-ticks cua cac tien
trinh thuoc container tren tat ca hart. Quota la soft quota.

Khong duoc chi cong ticks toan cuc de suy ra CPU usage.
Moi timer interrupt khi process dang chay duoc tinh la mot CPU-tick
xap xi; do phan giai timer khong the tao gioi han strict.

## 4. Cau truc de xuat

struct container co cac truong:

    uint64 cpu_period_ticks;
    uint64 cpu_quota_ticks;
    uint64 cpu_used_ticks;
    uint64 cpu_period_start;

Gia tri mac dinh va don vi:
- cpu_period_ticks = 20 wall-clock ticks.
- cpu_quota_ticks = 0, nghia la khong gioi han.
- cpu_used_ticks = 0 khi bat dau/reset period.
- cpu_period_start la moc wall-clock ticks cua period hien tai; khi
  tao container, dat bang ticks hien tai.
- Quota la so CPU-tick trong moi period; vi du quota 5, period 20
  tuong duong ngan sach trung binh 25% cua mot CPU, khong phai 25%
  tong 3 CPU.

## 5. Thuat toan de xuat

### 5.1. Period reset

Su dung ticks toan cuc de xac dinh thoi diem bat dau
chu ky moi.

Khi scheduler xem xet mot process RUNNABLE, goi
container_cpu_allowed(container). Duoi container->lock:
- Neu cpu_quota_ticks == 0 thi cho phep.
- Neu ticks - cpu_period_start >= cpu_period_ticks, tinh so period
  da troi qua; cong moc bat dau them so period do nhan period va dat
  cpu_used_ticks ve 0.
- Cho phep neu cpu_used_ticks < cpu_quota_ticks; nguoc lai bo qua
  process trong scheduler cho den khi period duoc reset.

Can xu ly truong hop nhieu chu ky da troi qua trong mot lan kiem tra.

### 5.2. CPU accounting

Khi timer interrupt xay ra tren hart dang chay process, usertrap()
va kerneltrap() tai nhanh which_dev == 2 kiem tra process/container
khong null va cong cpu_used_ticks cua container duoi container->lock.
Thuc hien charge truoc yield(). Moi interrupt tren moi hart duoc
tinh mot CPU-tick.

Cach tinh 1 interrupt = 1 CPU-tick chi la xap xi va tinh ca thoi gian
process dang chay trong kernel mode.

### 5.3. Scheduler

Truoc khi chuyen process RUNNABLE sang RUNNING, scheduler kiem tra
container_cpu_allowed(). Neu het quota, nha p->lock va bo qua process;
process van giu trang thai RUNNABLE. Container 0 la host va duoc mien
throttle; scheduler luon cho phep process cua host.

Khong giu container.lock qua swtch().

## 6. Dong bo nhieu hart

Quy uoc lock: wait_lock -> p->lock -> container->lock khi can giu
nhieu lock cung luc. Scheduler doc quota theo thu tu p->lock roi
container->lock. cont_enter() reserve quota container dich truoc khi
lay p->lock, giu p->lock chi quanh phep gan p->container, roi release
quota container cu sau khi nha p->lock.

Khong giu container->lock qua swtch(), yield(), begin_op(), iput()
hoac kalloc().

Khong duoc goi yield() trong khi dang giu them
container.lock.

### 6.1. Gia dinh va rui ro can kiem chung

- Do phan giai tick: mot timer interrupt duoc xem la mot CPU-tick
  xap xi; can kiem chung sai so thuc te tren QEMU 3 hart.
- container_cpu_allowed() doc ticks ma khong giu tickslock trong luc
  dang giu container->lock. Day la doc xap xi; can xac nhan an toan va
  chap nhan duoc trong implementation.
- Timer drift va viec chi hart 0 tang ticks co the lam moc wall-clock
  khong trung hoan toan voi thoi gian chay tren cac hart; can do sai lech.
- Process co the bi preempt va throttle khi dang giu sleeplock (vi du
  lock inode). Process khac can lock do co the phai cho den khi quota
  reset; can test deadlock/starvation va thoi gian cho, khong coi day la
  van de da duoc giai quyet.

## 7. Tranh starvation va busy-loop

Tien trinh het quota van giu trang thai RUNNABLE,
nhung scheduler tam thoi khong chon.

Can dam bao timer interrupt tiep tuc danh thuc hart
va quota reset de process duoc lap lich lai.

Can kiem tra truong hop khong con process duoc phep
chay va scheduler su dung wfi.

## 8. API chot

API chot:
- int cont_set_cpu(int id, int quota, int period), syscall 30.
- Chi host process duoc cau hinh container; id phai la container active
  va khac 0. quota >= 0, period > 0, quota <= period.
- quota == 0 nghia la khong gioi han; period mac dinh la 20 ticks.
- cont_info() cung cap cpu_period_ticks, cpu_quota_ticks va
  cpu_used_ticks; khong co syscall cont_cpu_info() rieng.

Yeu cau quyen host-only va ma loi -1 duoc hien thuc trong task
permission rieng. Host container id 0 duoc mien throttle.

## 9. Ke hoach kiem thu

CPU-01: Container khong co quota van chay binh thuong.
CPU-02: Mot tien trinh CPU-bound bi gioi han.
CPU-03: Hai tien trinh cung container chia se quota.
CPU-04: Hai container co quota khac nhau.
CPU-05: Process duoc chay lai sau period reset.
CPU-06: Hoat dong dong thoi tren 3 hart.
CPU-07: Host shell van phan hoi khi container het quota.
CPU-08: fork/exit/wait va process quota khong regression.
CPU-09: chroot/path boundary khong regression.

## 10. Ket luan

Thiet ke CPU quota da duoc chot; accounting va scheduler enforcement
van chua duoc trien khai. Cac gia dinh va rui ro trong muc 6.1 can duoc
ghi nhan khi chay cac ca CPU-01..CPU-09.

## 11. Week 4 Implementation Update - SCRUM-95

The original sections above describe the initial design.

The current implementation uses runtime accounting
instead of counting timer interrupts.

Changes:

- Runtime measured using r_time().
- CPU usage accumulated around context switches.
- Container membership transitions split runtime.
- Runtime period refresh uses the same time base.
- cont_info() exposes cpu_used_runtime.
- Timer interrupts continue to provide preemption.
- CPU quota remains soft on multi-hart systems.

Lock order:

    p->lock -> container->lock

Container locks must not be held across swtch().

Sub-tick accounting has been verified.
Filesystem contention testing completed successfully.

Multi-hart overshoot and sleeplock-holder throttling
remain documented limitations.

See docs/Scrum95_handoff.md for test results.

## 12. CPU Quota Overshoot Analysis (D15)

### 12.1. Accounting, reset và throttle

- `kernel/proc.h` lưu quota, mốc đầu chu kỳ và runtime đã ghi nhận theo container. Mỗi process lưu `cpu_run_start` và `cpu_run_owner`. Trong `kernel/proc.c`, scheduler đặt hai trường này trước `swtch()` và gọi `container_runtime_charge()` sau khi lấy lại quyền điều khiển. Khi process chuyển container, `cont_enter()` chốt lát chạy cho container cũ rồi bắt đầu đo cho container mới.
- `container_runtime_charge()` lấy `r_time()` sau khi giữ lock container, refresh chu kỳ, rồi cộng `now - max(start, cpu_period_start)` vào `cpu_used_runtime`. Giá trị `cpu_used_ticks` là phép chia nguyên cho 1.000.000. Throttle so sánh runtime chưa làm tròn với ngân sách `quota * 1.000.000`. Khoảng đo có thể bao gồm chi phí chuyển ngữ cảnh và thời gian chờ lock trước lúc đọc `now`.
- `cont_set_cpu()` đặt mốc chu kỳ tại `r_time()` và xóa bộ đếm. Sau đó, cả kiểm tra admission và charge đều có thể kích hoạt reset. Khi đã qua một hoặc nhiều chu kỳ, refresh dịch mốc theo bội nguyên của độ dài chu kỳ và xóa bộ đếm. Chu kỳ 20 tick tương ứng 20.000.000 đơn vị `r_time()`. Trong `kernel/trap.c`, timer mỗi hart đặt lần ngắt kế tiếp cách 1.000.000 đơn vị và dẫn đến `yield()` nếu có process đang chạy. Chỉ hart 0 tăng `ticks` toàn cục. `uptime()` dùng cho deadline của bài test, còn reset quota dựa trên `r_time()`.
- Scheduler chỉ cho dispatch mới khi runtime đã ghi nhận còn dưới ngân sách. Khi hết ngân sách, process vẫn `RUNNABLE` để được xét lại sau reset. Lock tuần tự hóa việc kiểm tra và cập nhật, nhưng được nhả trước `swtch()` và bước kiểm tra chưa đặt trước ngân sách cho lát vừa được duyệt. Vì vậy nhiều hart có thể lần lượt đọc cùng một số dư và đồng thời chạy các lát chưa được charge. Lát làm bộ đếm chạm ngân sách và các lát đã được duyệt trên những hart khác vẫn có thể cộng thêm runtime. Nhiều worker làm tăng số lát có thể đồng thời nằm trong nhóm này.

### 12.2. Đối chiếu T12 với mốc tham chiếu

Nguồn là [log T12 trên 3 hart](week5_handoff_files/T12_cpu_overshoot.txt). Tính lại đỉnh từ từng dòng `CPU_PERIOD` và phần cuối `tail` bằng `max(0, runtime - quota * 1.000.000)`. Kết quả khớp cả 9 dòng tổng hợp. Ma trận gồm 9 cấu hình và 45 lượt kiểm thử, mỗi cấu hình có 5 lượt PASS. PASS xác nhận phép đo và thu hồi worker thành công. Đơn vị trong bảng là đơn vị bộ đếm thời gian RISC-V.

| Quota | Worker | Lượt hợp lệ | Overshoot lớn nhất quan sát được | Cách mốc 3.000.000 |
| --- | ---: | ---: | ---: | ---: |
| 2/20 | 1 | 5/5 | 1.002.887 | 1.997.113 |
| 2/20 | 2 | 5/5 | 2.000.607 | 999.393 |
| 2/20 | 3 | 5/5 | 2.556.442 | 443.558 |
| 5/20 | 1 | 5/5 | 1.001.892 | 1.998.108 |
| 5/20 | 2 | 5/5 | 1.816.286 | 1.183.714 |
| 5/20 | 3 | 5/5 | 2.995.396 | 4.604 |
| 10/20 | 1 | 5/5 | 793.945 | 2.206.055 |
| 10/20 | 2 | 5/5 | 2.000.098 | 999.902 |
| 10/20 | 3 | 5/5 | 2.671.326 | 328.674 |

Đỉnh trong ma trận là **2.995.396 đơn vị** tại quota 5/20, 3 worker, lượt 1, chu kỳ chỉ số 1. Runtime được charge trong chu kỳ đó là 7.995.396 trên ngân sách 5.000.000. Đỉnh tăng theo số worker trong cả ba nhóm quota. Bốn cấu hình đã vượt nhẹ mốc tương ứng `workers * 1.000.000`, phù hợp với việc timer danh định và thời lượng lát được charge có thể khác nhau.

Mốc 3.000.000 xuất phát từ mô hình xấp xỉ: trong cùng một chu kỳ, tại lần charge đầu tiên đưa bộ đếm lên ngưỡng, overshoot gồm phần vượt của lát vừa charge cộng phần charge sau đó từ các lát đã được duyệt. Nếu tối đa 3 hart có lát đang chạy hoặc đang chờ charge và mỗi lát được charge tối đa `L`, tổng vượt trong mô hình được chặn bởi `3 * L`. Với `L = 1.000.000` ta có mốc tham chiếu 3.000.000. Mã hiện tại chỉ đặt lịch ngắt danh định. Độ trễ xử lý ngắt, đoạn kernel tắt ngắt và chi phí đến thời điểm charge làm cho giả thiết về `L` chưa được bảo đảm. Cả 45 lượt nằm dưới mốc, với khoảng cách nhỏ nhất 4.604 đơn vị. Đây là cực đại của mẫu T12. Để khẳng định một cận cứng cần chứng minh hoặc áp đặt giới hạn thời lượng lát và xác thực accounting qua ranh giới chu kỳ.

### 12.3. Độ chính xác và phép đo bổ sung

Trace lưu bộ đếm ngay trước reset, nên giữ được đỉnh runtime đã charge trong chu kỳ dù userspace đọc sau reset. Khi một lát bắt đầu trước ranh giới và hoàn tất sau ranh giới, hàm charge refresh trước rồi cắt `start` về mốc mới. Ví dụ, với ranh giới tại 20.000.000, lát chạy từ 19.800.000 đến 20.300.000 chỉ cộng 300.000 vào chu kỳ mới. Phần 200.000 thuộc chu kỳ cũ bị bỏ khỏi bộ đếm và khỏi trace T12. Sai lệch này có thể che khuất overshoot quanh reset. Chi phí đến lúc đọc `now` cũng có thể làm bộ đếm cao hơn lượng thời gian process thực sự chạy trong một lát, nên cần tách rõ hai số đo.

Đo bổ sung bằng trace thử nghiệm theo hart, lưu mốc bắt đầu, mốc trở về từ `swtch()`, mốc charge, container và các mốc đặt/reset quota. Ghi các đoạn đổi chủ sở hữu tại `cont_enter()`. Xuất dữ liệu sau lượt đo và kiểm tra tràn buffer. Chia các đoạn đo theo giao với từng chu kỳ `r_time()` rồi cộng trên 3 hart. So sánh từng chu kỳ với bộ đếm hiện tại để định lượng phần mất ở ranh giới và độ trễ đến lúc charge. Lặp ma trận với pha khởi chạy lệch nhau quanh ranh giới, thêm tải syscall hoặc contention, và ghi lát dài nhất, số lát đồng thời cùng đỉnh overshoot. Khi so sánh baseline với mitigation, dùng cùng workload và kiểm tra cả throughput, khả năng chạy lại sau reset và thu hồi worker.

### 12.4. Quyết định D15 và kết quả chạy lại SCRUM-99.6

D15 ban đầu giữ CPU soft quota, tiếp tục kiểm thử sleeplock F3 và để SCRUM-99.3 ở trạng thái có điều kiện. Đỉnh overshoot ghi nhận qua ba đợt là **2.995.396** ở SCRUM-99.1, **2.956.719** ở SCRUM-99.5 và **3.001.804** ở SCRUM-99.6. Trong đợt cuối, đúng một lượt vượt mốc 3.000.000, cao hơn **1.804 đơn vị runtime**. Đó là quota 5/20 với 3 worker, lượt 4, chu kỳ chỉ số 2. [T12 ban đầu](week5_handoff_files/T12_cpu_overshoot.txt) · [SCRUM-99.5](week5_handoff_files/SCRUM-99.5_cpu_overshoot.txt) · [SCRUM-99.6](week5_handoff_files/SCRUM-99.6_cpu_overshoot.txt)

**3.000.000 là mốc tham chiếu theo 3 hart × 1 timer tick danh định**, mỗi tick tương ứng 1.000.000 đơn vị runtime. Chưa có chứng minh đây là cận trên tuyệt đối. Độ trễ xử lý timer và thời điểm lấy timestamp khi charge có thể làm thời lượng hạch toán của một lát khác tick danh định. Accounting hiện tại còn có thể bỏ sót phần lát chạy thuộc chu kỳ cũ ở ranh giới reset. Trace hiện có ghi bộ đếm theo chu kỳ và chưa đủ để quy lần vượt 1.804 đơn vị cho một nguyên nhân cụ thể.

**PASS của 45/45 lượt overshoot xác nhận phép đo hợp lệ và worker được thu hồi.** Nếu dùng 3.000.000 làm giới hạn chấp nhận thì một lượt đã vượt giới hạn đó. F3 sau safeguard có host wait tối đa **20 tick** dưới ngưỡng 40 tick. Regression đạt **8/8 PASS** và không quan sát thấy kernel panic hoặc deadlock. [Log regression và F3](week5_handoff_files/SCRUM-99.6_final_regression.txt)

Kết quả vượt mốc được ghi nhận để nhóm quyết định cách áp dụng mốc tham chiếu trong tiêu chí chấp nhận Jira và có cần đo bổ sung hay xem xét SCRUM-99.3 hay không. SCRUM-99.3 vẫn là công việc có điều kiện và chưa triển khai.

### Kiểm tra lại khi tích hợp lifecycle của SCRUM-98

Trên upstream `d72e9d19`, cả 45 lượt đo đều hợp lệ. Đỉnh overshoot là 2.998.469 đơn vị runtime và 0/45 lượt vượt mốc tham chiếu D15. F3 trên bản tích hợp ghi peak 7 tick. Bản SCRUM-99 riêng chạy F3, hủy 6 container, xác nhận 7/7 slot trống và chạy lại F3 thành công. [Ma trận overshoot](week5_handoff_files/SCRUM-99_integration_overshoot.txt) · [Regression F3 và lifecycle](week5_handoff_files/SCRUM-99_integration_regression.txt)

### 12.5. Kiểm chứng cuối SCRUM-105

Trên nhánh `scrum-99-100` tại HEAD `440141a`, bản chuẩn và bản trace trùng SHA-256 với SCRUM-103. Ma trận mới có **45/45 lượt hợp lệ**, min/max của các đỉnh theo lượt là **183.767–2.988.863** đơn vị runtime, **0/45 lượt** và **0/561 mẫu** vượt mốc 3.000.000. Các mẫu gồm phần đuôi mỗi lượt. Mỗi cấu hình chạy trên QEMU 3 hart với một ảnh đĩa riêng. [Ma trận và transcript](week6_handoff_files/T12_cpu_final_validation.txt)

Lượt lịch sử 3.001.321 của SCRUM-103 là quota 5/20, ba worker, lượt 3, chỉ số chu kỳ 5, với runtime đã hạch toán 8.001.321. Timestamp charge được đọc sau khi lấy khóa, các hart có thể cùng chạy những lát đã được duyệt trước khi chạm quota và phần lát ở chu kỳ cũ có thể bị bỏ tại reset. Trace theo chu kỳ xác nhận giá trị hạch toán, chưa quy được số vượt thêm 1.321 cho nguyên nhân cụ thể. Mốc D15 vẫn là tham chiếu theo timer danh định. Giá trị lớn nhất của mẫu chỉ mô tả các lượt đã đo và chưa tạo thành cận cứng. [Đối chiếu mã](week6_handoff_files/SCRUM-105_handoff.md#phân-tích-lần-vượt-mốc-trong-scrum-103)

F3 hoàn tất sáu phiên độc lập với đỉnh lần lượt 7, 7, 6, 4, 6, 7 tick, trong ngưỡng 40 tick. Cả sáu phiên hoàn tất và dọn sạch tài nguyên. Chỉ số F3 là độ trễ đầu-cuối của `fstat()`, gồm đường đi syscall và có thể gồm thời gian chờ khóa. T12 **PASS trong phạm vi soft quota**, scheduler giữ nguyên. [Log F3](week6_handoff_files/T12_sleeplock_final.txt)
