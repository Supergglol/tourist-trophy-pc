"""Inspect live STRB button states in PAL RAM snapshots without running a race."""
import argparse
from pathlib import Path
import re
import struct


RAM = 32 * 1024 * 1024
BASELINE = {
    "skin-ram.bin": (2, 8, 26, 0),
    "novice5-local.bin": (2, 8, 32, 0),
    "novice6-local.bin": (2, 8, 32, 0),
}


def inspect(path, verbose):
    with path.open("rb") as stream:
        if stream.seek(0, 2) not in (RAM, RAM + 17096):
            raise ValueError(f"{path}: unexpected RAM image size")
        stream.seek(-RAM, 2)
        ram = stream.read(RAM)

    def word(address):
        return struct.unpack_from("<I", ram, address)[0]

    def table(base, offset, stride):
        start, count = struct.unpack_from("<II", ram, base + offset)
        if count and (not start or start % 4 or start + count * stride > RAM):
            raise ValueError(f"{path}: invalid table at {base + offset:#x}")
        return range(start, start + count * stride, stride)

    resources = buttons = states = with_actions = 0
    for match in re.finditer(b"STRB", ram):
        base = match.start()
        if base % 4 or base + 16 > RAM or word(base + 12) != base:
            continue
        resources += 1
        frames = table(base, 0x30, 36)
        for button in table(base, 0xA0, 20):
            buttons += 1
            for slot, index in enumerate(struct.unpack_from("<4h", ram, button)):
                if index == -1:
                    continue
                if not 0 <= index < len(frames) or not word(frames[index] + 4):
                    raise ValueError(f"{path}: invalid frame {index} at {button:#x}/{slot}")
                states += 1
                actions = word(frames[index] + 12)
                with_actions += int(bool(actions))
                if verbose or actions:
                    print(f"{path.name} STRB={base:#x} button={button:#x} slot={slot} "
                          f"index={index} descriptor={frames[index]:#x} actions={actions}")
    return resources, buttons, states, with_actions


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("captures", nargs="*", type=Path, help="Defaults to three PAL snapshots")
    parser.add_argument("--verbose", action="store_true", help="List all populated states")
    args = parser.parse_args()
    totals = [0] * 4
    for path in args.captures or [Path("build") / name for name in BASELINE]:
        try:
            result = inspect(path, args.verbose)
        except (OSError, ValueError, struct.error) as error:
            parser.error(str(error))
        print(f"{path.name}: STRB={result[0]} buttons={result[1]} states={result[2]} "
              f"states_with_actions={result[3]}")
        if not args.captures and result != BASELINE[path.name]:
            parser.error(f"{path}: snapshot differs from baseline {BASELINE[path.name]}")
        totals = [a + b for a, b in zip(totals, result)]
    print(f"Total STRB={totals[0]} buttons={totals[1]} states={totals[2]} "
          f"states_with_actions={totals[3]}")


if __name__ == "__main__":
    main()
