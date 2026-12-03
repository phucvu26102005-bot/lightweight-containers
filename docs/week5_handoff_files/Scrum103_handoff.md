# SCRUM-103 — Week 5 Regression Rerun and Closeout

## Status

**PARTIAL — all T01–T16 reruns are complete, with T09 explicitly PARTIAL.** T12's nine configurations passed validation at five trials each, while the soft quota exceeded the 3,000,000-unit reference once (peak 3,002,520 for quota 2/20 with 3 workers). T16 completed with `ALL TESTS PASSED`. The repeated stress sequence ran in one boot without panic and ended with `HOST_OK_AFTER_REPEATS`. T09 remains PARTIAL because physical OOM evidence is still inconclusive.

## Test target and setup

- Kernel commit: `bbf45f0fafda30835a989f450ec03046fee5d466` (`feat/SCRUM-107: Rename integration branch`).
- QEMU: `virt`, 128 MiB, 3 harts, legacy virtio disabled.
- Each short T-case ran from a fresh copy of the same clean filesystem image, SHA-256 `864a8ca8fe916fb6c9e10cbcbeb5f3876892366259fdf47ba535cd19ed167941`.
- A stale prepopulated filesystem caused an initial combined attempt to fail fixture assumptions. Those logs are preserved under `SCRUM-103_combined_boot_attempt_invalid/` and excluded from results. The clean image was rebuilt, then the cases were rerun individually.

## Rerun status

| Test | Result | Evidence |
|---|---|---|
| T01–T08 | PASS | `SCRUM-103_T01.log` … `SCRUM-103_T08.log`; host markers and zero-failure summaries where applicable |
| T09 | PARTIAL | `SCRUM-103_T09.log`; quota and rollback checks pass; physical OOM remains INCONCLUSIVE |
| T10 | PASS | `SCRUM-103_T10.log` |
| T11 | PASS | `SCRUM-103_T11_cpu.log`, `SCRUM-103_T11_isolation.log` |
| T12 | PASS functional; soft-quota overshoot observed | 9/9 configurations × 5 trials PASS; maximum recorded overshoot is 3,002,520 units. See `SCRUM-103_T12_cpu_overshoot.log` and `SCRUM-103_T12_runner.log`. |
| T13–T15 | PASS | `SCRUM-103_T13.log` … `SCRUM-103_T15.log` |
| T16 | PASS | `SCRUM-103_T16_usertests.log`; ends with `ALL TESTS PASSED` |

## Repeated stress sequence

`forkbombtest`, `multi_ctest`, and `lifetest` each ran three consecutive times in one QEMU boot. All nine invocations completed with zero reported failures; each was followed by a `HOST_OK_REPEAT_*` marker, and the boot ended with `HOST_OK_AFTER_REPEATS`. Evidence: `SCRUM-103_same_boot_repeats.log`.

## Defects and limits

- The first combined attempt used an image containing leftover fixtures and is invalid for regression conclusions; it is retained only for diagnosis.
- T09 physical OOM has not been demonstrated with direct allocator failure evidence and remains PARTIAL/INCONCLUSIVE.
- T12 and T16 are pending fresh reruns. Do not count them as passed in the week 5 closeout until their logs are reviewed.

## Commit and release record

- Task commit: this handoff's commit, `feat/SCRUM-103: Close week 5 regression rerun` (see `git log` for its final hash).
- Required release tags: `week3-final` at `0718ae5`, `week4-final` at `cded322`, and `week5-integrated` at the final integrated commit.
- The task summary and hashes are in `Week5_Progress_Report.md` and the repository commit history.
