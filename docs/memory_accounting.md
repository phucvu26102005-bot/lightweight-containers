# SCRUM-63.6 – Memory Accounting Analysis

## 1. Mục tiêu

Phân tích cơ chế quản lý bộ nhớ trong xv6-riscv, xác định các điểm cấp phát và thu hồi tài nguyên, đồng thời xây dựng phương pháp đo bộ nhớ vật lý phục vụ Resource Benchmark.

## 2. Cơ chế quản lý bộ nhớ vật lý

Bộ cấp phát bộ nhớ trong `kernel/kalloc.c` sử dụng danh sách liên kết `kmem.freelist`. Mỗi phần tử biểu diễn một trang vật lý có kích thước 4096 byte.

Các hàm chính:

- `kinit()`: Khởi tạo bộ cấp phát bộ nhớ.
- `freerange()`: Đưa các trang vật lý hợp lệ vào danh sách trống.
- `kalloc()`: Lấy một trang từ danh sách trống.
- `kfree()`: Trả một trang về danh sách trống.
- `kfreemem()`: Đếm số trang trống và quy đổi thành số byte RAM trống.

Hàm `kfreemem()` được bổ sung trong SCRUM-63, sử dụng `kmem.lock` để bảo vệ danh sách trong quá trình duyệt.

Công thức:

**Free Memory = Free Pages × 4096 bytes**

Giá trị đo được phản ánh số byte trong danh sách trang trống của bộ cấp phát xv6, không phải tổng bộ nhớ khả dụng theo hệ thống Linux.

## 3. Cơ chế cấp phát bộ nhớ ảo

Phân tích `kernel/vm.c`:

- `uvmalloc()`: Cấp phát và ánh xạ các trang bộ nhớ vật lý.
- `uvmdealloc()`: Thu nhỏ không gian địa chỉ và thu hồi các trang không còn sử dụng.
- `uvmfree()`: Giải phóng bộ nhớ user-space và page table.
- `uvmcopy()`: Sao chép các trang đã ánh xạ từ tiến trình cha sang tiến trình con.
- `vmfault()`: Xử lý truy cập vào trang chưa ánh xạ, hỗ trợ lazy allocation.

Với lazy allocation, việc tăng kích thước vùng nhớ qua `sbrk()` không nhất thiết làm giảm ngay số trang RAM trống. Trang vật lý được cấp phát khi tiến trình thực sự truy cập vùng nhớ tương ứng.

## 4. Quản lý tài nguyên tiến trình

Trong `kernel/proc.c`:

- `kfork()`: Kiểm tra quota container, cấp phát tiến trình và sao chép vùng nhớ.
- `freeproc()`: Giải phóng các tài nguyên liên quan đến tiến trình.
- `kwait()`: Thu hồi tiến trình con đã kết thúc và gọi `freeproc()`.
- `knproc()`: Đếm số slot tiến trình có trạng thái khác `UNUSED`.

Tiến trình ở trạng thái `ZOMBIE` vẫn chiếm slot cho tới khi được thu hồi.

`knproc()` duyệt từng slot dưới spinlock riêng của tiến trình, nên kết quả không phải snapshot nguyên tử của toàn bộ bảng tiến trình.

## 5. System call đo tài nguyên

SCRUM-63 bổ sung syscall `sysinfo()` với hai trường:

- `freemem`: Số byte bộ nhớ vật lý trống.
- `nproc`: Số slot tiến trình đang sử dụng.

Syscall được đăng ký với số hiệu 28 trong phiên bản đã kiểm thử.

Dữ liệu được truyền từ kernel về user-space thông qua `copyout()`.

## 6. Kết quả thực nghiệm

### Memory Benchmark

Thử nghiệm cấp phát 32 trang, mỗi trang 4096 byte.

| Chỉ số | Kết quả |
|---|---:|
| RAM trống trước cấp phát | 133255168 bytes |
| RAM trống sau cấp phát | 133124096 bytes |
| RAM trống sau thu hồi | 133255168 bytes |
| Bộ nhớ cấp phát | 131072 bytes |
| Bộ nhớ thu hồi | 131072 bytes |
| Chênh lệch cuối bài đo | 0 bytes |

**Kết luận:** Trong lần kiểm thử này, 32 trang được cấp phát và thu hồi đầy đủ theo số liệu `sysinfo()`.

### Process Benchmark

