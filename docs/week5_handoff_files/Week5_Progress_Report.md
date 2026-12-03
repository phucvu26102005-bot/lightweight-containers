# WEEK 5 PROGRESS REPORT

## Project: Lightweight Containers on xv6-riscv

## 1. Summary

SCRUM-103 reran T01–T16 on the integrated kernel commit `bbf45f0fafda30835a989f450ec03046fee5d466` using QEMU `virt`, 128 MiB RAM, and 3 harts. Fifteen tests passed; T09 remains PARTIAL because direct physical OOM evidence is inconclusive. The repeated stress sequence completed three consecutive runs each of `forkbombtest`, `multi_ctest`, and `lifetest` in one boot without panic and with a final `HOST_OK_AFTER_REPEATS` marker.

T12's 9 configurations each completed 5 validated trials. CPU quota remains soft: quota 2/20 with 3 workers peaked at 3,002,520 time-counter units, above the 3,000,000 reference. T16 ended with `ALL TESTS PASSED`.

## 2. Technical Activities

- Reran T01–T16 against a clean filesystem image shared by hash across per-test copies. QEMU parameters were held at 128 MiB and 3 harts.
- Rebuilt the base image after discovering that an initial combined attempt contained stale fixture files. Those first logs are preserved as invalid diagnostic evidence and excluded from the results.
- Reran CPU overshoot as 9 configurations × 5 trials and captured runtime traces, host baselines, and summary statistics.
- Repeated fork bomb, concurrent container, and lifecycle tests three times each in one QEMU boot.
- Reran quick xv6 usertests. All tests passed.
- Kept T09 PARTIAL because quota rollback passing does not prove physical allocator OOM behavior.

## 3. Task and Commit Summary

| Task | Summary | Commit |
|---|---|---|
| SCRUM-101 | Documentation hygiene and fixture cleanup | See `git log` entries for SCRUM-101 |
| SCRUM-102 | Accounting overhead measurement and analysis | `52bcb99`, `bd45128`, `629f459` |
| SCRUM-103 | T01–T16 rerun, repeated stress, week closeout | `feat/SCRUM-103: Close week 5 regression rerun` (this report's commit; see `git log` for hash) |
| SCRUM-106 | Week 6 benchmark comparison | See `docs/week6_handoff_files/Scrum106_handoff.md` and SCRUM-106 commits |
| SCRUM-107 | Documentation integration and release preparation | See `docs/week6_handoff_files/Scrum107_handoff.md` and SCRUM-107 commits |

Use the repository commit history as the authoritative full hash and task-to-commit record.

## 4. Code Review and Test Assessment

- Kernel behavior passed the rerun scope for T01–T08, T10–T16; T09 is partial.
- T12 demonstrates successful workload completion and cleanup, while measured overshoot confirms the quota is not a hard upper bound. No code-level cause is inferred from these measurements alone.
- Repeated stress evidence shows no panic across the specified sequence in this boot; it does not establish behavior for every possible workload or schedule.
- T16 reports `ALL TESTS PASSED`.
- T09 physical OOM remains unverified. Continue to distinguish missing evidence from a failure.

## 5. Next Steps

- Add direct allocator-failure instrumentation or an equivalent isolated test to close T09 physical OOM evidence.
- Keep CPU quota documented as soft and preserve the new 3,002,520-unit overshoot observation in follow-up analysis.
- Review and merge the integration branch after review.
- Verify release tags `week3-final` (`0718ae5`), `week4-final` (`cded322`), and `week5-integrated` against the intended commits and confirm their remote refs.
- Update external Jira status with the commit hashes and evidence links when Jira access is available.

## Evidence

- Matrix: [`integration_test_matrix.md`](../integration_test_matrix.md)
- Detailed rerun: [`Scrum103_handoff.md`](Scrum103_handoff.md)
- Repeated stress: `SCRUM-103_same_boot_repeats.log`
- T12: `SCRUM-103_T12_cpu_overshoot.log`, `SCRUM-103_T12_runner.log`
- T16: `SCRUM-103_T16_usertests.log`
