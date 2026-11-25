# Thiết kế vòng đời container (SCRUM98)

## D13 — `cont_destroy`

`cont_destroy(id)` là syscall số **32** (`SYS_cont_set_mem` hiện dùng 31). Chỉ tiến
trình thuộc host container 0 được gọi; `id` hợp lệ trong khoảng 1..7. Trả 0 khi
hủy thành công và -1 nếu không thể hủy. Lệnh không kết thúc tiến trình trong
container; phía gọi phải bảo đảm container rỗng.

Kernel kiểm tra dưới `c->lock`, theo đúng thứ tự khóa của dự án khi cần nhiều
khóa (`wait_lock -> p->lock -> container->lock`): container đang active,
`proc_count == 0`, và `pages_used == 0`. Tiến trình zombie vẫn được tính đến khi
được `wait()` và `freeproc()` giảm `proc_count`. Nếu không còn tiến trình nhưng
`pages_used != 0`, trả -1 vì đó là sai lệch accounting cần điều tra.

Khi các điều kiện đạt, vẫn dưới `c->lock`: lưu `c->root` vào biến cục bộ, đặt
`c->root = 0`, `c->active = 0`, xóa cấu hình quota về mặc định, và đặt
`next_virtual_pid = 0`. Sau khi nhả lock, gọi `begin_op()`, `iput(root)`,
`end_op()` nếu root khác 0. Không gọi `iput()`, `begin_op()` hoặc `end_op()` khi
đang giữ container lock. Hủy container không thu hồi root trước khi slot đã
được đánh dấu inactive; khi slot được tái sử dụng, `kcontainer_create()` đặt
lại toàn bộ trạng thái, bao gồm PID đầu tiên là 1, quota mặc định và
`pages_used = 0`.

### Đồng thời và tham chiếu root

- **`cont_destroy` / `cont_enter`:** `kcontainer_enter()` lấy `new->lock`, kiểm
  tra active/root, rồi tăng `proc_count` trước khi nhả lock. Nếu enter thắng,
  destroy thấy tiến trình và thất bại. Nếu destroy thắng, enter thấy inactive
  và thất bại. Số đếm giữ root sống trong khoảng từ lúc lấy con trỏ root đến khi
  `idup(root)` hoàn tất; destroy không thể vượt điều kiện `proc_count == 0`.
- **`cont_destroy` / `cont_setroot`:** cả hai tuần tự hóa bằng `c->lock`. Nếu
  setroot thắng, destroy lấy đúng tham chiếu root đã được chuyển quyền cho
  container rồi iput sau khi nhả lock. Nếu destroy thắng, setroot thấy inactive
  và thất bại. `kcontainer_setroot()` chỉ chuyển quyền tham chiếu khi trả 0;
  syscall xử lý `namei()` phải iput tham chiếu tạm nếu setter thất bại.
- **`cont_destroy` / `cont_create`:** cả hai kiểm tra/thay đổi `active` dưới
  cùng slot lock. Create không thể nhận slot trước khi destroy đánh dấu
  inactive. Sau đó create khởi tạo lại slot. `iput(root)` cũ dùng con trỏ cục
  bộ đã tách khỏi slot, nên có thể hoàn tất sau khi slot được cấp lại.
- **`cont_create` / `cont_enter` và `cont_create` / `cont_setroot`:** create
  đánh dấu active khi đang giữ slot lock; enter có thể vào chỉ sau khi root
  được cài, còn setroot cài root dưới cùng lock. Enter trước setroot bị từ
  chối; setroot sau create không thể mất cập nhật.

`cont_enter()` tăng `proc_count` trước khi sao chép root bằng `idup()`, vì vậy
destroy không thể iput root ở giữa hai thao tác. Khi tiến trình thoát, `kexit()`
iput `p->cwd` và `p->root`; `freeproc()` chỉ giảm `proc_count` khi zombie được
reap. `kcontainer_enter()` tạo hai tham chiếu tiến trình (`p->root` và `p->cwd`)
bằng hai lần `idup(root)`; chúng được cân bằng bởi hai iput khi tiến trình thoát
hoặc đổi container. `fork()` idup cả cwd và root, rồi `freeproc()` iput cả hai.
`fs.c:namex()` idup root để phân giải đường dẫn và iput inode phân giải xong.
Vì vậy khi `proc_count` về 0, không tiến trình nào còn giữ tham chiếu root của
container; tham chiếu cấu hình duy nhất được `cont_destroy()` iput.

## D14 — tự dọn của `container-run`

Mặc định, sau khi wait/reap tiến trình con, `container-run` thăm dò
`cont_info()` tối đa khoảng 10 tick. Nếu container đã rỗng, gọi `cont_destroy()`.
Nếu hết thời gian mà vẫn còn thành viên, in cảnh báo và giữ container lại để
tránh treo hoặc hủy container còn tiến trình. `-k` giữ container có chủ ý. `-d
<id>` yêu cầu hủy slot có sẵn và in kết quả cùng lý do ngắn; `-l` liệt kê slot
trống. `-i` giữ nguyên ý nghĩa chạy trong container có sẵn, nhưng chỉ hoạt động
khi PID 1 của container còn sống: container không thể nhận lại tiến trình khi
namespace-init đã thoát/đóng namespace. Với `-i`, sau khi command được reap,
vẫn áp dụng tự dọn mặc định trừ khi có `-k`.

## Kết quả kiểm tra mã hiện tại trước triển khai

- `SYS_cont_set_mem` là 31 và số 32 chưa được khai báo.
- `proc_count` chỉ giảm trong `freeproc()` khi zombie được reap, phù hợp yêu cầu
  tính zombie vào điều kiện destroy.
- `kcontainer_create()` khởi tạo lại root, quotas, accounting và PID namespace
  khi lấy slot inactive.
- `kernel/syscall.c` có initializer `[SYS_sysinfo] sys_sysinfo,` thiếu dấu `=`.
  Đây là lỗi cú pháp hiện hữu; khi triển khai đăng ký syscall mới sẽ sửa thành
  `[SYS_sysinfo] = sys_sysinfo,` và ghi nhận trong commit code.
