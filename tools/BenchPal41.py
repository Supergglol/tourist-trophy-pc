"""ABBA for Windows frame_replay. Times exclude BMP writes, process metrics include them.

python tools/BenchPal41.py A.exe B.exe build/new-run build/contra-baseline.bin --samples 12
Each ABBA leg starts a new process. Legacy rc=2 stops after one iteration,
so those captures are reported separately as fresh-process samples.
Exit 1 for changed output or invalid data, 2 for stable reference mismatches.
"""
import argparse
import csv
import ctypes as ct
import hashlib
import math
import os
from pathlib import Path
import re
import statistics as stats
import subprocess
import time


class Memory(ct.Structure):
    _fields_ = [("size", ct.c_uint32), ("faults", ct.c_uint32),
                ("peak", ct.c_size_t), ("other", ct.c_size_t * 7)]


def ticks(function, count, *args):
    values = [ct.c_uint64() for _ in range(count)]
    if not function(*args, *(ct.byref(v) for v in values)):
        raise ct.WinError()
    return [v.value for v in values]


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def execute(exe, capture, target, repeats, env):
    kernel = ct.windll.kernel32
    before = ticks(kernel.GetSystemTimes, 3)
    start = time.perf_counter()
    with target.with_suffix(".log").open("xb") as log, subprocess.Popen(
            [exe, capture, target, str(repeats)], env=env,
            stdout=log, stderr=subprocess.STDOUT) as proc:
        handle = ct.c_void_p(int(proc._handle))
        mem = Memory(ct.sizeof(Memory))
        peak = 0
        while True:
            if ct.windll.psapi.GetProcessMemoryInfo(handle, ct.byref(mem), mem.size):
                peak = max(peak, mem.peak)
            if proc.poll() is not None:
                break
            try:
                proc.wait(timeout=0.02)
            except subprocess.TimeoutExpired:
                if time.perf_counter() - start > 120:
                    proc.kill()
                    raise TimeoutError(target)
        wall = (time.perf_counter() - start) * 1000
        after = ticks(kernel.GetSystemTimes, 3)
        cpu = sum(ticks(kernel.GetProcessTimes, 4, handle)[2:])
    idle, system, user = (a - b for a, b in zip(after, before))
    total = system + user
    external = round(100 * (total - idle - cpu) / total, 2) if total else ""
    rows = []
    for line in target.with_suffix(".log").read_text(errors="replace").splitlines():
        if "replay_ms " in line:
            row = dict(re.findall(r"\b([a-z][a-z0-9_]*)\s+(\S+)", line))
            row["ms"] = float(row["replay_ms"]) + float(row["hd_post_ms"])
            if not math.isfinite(row["ms"]) or row["ms"] <= 0 or int(row["gpu_failures"]):
                raise ValueError(f"Invalid replay in {target}")
            rows.append(row)
    rc = proc.returncode
    if rc not in (0, 2) or not rows or len(rows) > repeats or (rc == 0 and len(rows) != repeats):
        raise ValueError(f"{target} rc={rc} lines={len(rows)} expected={repeats}")
    if (rc == 0) != all(r["rgb_equal"] + r["vram_equal"] == "11" for r in rows):
        raise ValueError(f"Inconsistent reference status in {target}")
    return rows, dict(rc=rc, wall_ms=round(wall, 3), cpu_ms=cpu / 10000,
                      peak_MiB=round(peak / 2**20, 2) if peak else "",
                      external_cpu_pct_est=external, field_sha256=sha(target),
                      hd_sha256=sha(Path(str(target)+".1080.bmp")))


def distribution(values):
    s = sorted(values)
    return dict(n=len(s), min_ms=s[0], median_ms=stats.median(s),
                p95_ms=s[math.ceil(.95 * len(s))-1], p99_ms=s[math.ceil(.99 * len(s))-1],
                max_ms=s[-1], sd_ms=stats.pstdev(s))