| Chỉ số | Kết quả |
|---|---:|
| Fork attempts | 100 |
| Successful forks | 100 |
| Failed forks | 0 |
| Elapsed ticks | 2 |
| Process slots trước/sau | 3 / 3 |
| RAM trống trước/sau | 133255168 / 133255168 bytes

## 7. Thiết kế memory quota theo container

Phần này chốt cách đếm trang user cho memory quota. Đơn vị quota là trang 4 KB. `max_pages == 0` nghĩa là không giới hạn. Chỉ tính trang vật lý user-space đã cấp phát thực tế; không tính page table, trapframe hoặc trang kernel. SCRUM-86 đã thêm helper và API cấu hình, nhưng chưa gắn helper vào đường cấp phát/giải phóng trong VM.

Cấu hình quota dùng `cont_set_mem(id, max_pages)`, syscall 31; chỉ host được cấu hình container active khác 0, giá trị âm bị từ chối và không cho hạ `max_pages` thấp hơn `pages_used`. Hai helper `container_reserve_pages(c, n)` và `container_release_pages(c, n)` được thêm trong SCRUM-86: reserve kiểm tra giới hạn và tăng bộ đếm dưới `c->lock`; release giảm bộ đếm dưới lock và panic nếu tham số/bộ đếm gây underflow.

Không dùng `p->sz` làm số trang đã dùng. Trong `sys_sbrk()`, nhánh lazy chỉ tăng `p->sz`; trang vật lý được cấp khi `vmfault()` xử lý truy cập. `uvmunmap()` cũng bỏ qua PTE không tồn tại hoặc không valid, nên bộ đếm cần thay đổi theo leaf mapping thật sự được tạo/gỡ.

### 7.1. Điểm hook và container sở hữu

