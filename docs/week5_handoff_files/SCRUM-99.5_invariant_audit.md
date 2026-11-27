# SCRUM-99.5 — Kiểm tra invariant của sleeplock safeguard

**Kết luận đề xuất: PASS theo đặc tả soft quota và phạm vi thử nghiệm đã ghi.**
Đợt này chạy thêm bài I/O wakeup, exit và kill bằng GDB trên kernel mặc định,
QEMU 3 hart, quota 1/20. Chương trình chẩn đoán được biên dịch trong /tmp và
đưa vào ảnh đĩa riêng. Kiểm tra nội dung bằng SHA-256 xác nhận kernel binary,
ảnh đĩa gốc và các log có trước đợt kiểm tra giữ nguyên.

## Đối chiếu bằng chứng và suy luận từ mã

Số liệu stress 1/2 và 1/20 lấy từ [log stress trước đó](SCRUM-99.5_sleeplock_edges.txt).
Ảnh chụp host chờ inode nằm trong [log F3](SCRUM-99.5_sleeplock.txt).
Bài mới và transcript GDB ở cuối báo cáo.

| Invariant | Kiểm chứng bằng log | Suy luận từ code hoặc giới hạn bằng chứng |
| --- | --- | --- |
| Tối đa một dispatch ngoại lệ cùng container | Stress 3 hart ghi 6.167 + 6.997 lần cấp, 0 chồng lấn và 0 slot còn giữ cuối cả hai lượt. | `container_cpu_admit()` kiểm tra và đặt cờ dưới cùng `container->lock`. `container_runtime_charge()` trả slot dưới khóa đó sau khi cập nhật allowance. Reset quota không xóa slot. |
| Hạch toán runtime ngoại lệ | 108.851.909 và 139.352.740 đơn vị runtime được cộng vào bộ đếm, bằng tổng delta ghi nhận tương ứng. | Log so sánh accumulator với delta timestamp trong cùng bản trace. Mã chốt một lần khi scheduler lấy lại quyền điều khiển, trước khi xóa cờ dispatch. Định nghĩa đo là `now - cpu_run_start`, gồm chi phí chuyển ngữ cảnh và có thể gồm chờ khóa lúc charge. |
| Hết allowance thì ngừng cấp ngoại lệ trong kỳ | Stress 1/20 ghi 2.983 lượt xét bị từ chối vì quota và allowance đều cạn. | Chỉ xét thêm khi accumulator dưới 4.000.000. Counter tăng khi charge và chỉ đặt lại khi đổi kỳ hoặc host cấu hình quota. Dispatch cuối có thể kéo counter vượt ngưỡng trước lần kiểm tra kế tiếp. |
| Lát qua ranh giới kỳ | Stress 1/2 ghi 75 lát qua biên. Tổng allowance vẫn khớp tổng delta, slot cuối bằng 0. | Charge refresh trước, cộng toàn bộ lát ngoại lệ vào kỳ kết thúc và sau đó trả slot. Accounting quota thông thường vẫn cắt phần thuộc kỳ trước. Chưa đo riêng host đổi cấu hình đúng lúc có lát đang chạy. |
| Holder ngủ chờ I/O rồi được đánh thức | GDB ghi PID 4 `SLEEPING`, giữ một inode lock, `chan` trùng buffer vừa hoàn thành; sau đó cùng PID `RUNNING`, giữ lock và `chan=0`. | Hai ảnh mới ghi dispatch thông thường. Đường scheduler kết toán exception sau `swtch()` cũng áp dụng khi holder chuyển sang `SLEEPING`. |
| Nested inode lock và nhiều holder | Cả hai lượt stress ghi `nested=1`, `multi=1`, `io=1` và thu hồi thành công. | Bộ đếm tăng sau acquire thành công và giảm khi nhả inode tương ứng. Nhả một khóa trong chuỗi vẫn để holder đủ điều kiện nếu còn giữ khóa inode khác. |
| Exit và kill | 5/5 lượt thu hồi thành công. Một exit thường có status 0, bốn lượt kill có status -1. PID 6 bị kill khi `RUNNING`, `locks=1`, `exception=1`, `inflight=1`, quota đã cạn. Cả 5 lần trước reap đều có `locks=0`, `exception=0`, `inflight=0`. | `kkill()` đặt cờ và có thể đổi `SLEEPING` sang `RUNNABLE`. Syscall có thể hoàn thành và nhả khóa trước `kexit()`. Scheduler kết toán slice khi process chuyển `ZOMBIE`, dưới `p->lock` trước khi `wait()` có thể thu hồi. |
| Data race và lock-order inversion | Các bài 3 hart hoàn thành, không quan sát panic hay deadlock. Đây là bằng chứng thực nghiệm của các đường đã chạy. | Quyền sở hữu bộ đếm là của process đang chạy; thay đổi trong spinlock của sleeplock với ngắt tắt. Scheduler đọc process `RUNNABLE` qua handoff dưới `p->lock`. Allowance và slot dùng `container->lock`. Đường scheduler có thứ tự `p->lock → container->lock`, không đi vào inode sleeplock. Cập nhật bộ đếm không thêm đường lấy `p->lock` khi đang giữ khóa bảng inode. |

