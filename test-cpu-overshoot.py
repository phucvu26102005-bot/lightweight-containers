"""Run the SCRUM-99 matrix against a CPU_OVERSHOOT_TRACE=1 build."""

import itertools
import os
from pathlib import Path
import re
import selectors
import subprocess
import shutil
import tempfile
import time

PERIOD = 20
DURATION = 222
REPEATS = 5
UNITS_PER_TICK = 1_000_000
EVIDENCE = Path("docs/week5_handoff_files/T12_cpu_overshoot.txt")
QEMU = [
    "qemu-system-riscv64", "-machine", "virt", "-bios", "none",
    "-kernel", "kernel/kernel", "-m", "128M", "-smp", "3", "-nographic",
    "-global", "virtio-mmio.force-legacy=false",
    "-device", "virtio-blk-device,drive=x0,bus=virtio-mmio-bus.0",
]


def run_guest(quota, workers, log):
    with tempfile.TemporaryDirectory(prefix="cpu-overshoot-") as directory:
        image = Path(directory) / "fs.img"
        shutil.copyfile("fs.img", image)
        options = QEMU + ["-drive", f"file={image},if=none,format=raw,id=x0"]
        return run_qemu(options, quota, workers, log)


def run_qemu(options, quota, workers, log):
    command = f"cpuovershoot {quota} {workers}"
    log.write(f"\n$ {' '.join(options)}\nGuest command: {command}\n")
    data = bytearray()
    sent = False
    deadline = time.monotonic() + 210
    with subprocess.Popen(
        options, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    ) as qemu, selectors.DefaultSelector() as selector:
        selector.register(qemu.stdout, selectors.EVENT_READ)
        try:
            while time.monotonic() < deadline:
                if not selector.select(max(0, deadline - time.monotonic())):
                    break
                chunk = os.read(qemu.stdout.fileno(), 8192)
                if not chunk:
                    raise RuntimeError(f"QEMU exited while running {command}")
                data.extend(chunk)
                log.write(chunk.decode(errors="replace").replace("\r", ""))
                if not sent and b"$ " in data:
                    qemu.stdin.write((command + "\n").encode())
                    qemu.stdin.flush()
                    sent = True
                if b"panic:" in data:
                    raise RuntimeError(f"kernel panic while running {command}")
                if re.search(rb"CPU_DONE failures=\d+\r?\n", data):
                    return data.decode(errors="replace").replace("\r", "")
            raise RuntimeError(f"QEMU timed out while running {command}")
        finally:
            if qemu.poll() is None:
                qemu.terminate()
                try:
                    qemu.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    qemu.kill()
                    qemu.wait()


def verify(quota, workers, output, log):
    config = f"CPU_CONFIG quota={quota} period={PERIOD} workers={workers} duration={DURATION}"
    host = re.search(r"CPU_HOST ticks=(\d+) iterations=(\d+) status=PASS", output)
    trials = re.split(r"CPU_TRIAL number=(\d+)\n", output)
    if (config not in output or not host or int(host[1]) < DURATION
            or int(host[2]) == 0 or len(trials) != 1 + 2 * REPEATS
            or "CPU_DONE failures=0\n" not in output):
        raise ValueError("missing configuration, successful host baseline, or complete trials")

    peaks, ratios, totals = [], [], []
    for expected, (number, trial) in enumerate(zip(trials[1::2], trials[2::2]), 1):
        periods = re.findall(r"CPU_PERIOD index=(\d+) runtime=(\d+)\n", trial)
        trace = re.search(r"CPU_TRACE quota=(\d+) periods=(\d+) tail=(\d+)\n", trial)
        result = re.search(
            r"CPU_RESULT ticks=(\d+) iterations=(\d+) ratio_bp=(\d+) status=PASS\n", trial
        )
        if (int(number) != expected or not trace or int(trace[1]) != quota
                or int(trace[2]) != len(periods) or len(periods) < 11
                or [int(index) for index, _ in periods] != list(range(len(periods)))
                or not result or int(result[1]) < DURATION or int(result[2]) == 0
                or int(result[3]) != int(result[2]) * 10000 // int(host[2])):
            raise ValueError(f"invalid trace or workload result for trial {expected}")

        usage = [int(runtime) for _, runtime in periods]
        total = sum(usage) + int(trace[3])
        excess = [max(0, runtime - quota * UNITS_PER_TICK) for runtime in usage]
        tail_excess = max(0, int(trace[3]) - quota * UNITS_PER_TICK)
        peak = max(*excess, tail_excess)
        ratio = int(result[3]) / 100
        peaks.append(peak)
        ratios.append(ratio)
        totals.append(total)
        log.write(f"Trial {expected} PASS: runtime={total} peak={peak} ratio={ratio:.2f}%\n")
        log.write(f"  Overshoot by period (index 0 onward): {' '.join(map(str, excess))}; "
                  f"final partial period: {tail_excess}\n")
    return min(totals), max(totals), min(ratios), max(ratios), max(peaks)


def main():
    EVIDENCE.parent.mkdir(parents=True, exist_ok=True)
    failures = 0
    rows = []
    with EVIDENCE.open("w", buffering=1) as log:
        log.write(
            "SCRUM-99 / 2.1 / CPU quota overshoot / 3 harts\n"
            "Build: make -B -j8 CPUS=3 CPU_OVERSHOOT_TRACE=1 kernel/kernel fs.img\n"
            "Test: python3 test-cpu-overshoot.py\n"
            + subprocess.check_output([QEMU[0], "--version"], text=True).splitlines()[0]
            + "\n\n"
            "Each configuration uses a fresh boot, one separate host baseline with\n"
            "the same worker count, then five container trials. Workers share a\n"
            "222-uptime-tick deadline. Runtime includes all charged container tasks.\n"
            "1 CPU tick = 1,000,000 RISC-V time-counter units. Per-period result is\n"
            "the final charged runtime before reset, which is the counter maximum.\n"
            "Period 0 includes startup; tail is the final partial period. Runtime\n"
            "totals and peak overshoot include both. Accounting clips a slice at\n"
            "reset, so charged runtime can omit actual CPU time across boundaries.\n"
            "PASS means valid measurement and successful worker cleanup. Positive\n"
            "overshoot is reported independently because the configured quota is soft.\n"
            "To restore an uninstrumented build: make -B -j8 CPUS=3 kernel/kernel fs.img\n"
        )
        for quota, workers in itertools.product((2, 5, 10), (1, 2, 3)):
            label = f"{quota}/{PERIOD} workers={workers}"
            print(f"Running {label}", flush=True)
            try:
                output = run_guest(quota, workers, log)
                lower, upper, min_ratio, max_ratio, peak = verify(quota, workers, output, log)
                row = (f"{label}  5/5 PASS  runtime={lower}..{upper}  "
                       f"ratio={min_ratio:.2f}..{max_ratio:.2f}%  peak={peak}")
            except (RuntimeError, ValueError) as error:
                failures += 1
                row = f"{label}  FAIL  {error}"
            rows.append(row)
            log.write(row + "\n")
            print(row, flush=True)
        log.write("\nMatrix summary (runtime and peak in time-counter units)\n")
        log.write("\n".join(rows) + "\n")
        log.write(f"Configurations verified: {len(rows) - failures}/{len(rows)}\n")
    return bool(failures)


if __name__ == "__main__":
    raise SystemExit(main())