| Điểm hook | Đường gọi và container sở hữu đã xác minh | Cách đưa container vào helper | Ghi chú thu hồi/rollback |
|---|---|---|---|
| `uvmalloc()` | `growproc()` gọi cho process hiện tại khi `sys_sbrk()` chọn nhánh eager; `kexec()` gọi để cấp segment ELF và stack trên page table mới của cùng process. | Thêm tham số `struct container *` rõ ràng; truyền owner của page table từ `growproc()` hoặc `kexec()`. | Khi `kalloc()` lỗi, hàm gọi `uvmdealloc(pagetable, a, oldsz)` để gỡ phần đã map. Khi `mappages()` lỗi, trang hiện tại được `kfree()` rồi phần trước đó được rollback qua `uvmdealloc()`. Mỗi PTE hợp lệ bị gỡ phải release một reservation. |
| `vmfault()` | Gọi từ `usertrap()` khi xử lý page fault; cũng gọi từ `copyin()`, `copyout()` và `copyinstr()` nếu `walkaddr()` không tìm thấy trang. Các hàm copy nhận page table/kích thước rõ ràng và chuyển chúng vào `vmfault()`. | Đưa owner container tường minh qua call chain của trap/copy helper; không suy ra quota từ `p->sz`. Các call site hiện xử lý address space của process, kể cả page table tạm của process trong `kexec()`. | Hiện `vmfault()` gọi `kalloc()`, zero page, rồi `mappages()`; nếu cấp phát hoặc ánh xạ lỗi thì không có mapping user mới còn lại. Với quota, reserve trước `kalloc()`; nếu `kalloc()` lỗi thì release reservation, nếu `mappages()` lỗi thì `kfree()` trang và release reservation. |
| `uvmcopy()` | `kfork()` gán `np->container = p->container` trước khi gọi `uvmcopy()`; các bản sao map vào page table của child và thuộc quota child. PTE không có hoặc không valid ở page table cha đều được bỏ qua. | Thêm tham số container và truyền `np->container`; không dùng owner page table cha một cách ngầm định. | Nếu reserve/`kalloc()` thất bại, đường `err` gọi `uvmunmap(new, 0, i / PGSIZE, 1)` để dọn các trang child đã map. Nếu `mappages()` lỗi thì trang hiện tại được `kfree()` trước khi vào đường dọn. Rollback phải release quota theo owner child cho từng leaf hợp lệ. |
| `uvmunmap(..., do_free)` | Được gọi bởi `uvmdealloc()`, `uvmfree()` và đường lỗi của `uvmcopy()`. `uvmunmap()` bỏ qua page-table entry không có hoặc không valid; chỉ `do_free != 0` mới `kfree()` physical page. | Thêm/thừa kế tham số container của page table owner. Chỉ release quota user page khi `do_free != 0` và PTE leaf đang valid, cùng trang được trả về allocator. | PTE trống/lazy hole không được đếm/thu hồi. `do_free == 0` dùng cho mapping trampoline/trapframe trong proc page table, chỉ xóa mapping và không thay đổi quota. |
| `uvmdealloc()` | Được gọi khi `growproc()` thu nhỏ vùng nhớ và khi `uvmalloc()` rollback phần trước đó đã map. | Nhận container owner từ caller (`growproc()`/`uvmalloc()`) rồi truyền xuống `uvmunmap()`. | Chỉ unmap khoảng giữa `PGROUNDUP(newsz)` và `PGROUNDUP(oldsz)`; số trừ thực tế là các PTE valid được `uvmunmap()` tìm thấy, không lấy trực tiếp từ chênh lệch `p->sz`. |
| `uvmfree()` | `proc_freepagetable()` gọi `uvmfree()` sau khi gỡ mapping trampoline/trapframe; `uvmfree()` unmap user pages nếu `sz > 0`, rồi `freewalk()` giải phóng page-table pages. | Nhận owner container qua `proc_freepagetable()` và truyền tới `uvmunmap()` user. Các trang page table do `freewalk()` giải phóng không tính quota. | `proc_pagetable()` gọi `uvmfree(pagetable, 0)` khi dựng mapping trampoline lỗi; khi mapping trapframe lỗi, trước đó unmap trampoline với `do_free=0`, rồi cũng `uvmfree(..., 0)`. Chưa có user pages trên các đường lỗi này. |
| `kexec()` | Tạo page table mới cho process hiện tại, cấp trang ELF/stack trước khi commit; khi thành công đổi `p->pagetable`, rồi giải phóng image cũ. | Truyền `p->container` cho allocation/fault/free helpers của cả image mới và cũ. | Nếu lỗi, giải phóng page table mới để rollback quota và giữ image cũ. Khi thành công, image mới và cũ cùng được tính trong thời gian chuyển tiếp cho đến khi image cũ được giải phóng. |
| `freeproc()` | Khi `kwait()` reap child, caller giữ `wait_lock` và `pp->lock`; `freeproc(pp)` thu hồi page table của child, không phải process đang chạy parent. `freeproc()` hiện đặt `p->container = 0` trước `proc_freepagetable()`. | Chụp `struct container *owner = p->container` trước khi clear pointer; truyền `owner` qua `proc_freepagetable()` đến `uvmfree()`/`uvmunmap()`. Không dùng `myproc()->container`. | Trang user của child phải release về container của child. Trường hợp `allocproc()` gọi `freeproc()` khi tạo lỗi có `p->sz == 0` và chưa có user mapping. |

### 7.2. Quy tắc reserve và rollback

Mỗi trang mới phải reserve một page từ container sở hữu trước khi gọi `kalloc()`. Nếu reserve thất bại thì không cấp trang; nếu thao tác nhiều trang (như `uvmalloc()` hoặc `uvmcopy()`) đã map các trang trước đó thì phải rollback chúng qua `uvmdealloc()`/`uvmunmap()`. Nếu `kalloc()` thất bại sau reserve thì release reservation ngay. Nếu `mappages()` thất bại thì `kfree()` trang vật lý vừa lấy và release reservation của trang đó. Các trang đã map trước đó được rollback qua `uvmdealloc()` hoặc `uvmunmap(..., do_free = 1)`, nơi mỗi PTE valid được gỡ sẽ release đúng một page. Các page-table page trung gian do walk/mappages tạo không thuộc quota và được thu hồi qua đường giải phóng page table hiện có.

Với `uvmcopy()` lỗi, child container là owner của các trang copy một phần; với `kexec()` lỗi, container hiện tại vẫn là owner của image mới tạm thời và các trang ấy phải được rollback, trong khi image đang chạy không đổi. Khi `kexec()` thành công, quota phản ánh đồng thời hai image cho tới khi image cũ được giải phóng; do đó quota chặt có thể làm `exec` thất bại trong lúc image mới được dựng dù image mới có thể vừa quota sau khi image cũ bị bỏ. Việc thu hồi từ `freeproc()` luôn dùng container đã chụp từ process bị thu hồi, kể cả khi `kwait()` được gọi bởi process thuộc container khác.