def write(path, rows):
    with path.open("x", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(dict.fromkeys(k for r in rows for k in r)))
        writer.writeheader()
        writer.writerows(rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("before", "after", "output"):
        parser.add_argument(name, type=Path)
    parser.add_argument("captures", nargs="+", type=Path)
    parser.add_argument("--samples", type=int, default=12, help="timed iterations per leg")
    parser.add_argument("--warmup", type=int, default=1)
    parser.add_argument("--env-a", action="append", default=[], metavar="TT_NAME=VALUE")
    parser.add_argument("--env-b", action="append", default=[], metavar="TT_NAME=VALUE")
    args = parser.parse_args()
    n = args.samples + args.warmup
    if min(args.samples, args.warmup) < 1 or n > 1000:
        parser.error("Use positive counts totalling at most 1000")
    captures = []
    for item in args.captures:
        for path in sorted(item.glob("*.bin")) if item.is_dir() else [item]:
            with path.open("rb") as src:
                if src.read(4) == b"TFR1":
                    captures.append(path)
                elif not item.is_dir():
                    parser.error(f"Not TFR1: {path}")
    if not captures:
        parser.error("No captures")
    envs = {}
    for label, overrides in (("A", args.env_a), ("B", args.env_b)):
        env = {k:v for k,v in os.environ.items() if not k.startswith("TT_")}
        for override in overrides:
            if not re.fullmatch("TT_[A-Z0-9_]+=.*", override):
                parser.error(override)
            key, value = override.split("=", 1)
            env[key] = value
        env["TT_REPLAY_HD"] = "1"
        envs[label] = env
    args.output.mkdir(parents=True, exist_ok=False)
    (args.output/"settings.txt").write_text(
        f"{args}\nA {sha(args.before)}\nB {sha(args.after)}\n", encoding="utf-8")
    summary, runs, samples = [], [], []
    changed = history = False
    for index, capture in enumerate(captures):
        results, images = [], set()
        for leg, label in enumerate("ABBA"):
            exe = args.before if label == "A" else args.after
            count = 0
            while count < n:
                target = args.output/f"{index}-{leg}-{count}.bmp"
                rows, run = execute(exe.resolve(), capture, target, n-count, envs[label])
                meta = dict(capture=str(capture), leg=leg, build=label, file=target.name)
                runs.append(dict(**meta, **run))
                images.add((run["field_sha256"], run["hd_sha256"]))
                history |= run["rc"] == 2
                for row in rows:
                    results.append(dict(**meta, iteration=count, warmup=int(count < args.warmup), **row))
                    count += 1
        samples.extend(results)
        state = {tuple(r[k] for k in ("rgb_equal", "vram_equal", "flip", "packets",
                                      "triangles", "direct", "field")) for r in results}
        same = len(images) == len(state) == 1
        hashes = []
        for key in ("rgb_hash", "vram_hash"):
            values = {r[key] for r in results if key in r}
            same &= len(values) <= 1
            if all(key in r for r in results):
                hashes.append(key)
        changed |= not same
        mode = "fresh" if len({r["file"] for r in results}) > 4 else "warm"
        data = [distribution([r["ms"] for r in results if r["build"] == label and not r["warmup"]])
                for label in "AB"]
        a, b = [d["median_ms"] for d in data]
        for label, d in zip("AB", data):
            # Keep the original metric. Compare packet time only when both
            # executables report it, leaving the legacy CSV schema usable.
            if all("packet_ms" in r for r in results):
                timed=[r for r in results if r["build"]==label and not r["warmup"]]
                for key in ("packet_ms","hd_post_ms"):
                    v=distribution([float(r[key]) for r in timed])
                    d.update({key[:-3]+"_"+k:val for k,val in v.items() if k!="n"})
            summary.append(dict(capture=str(capture), build=label, mode=mode, **d,
                                same_checked=same, hashes=" ".join(hashes),
                                rgb_vram=results[0]["rgb_equal"]+results[0]["vram_equal"],
                                speedup=a/b if same else ""))
        print(f"{capture.name} {mode} A={a:.3f} B={b:.3f} same_checked={same}", flush=True)
    for name, rows in (("summary", summary), ("runs", runs), ("samples", samples)):
        write(args.output/f"{name}.csv", rows)
    return 1 if changed else 2 if history else 0


if __name__ == "__main__":
    raise SystemExit(main())
