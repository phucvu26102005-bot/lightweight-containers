# WEEK 7 PROGRESS REPORT

## Project: Lightweight Containers on xv6-riscv

## 1. Summary

Tuần 7 tập trung rà soát bản tích hợp, xác nhận build và smoke test QEMU, tổng hợp regression/soak và benchmark, rồi chuẩn bị bàn giao cuối tuần. Các deliverable được tập hợp trên nhánh phát triển `feat/scrum-113-week7-closeout`; không tạo merge commit và không merge vào `main`.

SCRUM-109 xác nhận kernel và các chương trình user build thành công với QEMU 3 hart, RAM 128 MiB; smoke test cho lifecycle, PID namespace, memory quota, root isolation và file descriptor isolation đạt. SCRUM-110 cung cấp 16/16 hồi quy và 3/3 vòng soak trên snapshot được ghi trong log. SCRUM-111 tái sử dụng năm lượt benchmark độc lập mỗi phiên bản: CPU trung bình tăng 3.451% ở bản tích hợp nhưng chênh lệch nhỏ hơn độ lệch chuẩn từng nhóm. SCRUM-112 ghi nhận bảy demo cùng một ca áp lực fork đạt.

**Phạm vi cần lưu ý:** transcript SCRUM-110 và SCRUM-112 ghi snapshot `880c215`; mã kernel/user của snapshot đó khác một số file ở snapshot tích hợp tuần 7 `fecee36`. Vì vậy các kết quả 16/16, soak và demo mô tả snapshot `880c215`, không được xem là hồi quy đầy đủ trên đúng snapshot `fecee36`. Build/QEMU smoke của SCRUM-109 và benchmark SCRUM-111 có phạm vi riêng như mô tả trong handoff.

## 2. Technical Activities

- Rà soát SCRUM-104–108, tài liệu, syscall/ABI và test status; build sạch kernel/user với `CPUS=3`; khởi động QEMU 128 MiB và chạy smoke checks. Chi tiết: [SCRUM-109 review](SCRUM-109_code_review.md), [build và QEMU transcript](week7_integration_build.txt).
- Kiểm tra hồi quy T01–T16, QEMU usertests, fdprobe, CPU quota và soak ba vòng theo transcript SCRUM-110. Bằng chứng: [SCRUM-110 handoff](SCRUM-110_handoff.md), [final regression](week7_final_regression.txt), [soak](week7_soak_test.txt). Kết quả áp dụng cho snapshot `880c215`.
- Tổng hợp benchmark CPU, memory và process từ SCRUM-106. Mỗi kernel có 5 boot riêng, cùng cấu hình QEMU 128 MiB/3 harts; tham số lần lượt 100 ticks, 32 trang và 100 fork/wait. Xem [báo cáo benchmark](../test_evidence/performance_week7.md) và [transcript SCRUM-111](SCRUM-111_benchmark.txt).
- Đưa vào bàn giao bảy demo container/resource quota cùng một ca fork pressure; chi tiết ở [SCRUM-112 handoff](SCRUM-112_phuc_handoff.md), [kịch bản](SCRUM-112_phuc_demo_preparation.md) và [console evidence](SCRUM-112_phuc_demo_evidence.txt). Demo được chạy trên snapshot `880c215`.
- Lập task–commit matrix và rà soát đường dẫn log: [SCRUM-109–113 task/commit matrix](SCRUM-109_to_113_task_commit_matrix.md).

## 3. Personal Contribution and Task Summary

Trong phạm vi tổng hợp SCRUM-113, công việc gồm gom các handoff và transcript hiện có; đối chiếu commit/snapshot; viết báo cáo 5 mục và integrated handoff; lập matrix task–commit–log; chuẩn bị nhánh riêng để push. Kết quả benchmark SCRUM-111 và review/build SCRUM-109 được lưu trong nhánh này. Handoff SCRUM-110 và SCRUM-112 giữ nguyên nội dung/bằng chứng gốc, đồng thời ghi rõ snapshot được kiểm thử.

| Task | Kết quả tổng hợp |
|---|---|
| SCRUM-109 | Review và build/QEMU smoke đạt; xem task matrix và hai log liên kết. |
| SCRUM-110 | 16/16 regression và 3/3 soak trên `880c215`; snapshot lệch với bản tích hợp mới hơn. |
| SCRUM-111 | Năm lượt/phiên bản; CPU +3.451%, chưa tách được khỏi biến thiên; memory/process đạt invariant đã đo. |
| SCRUM-112 | Bảy demo và một ca áp lực fork đạt trên `880c215`; giới hạn được ghi trong handoff. |
| SCRUM-113 | Báo cáo, integrated handoff và matrix được tạo trong nhánh closeout riêng. |

Hash đầy đủ và các log cụ thể nằm trong task matrix, là nguồn tra cứu commit–evidence của tuần.

## 4. Code Review and Test Assessment

- **Build và smoke:** SCRUM-109 clean build thành công; QEMU smoke exit 0. Các kiểm tra FD launcher, 100 vòng lifecycle, PID namespace, memory quota và root isolation đều báo PASS/0 failures trong transcript.
- **Regression/soak:** SCRUM-110 ghi 16/16 PASS, 3/3 soak PASS, T09 physical OOM đối chiếu 12/12 lượt, T12 soft quota có 2/45 lượt vượt mốc tham chiếu D15 và đỉnh 3.006.169. Đây là bằng chứng của snapshot `880c215`; không chuyển kết luận sang `fecee36` vì kernel/user tree khác nhau.
- **Benchmark:** CPU integrated mean 613364.6 so với 592903.2 iterations/100 ticks (+3.451%). SD mẫu là 26574.78 và 22488.57; chưa có bằng chứng để kết luận nguyên nhân. Memory cấp/thu hồi 131072 bytes ở cả hai bản. Process đạt 100/100 fork và 1 tick ở cả hai bản. Benchmark process chạy ngoài PID namespace.
- **Demo:** SCRUM-112 xác nhận lifecycle, process quota, PID namespace, root isolation, FD launcher closure, memory quota và CPU soft quota trong các kịch bản đã lưu. Không có panic/deadlock trong phạm vi demo; điều đó không chứng minh mọi workload.
- **Git/dữ liệu:** Các file cá nhân untracked có trước được giữ nguyên, không đưa vào commit. Build artifact không được thêm. `git diff --check` được chạy trước khi publish commit.

## 5. Next Steps

- Chạy lại regression/soak trên đúng commit tích hợp cuối tuần 7 nếu cần một xác nhận duy nhất áp dụng cho mọi thay đổi kernel/user trong nhánh.
- Giữ CPU quota được mô tả là soft quota; đo lặp lại workload container nếu cần tách overhead CPU accounting và PID translation. Benchmark hiện tại chưa đo riêng các đường này.
- Tiếp tục theo dõi các giới hạn đã có trong handoff: độ phân giải tick cho process benchmark, chưa có allocation latency benchmark, và physical OOM chỉ áp dụng cho bằng chứng snapshot đã ghi.
- Đưa commit/hash/evidence vào Jira khi Atlassian/Jira connection sẵn sàng. Nhánh GitHub được push riêng; không merge vào `main`.
