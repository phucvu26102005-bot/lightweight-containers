# SCRUM-109–113 Task–Commit–Evidence Matrix

| Task | Commit hash (source / closeout) | Result | Evidence paths |
|---|---|---|---|
| SCRUM-109 | `fecee36d43c2ed52b957fc41679df16efe7a8bdd` | Review, clean build, QEMU 3 harts/128 MiB smoke completed; no full regression run in this task | `docs/week7_handoff_files/SCRUM-109_code_review.md`; `docs/week7_handoff_files/week7_integration_build.txt` |
| SCRUM-110 | `375744e7c4b91a00e904c78753f50a81404a9915` source; `1b66ba3f675924f35b19643ad8174bf433e4673d` linear cherry-pick on closeout branch | 16/16 regression, 3/3 soak on recorded snapshot `880c215`; current-tree applicability limited | `docs/week7_handoff_files/SCRUM-110_handoff.md`; `docs/week7_handoff_files/week7_final_regression.txt`; `docs/week7_handoff_files/week7_soak_test.txt` |
| SCRUM-111 | `b3432a86e941a21d51c860bc0d3aee44fd6d6928` | Five runs per kernel reused; mean/SD/delta and limitations published | `docs/test_evidence/performance_week7.md`; `docs/week7_handoff_files/SCRUM-111_benchmark.txt`; raw logs `docs/test_evidence/scrum106_{week3,integrated}_run1..5.txt` |
| SCRUM-112 | `abb49ef39e9558d852e867e60a7544ba34dc1670` source; `17f0bc6be0dffd54f21075c90b980dce3f88e3f2` linear cherry-pick on closeout branch | Seven demos plus one fork-pressure case PASS on recorded snapshot `880c215` | `docs/week7_handoff_files/SCRUM-112_phuc_handoff.md`; `docs/week7_handoff_files/SCRUM-112_phuc_demo_preparation.md`; `docs/week7_handoff_files/SCRUM-112_phuc_demo_evidence.txt` |
| SCRUM-113 | Closeout report/handoff commit to be filled after first commit | Five-section report, integrated handoff, matrix and separate development branch; no main merge | `docs/week7_handoff_files/Week7_Progress_Report.md`; `docs/week7_handoff_files/Week7_Integrated_Handoff.md`; this matrix |

## Snapshot notes

- `fecee36` is the SCRUM-109 build/smoke snapshot and matches the SCRUM-111 benchmarked kernel/user tree as recorded in that evaluation.
- SCRUM-110 and SCRUM-112 evidence names `880c215`. The following code files differ between that snapshot and `fecee36`: `kernel/proc.c`, `user/cpuovershoot.c`, `user/cpusleeptest.c`, `user/fdprobe.c`, `user/memfaulttest.c`, `user/memhog.c`, `user/setupc1.c`. Treat the test scope as snapshot-specific.
- `1b66ba3` and `17f0bc6` preserve the task evidence as linear cherry-picks. No merge commit was created by this closeout.