## Giới hạn còn lại

- 4 CPU tick là ngưỡng xét cấp lát mới. Thời lượng lát cuối và I/O có thể
  làm độ trễ lớn hơn dự kiến trên workload khác. Báo cáo giữ nguyên định nghĩa
  soft quota và ngưỡng F3 là kết quả của workload đã thử.
- Holder có thể được cấp allowance khi chưa có host waiter. Công bằng giữa
  nhiều holder và truyền quyền chạy qua chuỗi phụ thuộc khóa chưa được bảo đảm.
- Bài mới bắt được kill của holder RUNNING và RUNNABLE. Wakeup do I/O được quan
  sát riêng. Kill đúng thời điểm holder đang SLEEPING trong I/O và việc host
  đổi quota giữa một lát ngoại lệ chưa được chụp trực tiếp.
- Kiểm tra lock ordering là rà soát đường code kết hợp stress, không phải
  kiểm chứng toàn bộ interleaving SMP.

## Tái hiện bài mới

Dùng kernel mặc định và ảnh đĩa thử riêng. Biên dịch chương trình bên dưới với
cùng cờ và thư viện xv6 như các chương trình user hiện có, rồi thêm vào
`mkfs` dưới tên `user/_f3audit`. Khởi động QEMU theo dòng lệnh ở transcript,
thay đường dẫn ảnh đĩa và socket theo môi trường. Gắn
`gdb-multiarch -nx -batch kernel/kernel -ex 'target remote SOCKET' -x probe.gdb`,
sau đó chạy `f3audit` trong guest. Địa chỉ và dòng breakpoint trong probe
tương ứng binary của đợt đo; đối chiếu disassembly nếu build thay đổi.
GDB dừng các hart để lấy mẫu trạng thái, nên bài này không dùng để đo độ trễ.

### Transcript QEMU và GDB

```text
$ qemu-system-riscv64 -machine virt -bios none -kernel kernel/kernel -m 128M -smp 3 -nographic -global virtio-mmio.force-legacy=false -drive file=/tmp/s99-audit-vvgt4r64/disk.img,if=none,format=raw,id=x0 -device virtio-blk-device,drive=x0,bus=virtio-mmio-bus.0 -S -gdb unix:/tmp/s99-audit-vvgt4r64/gdb,server=on,wait=off
0x0000000000001000 in ?? ()

xv6 kernel is booting

hart 2 starting
hart 1 starting
init: starting sh
$ f3audit
AUDIT_GDB io_completion_before_wakeup pid=4 state=SLEEPING locks=1 exception=0 inflight=0 used=88031 allowance=0 killed=0 chan=0x8001ce60
AUDIT_GDB io_resumed pid=4 state=RUNNING locks=1 exception=0 inflight=0 used=88031 allowance=0 killed=0 chan=0x0
AUDIT_GDB before_reap pid=4 state=ZOMBIE locks=0 exception=0 inflight=0 used=96299 allowance=0 killed=0 chan=0x0
AUDIT_TRIAL number=1 pid=4 kill=0 status=0 cleanup=PASS
AUDIT_GDB before_kill pid=5 state=RUNNING locks=1 exception=0 inflight=0 used=521409 allowance=0 killed=0 chan=0x0
AUDIT_GDB before_reap pid=5 state=ZOMBIE locks=0 exception=0 inflight=0 used=1070302 allowance=0 killed=1 chan=0x0
AUDIT_TRIAL number=2 pid=5 kill=1 status=-1 cleanup=PASS
AUDIT_GDB before_kill pid=6 state=RUNNING locks=1 exception=1 inflight=1 used=1714641 allowance=691850 killed=0 chan=0x0
AUDIT_GDB before_reap pid=6 state=ZOMBIE locks=0 exception=0 inflight=0 used=1646894 allowance=635464 killed=1 chan=0x0
AUDIT_TRIAL number=3 pid=6 kill=1 status=-1 cleanup=PASS
AUDIT_GDB before_kill pid=7 state=RUNNABLE locks=1 exception=0 inflight=0 used=2031385 allowance=963976 killed=0 chan=0x0
AUDIT_GDB before_reap pid=7 state=ZOMBIE locks=0 exception=0 inflight=0 used=33513 allowance=0 killed=1 chan=0x0
AUDIT_TRIAL number=4 pid=7 kill=1 status=-1 cleanup=PASS
AUDIT_GDB before_kill pid=8 state=RUNNABLE locks=1 exception=0 inflight=0 used=2801397 allowance=1751108 killed=0 chan=0x0
AUDIT_GDB before_reap pid=8 state=ZOMBIE locks=0 exception=0 inflight=0 used=1711033 allowance=688697 killed=1 chan=0x0
AUDIT_TRIAL number=5 pid=8 kill=1 status=-1 cleanup=PASS
AUDIT_DONE failures=0
```