Các hook kể trên chỉ đếm user data pages. `freewalk()` vẫn giải phóng page-table pages, còn mappings của trampoline/trapframe được unmap với `do_free == 0`; chúng không làm thay đổi `pages_used`.

### 7.3. Trạng thái groundwork trong SCRUM-86

`container_reserve_pages(c, n)` từ chối container null, `n < 0`, container inactive hoặc trường hợp `max_pages > 0` và tổng trang vượt giới hạn; nếu hợp lệ, tăng `pages_used` dưới `c->lock`. `container_release_pages(c, n)` giảm bộ đếm dưới lock và panic nếu container/giá trị không hợp lệ hoặc số trang giải phóng lớn hơn `pages_used`. Đây là helper nền, hiện chưa được gọi từ `uvmalloc()`, `vmfault()`, `uvmcopy()` hay các đường free.

`kcontainer_set_mem(id, max_pages)` yêu cầu caller thuộc host, `0 < id < NCONTAINER`, container active và `max_pages >= 0`; quota dương không được đặt thấp hơn `pages_used`. Khi hợp lệ, chỉ cập nhật `max_pages` dưới `c->lock`. `kcontainer_info()` đã đọc/trả `max_pages` và `pages_used` dưới cùng lock. Test cấu hình trong `ctest` xác nhận set/readback 64 trang, từ chối giá trị âm và từ chối lời gọi setter từ trong container. Vì VM hooks chưa được nối, test này không chứng minh giới hạn cấp phát trang đã enforce; `pages_used` vẫn là 0 trong hoạt động hiện tại.

## 8. Cập nhật triển khai tuần 4 – SCRUM-94

### 8.1. Mục tiêu

Hoàn thiện cơ chế giới hạn bộ nhớ vật lý
theo từng container.

Các phần trước mô tả thiết kế và trạng thái
groundwork của tuần 3.

Trong tuần 4, memory accounting đã được
tích hợp vào các đường cấp phát và thu hồi.

### 8.2. Các hàm được bổ sung

- uvm_count_pages()
- uvmalloc_accounted()
- uvmdealloc_accounted()
- uvmcopy_accounted()
- proc_freepagetable_accounted()

### 8.3. Các vị trí tích hợp

- growproc(): Cấp phát và thu nhỏ heap.
- kfork(): Sao chép bộ nhớ tiến trình con.
- freeproc(): Thu hồi bộ nhớ tiến trình.
- kexec(): Quản lý bộ nhớ image mới và cũ.
- vmfault(): Cấp phát trang vật lý khi lazy fault.
- kcontainer_enter(): Chuyển quyền sở hữu bộ nhớ.

### 8.4. Nguyên tắc tính bộ nhớ

Chỉ tính các trang vật lý thuộc image tiến trình,
bao gồm trang bảo vệ stack.

Không tính:

- Kernel stack.
- Page table.
- Trapframe.
- Trampoline.

Công thức:

    RAM sử dụng = pages_used * 4096 byte

max_pages = 0 nghĩa là không giới hạn.

### 8.5. Kết quả thực nghiệm

Giới hạn RAM kiểm thử: 32 trang.

- Ban đầu: 5 trang.
- Cấp phát eager 4 trang: tăng lên 9 trang.
- Thu hồi: trở về 5 trang.
- Lazy allocation 4 trang chưa sử dụng: không tăng.
- Truy cập 2 trang lazy: tăng lên 7 trang.
- Thu hồi lazy allocation: trở về 5 trang.

Các yêu cầu vượt quota bị từ chối.

Sau khi tiến trình kết thúc và được reap:

    proc_count = 0
    pages_used = 0

Kết quả memquotatest: 0 failures.

### 8.6. Hạn chế

- Chưa tính toàn bộ chi phí bộ nhớ kernel.
- Exec tạm thời tính cả image cũ và image mới.
- Chưa kiểm thử đầy đủ lỗi cấp phát RAM giữa chừng.
- Việc duyệt vùng địa chỉ lazy lớn có thể
  làm tăng chi phí xử lý.

### 8.7. Kết luận

Memory quota đã được triển khai và kiểm thử
thành công trong các kịch bản T07–T09.

Chi tiết triển khai và kết quả kiểm thử:

