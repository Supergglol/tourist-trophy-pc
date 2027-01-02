"""Join the last complete PAL timing windows, without summing nested timers."""
import csv
import sys
from pathlib import Path


def latest(path, index):
    rows = {}
    for line in path.read_text(errors="replace").splitlines():
        parts = line.split()
        if len(parts) <= index or not parts[index].isdigit():
            continue
        key = int(parts[index])
        if rows and key <= next(reversed(rows)):
            rows.clear()
        rows[key] = parts
    return rows


def windows(root):
    timing = latest(root/"pal-timing.log", 3)
    scan = latest(root/"pal-scanout.log", 3)
    vif = latest(root/"pal-vif.log", 0)
    for end, row in timing.items():
        start = end - 50
        if start not in timing or end not in scan or start not in vif:
            continue
        if abs(int(scan[end][0])-int(row[0])) > 100:
            continue
        ms = (int(row[0])-int(timing[start][0]))/50
        steps = (int(row[5])-int(timing[start][5]))/50
        counters = dict(zip(scan[end][4::2],scan[end][5::2]))
        if counters.get("samples") != "50":
            continue
        yield dict(start=start, end=end, ms_flip=ms, steps_flip=steps,
                   vif_inclusive_ms=int(vif[start][-1])/50,
                   upload_ms=int(vif[start][-2])/50, **counters)


if __name__ == "__main__":
    data = list(windows(Path(sys.argv[1])))
    if not data:
        raise SystemExit("No aligned windows")
    with Path(sys.argv[2]).open("x", newline="") as out:
        writer = csv.DictWriter(out, fieldnames=data[0].keys())
        writer.writeheader()
        writer.writerows(data)
