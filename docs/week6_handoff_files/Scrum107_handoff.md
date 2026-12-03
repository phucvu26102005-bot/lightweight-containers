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