- docs/Scrum94_handoff.md
- docs/test_evidence/scrum94_memory_quota.log

## 9. D16 — Thiết kế fault injection bộ nhớ vật lý (SCRUM-100.1)

Dùng một tiến trình `memhog` trong host xv6 để giữ trang vật lý thật, rồi kích hoạt từng đường lỗi trong một container riêng. Môi trường dự kiến là QEMU 3 hart, RAM 128 MiB, ảnh đĩa thử nghiệm riêng và một ca hoạt động tại một thời điểm. Đây là thiết kế cho giai đoạn triển khai tiếp theo.

### 9.1. API và điểm quan sát

- API user là `int sysinfo(struct sysinfo *)`, syscall 28. Cấu trúc trong `kernel/sysinfo.h` có hai trường `uint64`: `freemem` (byte) và `nproc` (slot). Thành công trả 0. `copyout()` thất bại trả -1. Dùng bộ đệm kết quả đã chạm trang từ lúc chuẩn bị, vì `copyout()` vào vùng lazy có thể tự cấp trang.
- `kfreemem()` duyệt `kmem.freelist` dưới `kmem.lock` và trả số node × 4096. Mỗi node là một trang vật lý trống trong allocator xv6. `kalloc()` trả 0 khi freelist rỗng tại thời điểm lấy lock. Đếm số trang trống bằng `freemem / 4096`. Gọi ở các mốc đồng bộ và sau một batch cấp phát để tránh duyệt freelist quá thường xuyên dưới áp lực.
- `knproc()` đếm từng slot khác `UNUSED` dưới khóa của slot, gồm cả zombie chưa reap. `sysinfo()` đọc bộ nhớ và số slot ở hai thời điểm, còn `cont_info()` lấy `pages_used` và `proc_count` dưới lock container. Đối chiếu khi các tiến trình thử nghiệm đã dừng ở barrier. `pages_used` tính các trang user đã map, kể cả stack guard. `freemem` còn phản ánh page table, trapframe, pipe và các cấp phát kernel khác.

### 9.2. Tạo áp lực và hiệu chỉnh mức dự phòng

1. Supervisor host tạo trước pipe điều khiển, watchdog, `memhog` và tiến trình thử nghiệm. Chuẩn bị vùng nhớ kết quả, biến status cho `wait()`, file ELF và argv hợp lệ trước khi tăng áp lực. Watchdog được fork trước, dùng thời hạn theo `uptime()` và chỉ giữ tài nguyên cần để dừng ca thử.
2. `memhog` thuộc container host, dùng `sbrk()` eager theo batch, chẳng hạn 256 trang khi còn xa mức đích. Sau mỗi lần thành công ghi qua con trỏ `volatile` vào mỗi trang mới để xác nhận trang đã chạm; ghi nhận lượng thực tế đã giữ và giữ nguyên vùng nhớ trong khi chờ lệnh qua pipe. Gần mức đích giảm dần batch đến một trang. Chừa thêm chỗ cho page-table page tại ranh giới mapping và đo lại sau mỗi bước cuối. Theo dõi break ban đầu và tổng số byte tăng thành công, dùng `sbrk(-n)` để nhả một phần hoặc toàn bộ vùng đã thêm. `exit()` và `wait()` là bước thu hồi cuối.
3. Bắt đầu hiệu chỉnh với **512 trang trống (2 MiB)** khi đã dựng xong fixture. Đo chi phí của ca thành công khi RAM dư, gồm cả metadata, rồi chọn số trang trống thấp hơn nhu cầu đỉnh của thao tác đích nhưng đủ cho thao tác điều khiển và các bước setup cần đi qua. Với eager và fork có thể tăng số trang của request hoặc image cha. Với exec có thể dùng ELF hợp lệ có BSS lớn để tăng nhu cầu RAM mà vẫn giữ dự phòng. Mức 512 trang là điểm khởi đầu cần kiểm chứng, không phải số đo đã xác nhận.
4. Chỉ hạ xuống dưới mức dự phòng trong cửa sổ ngắn đã được watchdog bảo vệ cho ca cần cạn sạch, đặc biệt lazy fault. Tiến trình, pipe, stack và buffer báo trạng thái phải đã resident. Không phụ thuộc vào fork, exec, mở pipe mới hay chạm vùng lazy của supervisor trong cửa sổ này. Nếu không đạt mức RAM đích, không thể quan sát được phản hồi hoặc quá thời hạn, kết thúc vòng đo và trả RAM trước khi phân loại kết quả.
5. Đường cleanup bình thường gửi lệnh nhả RAM, đóng pipe và reap các child. Khi thấy lỗi hoặc timeout, watchdog có thể kill `memhog` bằng PID toàn cục để thoát áp lực. Supervisor reap rồi mới lấy số liệu cuối; khi thử kill supervisor thì watchdog vẫn phải có khả năng kill `memhog` độc lập và tiến trình mồ côi phải được `init` thu hồi. Nếu guest mất tiến triển và watchdog không chạy được, dùng timeout phía host để dừng QEMU và giữ transcript. Khởi động lại là cách phục hồi phiên thử, và không được tính là chứng cứ cleanup trong guest.

