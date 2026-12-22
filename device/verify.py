#!/usr/bin/env python3
"""Offline verification of a Rainspire system update and its matching image."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import zipfile

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "out" / "device"
FLASH = 16 * 1024 * 1024
START = 0x210000
LIMIT = FLASH - START
PROJECT = b"050e2977c9fe4e89acdc6bbb9d901156"
# All addresses below the application boundary belong to the product layout.
# A normal update may supply the table, but no image for any of those rows.
EXPECTED = [
    (b"otadata",   1, 0, 0x009000, 0x002000),
    (b"phy_init",  1, 1, 0x00B000, 0x001000),
    (b"sysmeta",   1, 2, 0x00C000, 0x014000),
    (b"vibe_mode", 0, 32, 0x020000, 0x1C0000),
    (b"coredump",  1, 3, 0x1E0000, 0x020000),
    (b"nvs",       1, 2, 0x200000, 0x010000),
    (b"main_app",  0, 16, START, LIMIT),
]


def check(valid, message):
    if not valid:
        raise ValueError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def partitions(data):
    check(len(data) == 4096, "partition table size")
    for i, expected in enumerate(EXPECTED):
        magic, kind, sub, start, size, name, flags = struct.unpack_from("<HBBII16sI", data, i * 32)
        check(magic == 0x50AA and flags == 0, "invalid partition header")
        check((name.rstrip(b"\0"), kind, sub, start, size) == expected, f"layout differs at {expected[0]}")
    end = len(EXPECTED) * 32
    check(data[end:end + 16] == b"\xeb\xeb" + b"\xff" * 14, "unexpected partition")
    check(hashlib.md5(data[:end]).digest() == data[end + 16:end + 32], "partition checksum")
    check(data[end + 32:] == b"\xff" * (4096 - end - 32), "unexpected trailing partition data")


def verify(bundle, binary, assets):
    check(352 <= binary.stat().st_size <= LIMIT, "image does not fit main_app")
    check(bundle.stat().st_size < FLASH, "unexpected update size")
    with zipfile.ZipFile(bundle) as archive:
        files = ["manifest.json", "ota_0.bin", "partition-table.bin"]
        check(sorted(archive.namelist()) == files, "expected only application and partition table")
        for file, bound in zip(files, [3072, LIMIT, 4096]):
            check(0 < archive.getinfo(file).file_size <= bound, f"{file} size")
        manifest = json.loads(archive.read(files[0]))
        app, table = archive.read(files[1]), archive.read(files[2])
    check(manifest["schema"] == "esp-iris-system-update/0.2", "system update schema")
    check(manifest["target"] == {"chip_id": 32, "flash_size": FLASH}, "ESP32-S31 target")
    check(manifest["minimum_recovery_version"] == "0.3.0", "recovery requirement changed")
    check(manifest["target_layout_sha256"] == sha(table), "target layout digest")
    check(len(manifest["components"]) == 2, "unexpected component count")
    for entry, kind, name, offset, data in zip(
        manifest["components"], ["partition_table", "application"], files[1:][::-1],
        [0x8000, START], [table, app]
    ):
        check((entry["kind"], entry["file"], entry["target_offset"]) == (kind, name, offset), "target mismatch")
        check((entry["size"], entry["sha256"]) == (len(data), sha(data)), f"{kind} digest")
    partitions(table)
    check(app == binary.read_bytes(), "standalone image differs from ota_0.bin")
    check(app[0] == 0xE9 and app[12:14] == b"\x20\0" and app[23] == 1, "image header")
    check(hashlib.sha256(app[:-32]).digest() == app[-32:], "ESP image checksum")
    check(app[32:36] == b"2T\xcd\xab" and app[80:112].rstrip(b"\0") == b"rainspire", "project name")
    check(app[48:80].rstrip(b"\0").decode() == manifest["release"], "release differs from image")
    check(app[288:352] == b"mosaico-proj-v1\0" + PROJECT + b"\0mosaico-id-end\0", "project identity")
    if assets:
        check(0 < assets.stat().st_size <= len(app) and assets.read_bytes() in app,
              "linked rain.bin missing or out of date")
    print(f"PASS  rainspire {manifest['release']}  ESP32-S31, 16 MiB, Recovery >= 0.3.0")
    print(f"main_app  {len(app):,} / {LIMIT:,} B  ({LIMIT - len(app):,} B free)")
    print(f"rainspire.bin     {sha(app)}")
    print(f"rainspire.irisfw  {sha(bundle.read_bytes())}  {bundle.stat().st_size:,} B")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--folder", type=Path, default=OUTPUT)
    parser.add_argument("--assets", type=Path, help="also check the exact linked resource pack")
    args = parser.parse_args()
    try:
        verify(args.folder / "rainspire.irisfw", args.folder / "rainspire.bin", args.assets)
    except (ValueError, KeyError, OSError, IndexError, TypeError, zipfile.BadZipFile) as error:
        parser.exit(1, f"FAIL  {error}\n")