### Chương trình chẩn đoán trong /tmp

```c
#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "kernel/fs.h"
#include "kernel/stat.h"
#include "user/user.h"

#define BYTES (MAXFILE * BSIZE)
#define TRIALS 5
#define DATA "/audit99.data"

int
main(void)
{
  int fd = open(DATA, O_CREATE | O_WRONLY);
  char data[BSIZE];
  int failures = 0, status;
  if (fd < 0)
    exit(1);
  memset(data, 'A', sizeof(data));
  for (int i = 0; i < MAXFILE; i++)
    if (write(fd, data, sizeof(data)) != sizeof(data))
      exit(1);
  close(fd);
  for (int i = 0; i < TRIALS; i++) {
    int signal[2], id = cont_create(1);
    if (id < 0 || cont_setroot(id, "/") < 0 || cont_set_cpu(id, 1, 20) < 0 ||
        pipe(signal) < 0)
      exit(1);
    int child = fork();
    if (child < 0)
      exit(1);
    if (child == 0) {
      close(signal[0]);
      char *buf = sbrklazy(BYTES);
      int input = open(DATA, O_RDONLY);
      if (buf == SBRK_ERROR || input < 0 || cont_enter(id) < 0 ||
          write(signal[1], "R", 1) != 1)
        exit(1);
      close(signal[1]);
      if (read(input, buf, BYTES) != BYTES)
        exit(1);
      close(input);
      exit(0);
    }
    close(signal[1]);
    char ready;
    int ok = read(signal[0], &ready, 1) == 1;
    close(signal[0]);
    int killed = i != 0;
    if (killed) {
      pause(i);
      if (kill(child) != 0)
        ok = 0;
    }
    struct container_info info;
    if (wait(&status) != child || status != (killed ? -1 : 0) ||
        cont_info(id,&info) < 0 || info.proc_count || info.pages_used)
      ok = 0;
    int check = open(DATA, O_RDONLY);
    struct stat st;
    if (check < 0 || fstat(check, &st) < 0 || st.size != BYTES)
      ok = 0;
    if (check >= 0)
      close(check);
    printf("AUDIT_TRIAL number=%d pid=%d kill=%d status=%d cleanup=%s\n",
           i+1, child, killed, status, ok ? "PASS" : "FAIL");
    failures += !ok;
  }
  failures += unlink(DATA) < 0;
  printf("AUDIT_DONE failures=%d\n",failures);
  exit(failures != 0);
}
```

### GDB probe

```text
set pagination off
set confirm off
python
import gdb
def val(expr):
    return gdb.parse_and_eval(expr)
def report(tag, p):
    c = p['container'].dereference()
    print("AUDIT_GDB %s pid=%d state=%s locks=%d exception=%d inflight=%d used=%d allowance=%d killed=%d chan=%#x" %
          (tag, p['pid'], p['state'], p['inode_locks_held'], p['cpu_run_exception'],
           c['cpu_sleeplock_inflight'], c['cpu_used_runtime'], c['cpu_sleeplock_runtime'],
           p['killed'], int(p['chan'])), flush=True)

class Kill(gdb.Breakpoint):
    def stop(self):
        report("before_kill", val("(struct proc *) $s1").dereference())
        return False

class Reap(gdb.Breakpoint):
    def stop(self):
        p = val("p").dereference()
        if int(p['container']) and int(p['container'].dereference()['id']):
            report("before_reap", p)
        return False

class Resumed(gdb.Breakpoint):
    def stop(self):
        p = val("cpus[$tp].proc")
        if int(p) and int(p['pid']) == self.pid:
            report("io_resumed", p.dereference())
            self.enabled = False
        return False

class WakeIO(gdb.Breakpoint):
    def stop(self):
        if not int(val('containers[1].active')):
            return False
        procs = val("proc")
        chan = int(val("$a0"))
        for i in range(procs.type.range()[1] + 1):
            p = procs[i]
            if (str(p['state']) == "SLEEPING" and int(p['inode_locks_held'])
                    and int(p['chan']) == chan and int(p['container'].dereference()['id'])):
                report("io_completion_before_wakeup", p)
                resume.pid = int(p['pid'])
                resume.enabled = True
                self.enabled = False
                break
        return False

Kill("*kkill+94", internal=True)
Reap("kernel/proc.c:359", internal=True)
resume = Resumed("kernel/virtio_disk.c:293", internal=True)
resume.enabled = False
WakeIO("kernel/virtio_disk.c:327", internal=True)
end
continue
```