### 9.3. Ma trận lỗi và phân loại nguyên nhân

Chạy mỗi đường ít nhất ba lượt độc lập. Trước hết chạy đối chứng cùng thao tác khi RAM dư. Trong ca vật lý đặt `max_pages=0`, quota CPU không giới hạn và chừa đủ `max_proc` cho fork. Xác nhận `nproc < NPROC` tại barrier, còn PID khả dụng trong namespace mới, đường dẫn ELF và argv hợp lệ, địa chỉ đích trong heap hợp lệ. Nếu dùng nhiều container qua các lượt, reboot theo nhóm để tránh hết slot descriptor do vòng đời container hiện tại. Chạy thêm đối chứng với RAM dư và giới hạn `max_pages` thấp, hoặc `max_proc` đã đầy cho ca fork, mỗi lần đổi đúng yếu tố cần phân biệt.

| Ca | Cách kích hoạt | Kết quả và bằng chứng cần thu |
|---|---|---|
| `sbrk` eager | Gọi `sbrk(n)` với số trang lớn hơn RAM trống đã chốt, break và kích thước hợp lệ. Ưu tiên để cấp được một phần trước khi lỗi. Lặp riêng trong vùng page table đã có và tại ranh giới cần page table mới nếu muốn kiểm tra cả hai điểm. | `growproc()` trả lỗi và user nhận `SBRK_ERROR`. `sbrk(0)` giữ break cũ, dữ liệu cũ nguyên vẹn, `pages_used` và `proc_count` về mức trước thao tác. `uvmalloc()` gỡ các leaf đã map, `uvmalloc_accounted()` trả reservation. |
| `fork` | Chuẩn bị parent với nhiều trang đã chạm. Đặt RAM trống đủ cho trapframe và page table ban đầu nhưng thấp hơn số trang cần copy. Ca cạn sâu có thể kiểm tra riêng lỗi tạo trapframe/page table. | `fork()` trả -1, dữ liệu cha giữ nguyên, số slot và quota về mức trước gọi. Xác nhận không xuất hiện child mới. `uvmcopy()` gỡ bản sao dở, `uvmcopy_accounted()` trả reservation và `kfork()` hoàn tác slot/giải phóng phần dựng child. |
| `exec` | Dùng ELF và argv đã chạy thành công ở đối chứng. Chừa RAM cho trang tạm argv trong `sys_exec()` và page table mới, rồi chọn ELF có segment/BSS hoặc stack khiến image mới không thể cấp đủ khi vẫn giữ image cũ. | `exec()` trả -1, chương trình cũ phát marker và xác nhận dữ liệu gốc còn nguyên. `kexec()` đi qua nhánh `bad` để dọn image tạm, `sys_exec()` trả trang argv. `pages_used` và `proc_count` giữ mức của image cũ. Lỗi ở argv và lỗi đang dựng image được ghi riêng. |
| Lazy page fault | Worker tạo vùng bằng `sbrklazy()` trước khi tăng áp lực và xác nhận chưa tăng `pages_used`. Chừa barrier với địa chỉ chủ đích chưa map. Hạ RAM trống xuống 0 trong cửa sổ ngắn rồi cho worker ghi trực tiếp bằng CPU vào trang hợp lệ đó. Có thể tạo một ca khác với một trang vật lý trống và mapping cần thêm page-table page. | `vmfault()` trả 0 nếu cấp trang hoặc map thất bại và hoàn tác reservation. Fault từ user mode bị đánh dấu killed; supervisor thấy `wait()` trả đúng PID và status -1; marker sau phép ghi vắng mặt. Reap xong, `pages_used=0` và `proc_count=0` cho container chỉ chứa worker đó. Sau khi nhả áp lực, thử cùng thao tác trong ca đối chứng và xác nhận trang được chạm thành công. |

