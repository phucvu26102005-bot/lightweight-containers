# SCRUM-107 — Documentation Hygiene, Integration and Release Preparation

## Trạng thái

Đang chuẩn bị nhánh review. Phạm vi SCRUM-103 được loại trừ theo yêu cầu của người dùng: không chạy lại toàn bộ T01–T16, soak test hoặc tích hợp hạng mục đó.

## 4.1 — Rà soát tài liệu và fixture

- `user/setupc1.c` đã được sửa idempotent trong SCRUM-101; bằng chứng chạy hai lần trên cùng filesystem và `roottest` 0 failures nằm tại [`F6_setupc1_idempotent.txt`](../test_evidence/F6_setupc1_idempotent.txt). Commit: `77e438b`.
- Handoff SCRUM-101 đã ghi nhận việc khôi phục đúng nội dung `Scrum93_handoff.md`, đối chiếu Scrum92–97 và sửa thống kê/container-run; xem [`Scrum101_handoff.md`](../week5_handoff_files/Scrum101_handoff.md).
- Architecture và thiết kế CPU quota hiện phản ánh soft quota, lượt T12 vượt mốc tham chiếu 3.000.000 (đỉnh 3.001.804), và T09 physical OOM còn thiếu bằng chứng trực tiếp từ allocator. Xem [`architecture_week4.md`](../week4_handoff_files/architecture_week4.md), [`cpu_quota_design.md`](../cpu_quota_design.md), và [`SCRUM-100_handoff.md`](../week5_handoff_files/SCRUM-100_handoff.md).

Các chi tiết đối chiếu ma trận, kiểm thử tích hợp, nhánh, commit và tag sẽ được bổ sung sau khi hoàn tất các subtask tiếp theo.

## 4.2 — Đồng bộ regression và integration matrix

- T09 được ghi PARTIAL: quota regression PASS; PHYSICAL OOM vẫn INCONCLUSIVE vì chưa có bằng chứng trực tiếp tại allocator. Không đổi trạng thái dựa trên các pha CONTROL/QUOTA/WATCHDOG hoặc số RAM thấp.
- T12 ghi rõ kết quả chức năng và kết quả mốc tham chiếu riêng: SCRUM-99.6 có một lượt 5/20, 3 worker đạt 3.001.804, vượt mốc tham chiếu 3.000.000 là 1.804 đơn vị. Soft quota và giới hạn của mốc được mô tả tại `cpu_quota_design.md` mục 12.4; ma trận liên kết trực tiếp raw log và regression.
- Ma trận hiện tại vẫn có 17 mục: 16 PASS và T09 PARTIAL. Con số thống kê 14/16 (87,5%) ở mục lịch sử tuần 4 không bị thay bằng kết quả tuần 5.
- Architecture, memory-accounting design và CPU-quota design đã được đối chiếu với code/evidence SCRUM-100 và SCRUM-99.6; trạng thái T09/T12 của chúng đã khớp. Chỉ integration matrix cần liên kết rõ hơn tới log mới.
- Theo yêu cầu người dùng, không chạy lại T01–T16 hoặc soak tests thuộc SCRUM-103; các bằng chứng tích hợp SCRUM-99/100 hiện có được giữ nguyên.

## 4.3 — Tích hợp và kiểm tra build

- Nhánh tích hợp review: `feat/scrum-107-integration`, tạo từ HEAD đã tích hợp SCRUM-99/100/101/102/106. Nhánh đã push lên `origin`; trạng thái remote được xác nhận bằng `git ls-remote --heads`. Không phát hiện thay đổi tracked chưa commit từ thành viên khác; các file prompt/report chưa theo dõi được giữ nguyên.
- Clean build trong worktree riêng thành công: [`SCRUM107_clean_build.log`](SCRUM107_clean_build.log).
- `ctest` trên kernel vừa build kết thúc `Container Test Finished: 0 failures`: [`SCRUM107_ctest.log`](SCRUM107_ctest.log).
- Không chạy toàn bộ T01–T16 hoặc soak test thuộc SCRUM-103 theo yêu cầu người dùng. Build artifacts vẫn bị ignore và không được đưa vào Git.
- Không có xung đột khi tạo nhánh tích hợp. Commit matrix sẽ ghi đầy đủ các commit upstream/local sau khi hoàn tất subtask 4.3.

## Task–commit table

