"""Compare two local frame_replay builds using captured GS packets only."""
import argparse
import csv
import hashlib
import os
from pathlib import Path
import re
import statistics
import subprocess


def replay(exe, capture, target, repeats, raw=False):
    env = {k: v for k, v in os.environ.items() if not k.startswith("TT_")}
    env["TT_REPLAY_HD"] = "1"
    if raw:
        env["TT_REPLAY_RAW"] = "1"
    result = subprocess.run([exe, capture, target, str(repeats)], env=env,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=120)
    target.with_suffix(".log").write_bytes(result.stdout)
    lines = result.stdout.decode(errors="replace").splitlines()
    states = [re.search(r"rgb_equal (\d) vram_equal (\d)", line) for line in lines]
    states = [m[1]+m[2] for m in states if m]
    times = [re.search(r"hd_post_ms (\S+).* replay_ms (\S+)", line) for line in lines]
    times = [float(m[1])+float(m[2]) for m in times if m]
    if result.returncode not in (0, 2) or not states or len(states) != len(times):
        return "error", (), []
    if result.returncode == 0 and (len(times) != repeats or set(states) != {"11"}):
        return "incomplete", (), []
    hashes = tuple(hashlib.sha256(p.read_bytes()).hexdigest()
                   for p in (target, Path(str(target)+".1080.bmp")))
    if raw:
        hashes += (hashlib.sha256(Path(str(target)+".raw").read_bytes()).hexdigest(),)
    return states[-1], hashes, times[1:] if result.returncode == 0 else []


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("before", "after", "captures", "output"):
        parser.add_argument(arg, type=Path)
    parser.add_argument("--warm", type=int, default=0, help="timed runs per series after warmup, ABBA")
    parser.add_argument("--raw", action="store_true", help="also compare RGB, VRAM, GS and VU memories")
    args = parser.parse_args()
    if not 0 <= args.warm < 1000:
        parser.error("--warm must be in 0..999")
    args.output.mkdir(parents=True, exist_ok=False)
    count = different = failed = 0
    with (args.output/"summary.csv").open("x", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["capture", "before_rgb_vram", "after_rgb_vram", "same_bmps_and_raw" if args.raw else "same_bmps",
                         "before_ms", "after_ms"])
        for path in sorted(args.captures.glob("*.bin")):
            with path.open("rb") as src:
                if src.read(4) != b"TFR1":
                    continue
            count += 1
            runs = [replay((args.before, args.after)[i], path,
                           args.output/f"{path.stem}-{n}.bmp", args.warm+1,args.raw)
                    for n, i in enumerate((0, 1, 1, 0) if args.warm else (0, 1))]
            same = bool(runs[0][1]) and all(r[:2] == runs[0][:2] for r in runs)
            different += not same
            failed += any(r[0] != "11" for r in runs)
            def median(i):
                samples = runs[i][2] + (runs[3-i][2] if args.warm else [])
                return round(statistics.median(samples), 3) if samples else ""
            writer.writerow([path.name, runs[0][0], runs[1][0], same, median(0), median(1)])
            stream.flush()
    print(f"captures={count} changed_or_invalid={different} reference_failures={failed}")
    return 1 if not count or different else 2 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
