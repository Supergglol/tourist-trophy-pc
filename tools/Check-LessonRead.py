"""Verify captured PAL lesson reads against the original local disc."""
import argparse
from pathlib import Path
import struct
import zlib

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("--iso", type=Path, default=root / "Tourist Trophy TRRS.iso")
parser.add_argument("--build", type=Path, default=root / "build")
args = parser.parse_args()

# PDISTR sector and byte counts recorded for uk/license/uklt10005 and 10006.
with args.iso.open("rb") as disc:
    for lesson, sector, length, expected in ((5, 373327, 1739, 7800), (6, 373328, 1389, 7480)):
        state = (args.build / f"novice{lesson}-local.bin").read_bytes()
        if state[:4] != b"TTN1" or len(state) != 33571528:
            raise SystemExit("Unsupported checkpoint layout")
        # TTN1 x64 State.lo[17] points to the resource in EE RAM.
        address = struct.unpack_from("<Q", state, 8 + 184 + 17 * 8)[0]
        if address + expected > 0x2000000:
            raise SystemExit(f"N{lesson}: invalid EE address")
        start = len(state) - 0x2000000 + address
        disc.seek(sector * 2048)
        raw = disc.read(length)
        decoder = zlib.decompressobj(-15)
        payload = decoder.decompress(raw[8:], expected + 1)
        if len(raw) != length or not decoder.eof or len(payload) != expected:
            raise SystemExit(f"N{lesson}: unexpected compressed record")
        if payload != state[start:start+expected]:
            raise SystemExit(f"N{lesson}: disc and EE memory differ")
        print(f"N{lesson}: {expected} bytes match at EE {address:08x}")
