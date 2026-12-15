# WEEK 7 INTEGRATED HANDOFF

## Snapshot và nhánh

- Nhánh closeout: `feat/scrum-113-week7-closeout`.
- Snapshot tích hợp đã qua build/QEMU smoke SCRUM-109: `fecee36` (`docs: complete SCRUM-109 integration review`).
- SCRUM-111 report commit: `b3432a8`.
- SCRUM-110/SCRUM-112 evidence commits gốc: `375744e7c4b91a00e904c78753f50a81404a9915` / `abb49ef39e9558d852e867e60a7544ba34dc1670`; nội dung được cherry-pick tuyến tính vào nhánh closeout, không tạo merge commit.
- Không merge vào `main`.

## Chức năng và trạng thái bằng chứng

| Khu vực | Trạng thái trong evidence tuần 7 | Nguồn |
|---|---|---|
| Container lifecycle / destroy / reuse | Smoke SCRUM-109 đạt; demo SCRUM-112 đạt trên snapshot được ghi trong demo | [SCRUM-109 smoke](week7_integration_build.txt), [SCRUM-112 console](SCRUM-112_phuc_demo_evidence.txt) |
| PID namespace | `pidns_test` không failure trong smoke; demo namespace đạt trên snapshot SCRUM-112 | [SCRUM-109 smoke](week7_integration_build.txt), [SCRUM-112 handoff](SCRUM-112_phuc_handoff.md) |
| Memory quota và rollback | `memquotetest` 0 failures; demo đạt; benchmark xác nhận cấp/thu hồi 32 trang | [SCRUM-109 smoke](week7_integration_build.txt), [SCRUM-112 console](SCRUM-112_phuc_demo_evidence.txt), [SCRUM-111 report](../test_evidence/performance_week7.md) |
| CPU quota | Demo đạt trong phạm vi soft quota; SCRUM-110 ghi 2/45 lượt vượt mốc D15 trên snapshot `880c215` | [SCRUM-112 handoff](SCRUM-112_phuc_handoff.md), [SCRUM-110 regression](week7_final_regression.txt) |
| Root isolation | `roottest` 0 failures trong smoke; demo SCRUM-112 cũng có evidence | [SCRUM-109 smoke](week7_integration_build.txt), [SCRUM-112 console](SCRUM-112_phuc_demo_evidence.txt) |
| File descriptor isolation | `fdprobe launch closed` PASS, FD0–2 còn dùng được và FD3 đã đóng trong smoke | [SCRUM-109 smoke](week7_integration_build.txt) |
| Hồi quy và soak | 16/16 suites, 3/3 vòng soak đạt trên snapshot `880c215` | [SCRUM-110 handoff](SCRUM-110_handoff.md) |
| Accounting benchmark | n=5/kernel cho CPU, memory, process; report không suy đoán nhân quả | [SCRUM-111 report](../test_evidence/performance_week7.md) |

## Hạn chế cần giữ trong tài liệu

1. **Snapshot mismatch:** SCRUM-110 và SCRUM-112 transcript xác định kernel tree là `880c215`, trong khi snapshot build/smoke SCRUM-109 là `fecee36`. So sánh `kernel/`, `user/` cho thấy khác biệt ở `kernel/proc.c`, `user/cpuovershoot.c`, `user/cpusleeptest.c`, `user/fdprobe.c`, `user/memfaulttest.c`, `user/memhog.c` và `user/setupc1.c`. Vì vậy 16/16 regression, soak 3/3 và demo không thể đại diện đầy đủ cho chính xác tree cuối SCRUM-109.
2. **CPU quota:** quota là soft quota; kết quả 2/45 lượt vượt D15 là quan sát của snapshot SCRUM-110, không phải ngưỡng cứng.
3. **Benchmark CPU:** mức tăng trung bình +3.451% nhỏ hơn SD mẫu ở cả hai nhóm; không kết luận nguyên nhân.
4. **Benchmark memory/process:** memory đo số byte cấp/thu hồi, không đo latency. Process benchmark chạy trên host và đo tick nguyên, không đo PID translation trong namespace.
5. **T09:** physical OOM được xác nhận ở các transcript SCRUM-104/110 theo các snapshot được ghi, không suy rộng qua khác biệt mã nguồn.

## Hướng phát triển

- Rerun test suite cần thiết trên chính snapshot được chọn làm release candidate, lưu commit SHA trong từng log và đối chiếu với branch tip.
- Bổ sung benchmark latency cho cấp phát memory quota và workload process bên trong PID namespace; tăng độ phân giải thời gian cho process benchmark.
- Tiếp tục đánh giá CPU quota theo nhiều cấu hình hart/workload và ghi riêng overshoot cùng baseline từng boot.
- Đồng bộ trạng thái Jira sau khi kết nối Jira được xác nhận; đính kèm hash nhánh, report và log tương ứng.

## Tham chiếu

- [Progress Report tuần 7](Week7_Progress_Report.md)
- [Task–commit–log matrix SCRUM-109–113](SCRUM-109_to_113_task_commit_matrix.md)
- [SCRUM-109 code review](SCRUM-109_code_review.md)
- [Build/QEMU smoke transcript](week7_integration_build.txt)
- [SCRUM-110 handoff](SCRUM-110_handoff.md)
- [SCRUM-111 benchmark report](../test_evidence/performance_week7.md)
- [SCRUM-112 demo handoff](SCRUM-112_phuc_handoff.md)