Bộ đếm RAM thấp, ca đối chứng và giá trị trả về giúp phân loại nguyên nhân. Khi cần xác nhận một **call site cụ thể** đã nhận `kalloc() == 0`, dùng GDB trong một phiên QEMU chẩn đoán riêng để ghi đường trả lỗi và stack của tiến trình đích. Đặc biệt, `walk()` cũng có thể hết RAM khi dựng page table. Nếu chỉ thấy `-1` với nhiều đường lỗi còn khả dĩ, ghi **INCONCLUSIVE** cho call site. Lỗi chỉ xuất hiện do `max_pages` hoặc `max_proc` đầy trong ca RAM dư thuộc nhóm quota/slot. Không tính các ca đó là bằng chứng physical exhaustion.

### 9.4. Mốc đo, cleanup và tiêu chí kết luận

Ghi `sysinfo.freemem`, `sysinfo.nproc`, `cont_info.pages_used`, `cont_info.proc_count`, các giới hạn áp dụng, break hoặc marker liên quan, PID/status, thời hạn và số trang `memhog` đang giữ tại từng mốc:

- **B0:** Guest rảnh trước khi tạo fixture.
- **B1:** Fixture và worker đã sẵn sàng, trước khi giữ RAM.
- **B2:** Áp lực ổn định ngay trước thao tác thử. Lấy lại mẫu nếu có hoạt động ngoài ca thử.
- **B3:** Ngay sau khi syscall lỗi hoặc sau khi reap worker lazy, trong khi `memhog` vẫn giữ áp lực.
- **B4:** Sau khi nhả áp lực, đóng pipe, thu hồi worker/supervisor/watchdog theo cấu trúc cha–con, dọn fixture và để guest trở lại trạng thái đo ở B0. Chụp `cont_info()` từ host sau reap để kiểm tra bộ đếm container về 0.

So B2 với B3 để kiểm rollback tức thời và B0 với B4 để kiểm rò rỉ. Trong eager hoặc lazy, nếu `walk()` đã tạo page table trung gian trước khi lỗi, các đường rollback leaf hiện tại có thể để bảng trung gian tồn tại trong image đang sống đến lúc `freewalk()`. Chặn yếu tố này trong ca đối chứng bằng cách dùng vùng mapping đã có hoặc đo và giải thích riêng. Yêu cầu thu hồi toàn bộ trang của fixture sau khi image được thu hồi. Bất kỳ chênh lệch ở B4 phải được truy nguyên, và nên đo baseline idle nhiều lần để phân biệt nhiễu với thất thoát.

- **PASS:** Quan sát được lỗi vật lý theo ca đã định, kết quả syscall hoặc trạng thái exit đúng, image/break còn nguyên ở ca cần rollback, và tất cả counter trở về mức mong đợi sau cleanup. Ca đối chứng thành công khi bỏ áp lực hoặc có kết quả quota/slot riêng đúng dự kiến. Lặp cả cleanup khi thao tác thành công, khi thao tác lỗi và khi kill `memhog` hoặc worker. Guest còn phản hồi và làm được một cấp phát bình thường sau khi nhả RAM.
- **FAIL:** Kernel panic, guest mất tiến triển đến timeout, lỗi ở đối chứng hợp lệ, rollback làm sai break/image, process không được reap, reservation/slot còn sót hoặc số trang vật lý trống hụt sau cleanup mà không giải thích được.
- **INCONCLUSIVE:** Áp lực chưa đủ, có nhiễu cấp phát, chạm giới hạn quota/slot ngoài dự kiến hoặc chưa phân biệt được vị trí lỗi. Lưu số đo và hiệu chỉnh lại mức RAM hoặc fixture trước khi kết luận.

Rủi ro chính là thiếu RAM cho chính kênh điều khiển, mẫu global thay đổi giữa hai phép đọc, chi phí page table ở ranh giới, và việc argv/image cũ và mới cùng chiếm RAM trong exec. D16 chốt phương pháp đo, không áp dụng kết quả giả định cho T07–T09. Triển khai `memhog`, harness và chạy stress thuộc bước tiếp theo.