| Task/subtask | Commit | Tình trạng |
|---|---|---|
| SCRUM-99 — CPU quota/sleeplock integration | `93ed511` | Code, T12/F3 evidence và regression; được giữ nguyên. |
| SCRUM-100 — memory fault/FD isolation | `440141a` | Code và evidence; handoff ghi PHYSICAL INCONCLUSIVE. |
| SCRUM-101 4.1 — setupc1 fixture | `77e438b` | PASS, log F6. |
| SCRUM-101 4.2 — handoff placement | `0ca8590` | Đã khôi phục đúng nội dung. |
| SCRUM-101 4.3 — số liệu và container-run | `2c4ccbc` | Đã đối chiếu evidence lịch sử. |
| SCRUM-101 4.4 — docs/code sync | `2dd3167` | Đã cập nhật architecture/design/handoff. |
| SCRUM-101 4.5 — format | `8f0e19c` | PASS, format riêng. |
| SCRUM-101 handoff | `d7c22b6` | Bảng đối chiếu Scrum92–97 và nguồn số liệu. |
| SCRUM-102 5.1/5.2/5.3 | `52bcb99` / `bd45128` / `629f459` | Method, raw logs, thống kê/analysis. |
| SCRUM-102 handoff | `006f127` | PARTIAL theo giới hạn đo đã nêu. |
| SCRUM-106 3.1/3.2/3.3/3.4 | `0adebd5` / `47acb8f` / `7edafb6` / `16252eb` | Mỗi subtask có commit riêng. |
| SCRUM-106 handoff/evidence fixes | `8e39786`, `67832ed`, `5379756` | Handoff, newline logs, sửa delta. |
| SCRUM-107 4.1 | `0322c36` | Audit docs/fixture. |
| SCRUM-107 4.2 | `e9c12de` | Matrix và T09/T12 được đồng bộ. |
| SCRUM-107 4.3 | `887c924` | Clean build + ctest evidence, handoffs 106/107. |
| SCRUM-107 4.4 (chuẩn bị) | `75e3034` — `docs: prepare SCRUM-107 release handoff` | Handoff ghi tag audit; tag/push vẫn chờ xác nhận target. |
| SCRUM-107 handoff follow-up | `fb2a730`, `c13cb44` | Xác nhận nhánh remote và làm rõ target tag. |

SCRUM-103 không được thêm theo chỉ đạo mới nhất của người dùng. Không có commit/handoff SCRUM-103 hay thay đổi tracked chưa commit mang nhãn đó trong checkout. `origin/scrum-99-100` trỏ tới `440141a`; SCRUM-99/100 là tổ tiên của nhánh review hiện tại.

## 4.4 — Tag audit và bước chờ xác nhận

Đã kiểm tra tag cục bộ và `git ls-remote --tags origin`:

| Tag | Cục bộ | Remote `origin` |
|---|---|---|
| `week2-stable` | Có | Có |
| `week3-integrated` | Có | Có |
| `verified-v1`, `verified-v2`, `xv6-riscv-rev5` | Có | Chưa thấy |
| `week3-final`, `week4-final`, `week5-integrated` | Chưa có | Chưa có |

Các tag tuần 3/4/5 nêu trong acceptance SCRUM-103 không được tạo trong phạm vi này theo chỉ đạo không thêm SCRUM-103. Đề xuất tag release riêng cho SCRUM-107 là `week6-integrated`, trỏ tới commit handoff/review cuối trên nhánh `feat/scrum-107-integration`. Nhánh đã được push và xác nhận bằng `git ls-remote`; tag chưa tạo hoặc đẩy. Hash tip cuối được nêu trong báo cáo hoàn tất để người dùng xác nhận trước thao tác tag theo acceptance.

## Cập nhật sau SCRUM-104

Các trạng thái T09 và ma trận được ghi ở trên phản ánh thời điểm bàn giao SCRUM-107, trước khi hoàn tất trace allocator. SCRUM-104 sau đó xác minh physical OOM 4/4 ca, 12/12 lượt; xem [bàn giao SCRUM-104](SCRUM-104_handoff.md) và [ma trận tích hợp cập nhật](../integration_test_matrix.md#9-cập-nhật-t09-tuần-6--scrum-104). Vì vậy các ghi chú T09 ở mục 4.2 và thống kê ma trận ở trên là lịch sử, không phải trạng thái kiểm thử hiện hành.
