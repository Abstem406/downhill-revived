#!/usr/bin/env python3
"""Dump a Downhill Domination (USA) disc image to a folder the port can play from.

The port reads the disc through the CDVD HLE layer, which only needs:
  * the primary volume descriptor and the directory extents (ISO 9660 metadata), and
  * each file's bytes at its recorded LBA.

This tool writes:
  <out>/disc.map        one line per extent: lsn <TAB> bytes <TAB> relative path
  <out>/meta/*.bin      the raw metadata extents (PVD + every directory)
  <out>/<files...>      every file of the image, under its ISO path

The map lets `read_sectors()` answer sector reads from ordinary files instead of an
image, so the game runs with DHD_DISC_DIR set and no .iso.

Usage: dump_disc.py IMAGE OUT_DIR [--skip PATTERN ...]
       --skip drops files whose ISO path matches a glob (e.g. 'MOV/*', 'SND/*').
       Dropped extents still appear in the map, zero-filled, so LBAs stay valid.
"""
from __future__ import annotations

import argparse
import fnmatch
import hashlib
import struct
import sys
from pathlib import Path

SECTOR = 2048
PVD_LSN = 16


class Image:
    def __init__(self, path: Path):
        self.f = open(path, "rb")
        self.size = path.stat().st_size

    def sectors(self, lsn: int, count: int = 1) -> bytes:
        self.f.seek(lsn * SECTOR)
        return self.f.read(count * SECTOR)

    def sector_count(self, size: int) -> int:
        return (size + SECTOR - 1) // SECTOR


def le32(b: bytes, off: int) -> int:
    return struct.unpack_from("<I", b, off)[0]


def records(img: Image, lsn: int, size: int):
    """Yield (name, lba, size, flags) for one directory extent."""
    data = img.sectors(lsn, img.sector_count(size))
    off = 0
    while off < len(data):
        if data[off] == 0:  # padding: directory records never straddle a sector
            off = ((off // SECTOR) + 1) * SECTOR
            continue
        ln = data[off]
        r = data[off:off + ln]
        namelen = r[32]
        raw = r[33:33 + namelen]
        lba = le32(r, 2)
        fsize = le32(r, 10)
        flags = r[25]
        off += ln
        if namelen == 1 and raw[0] in (0x00, 0x01):
            continue
        name = raw.decode("ascii", "replace")
        if name in (".", ".."):
            continue
        if ";" in name:
            name = name.split(";", 1)[0]
        if name.endswith("."):
            name = name[:-1]
        yield name, lba, fsize, flags


def walk(img: Image, lsn: int, size: int, prefix: str, out: list, dirs: list, seen: set):
    key = (lsn, size)
    if key in seen:
        return
    seen.add(key)
    dirs.append((lsn, size))
    for name, lba, fsize, flags in records(img, lsn, size):
        path = f"{prefix}{name}"
        if flags & 2:
            walk(img, lba, fsize, path + "/", out, dirs, seen)
        else:
            out.append((path, lba, fsize))


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("image", type=Path)
    ap.add_argument("out", type=Path)
    ap.add_argument("--skip", action="append", default=[], metavar="GLOB")
    args = ap.parse_args()

    img = Image(args.image)
    pvd = img.sectors(PVD_LSN)
    if pvd[0] != 1 or pvd[1:6] != b"CD001":
        sys.exit("not an ISO 9660 image")
    root_lsn, root_size = le32(pvd, 156 + 2), le32(pvd, 156 + 10)

    files: list[tuple[str, int, int]] = []
    dirs: list[tuple[int, int]] = []
    walk(img, root_lsn, root_size, "", files, dirs, set())

    skipped = [p for p, _, _ in files if any(fnmatch.fnmatch(p, g) for g in args.skip)]
    args.out.mkdir(parents=True, exist_ok=True)
    meta = args.out / "meta"
    meta.mkdir(exist_ok=True)

    # Metadata extents: the volume descriptor set and every directory.
    extents: list[tuple[int, int, str]] = [(PVD_LSN, SECTOR, "meta/pvd.bin")]
    (meta / "pvd.bin").write_bytes(img.sectors(PVD_LSN))
    for lsn, size in sorted(set(dirs)):
        name = f"meta/dir_{lsn:08x}.bin"
        (args.out / name).write_bytes(img.sectors(lsn, img.sector_count(size)))
        extents.append((lsn, size, name))

    def write_entry(path: str, lba: int, size: int) -> bytes:
        dest = args.out / path
        dest.parent.mkdir(parents=True, exist_ok=True)
        digest = hashlib.sha256()
        with open(dest, "wb") as out:
            left = size
            img.f.seek(lba * SECTOR)
            while left:
                chunk = img.f.read(min(1 << 20, left))
                if not chunk:
                    break
                out.write(chunk)
                digest.update(chunk)
                left -= len(chunk)
        extents.append((lba, size, path))
        return digest.digest()

    def hash_entry(lba: int, size: int) -> bytes:
        digest = hashlib.sha256()
        left = size
        img.f.seek(lba * SECTOR)
        while left:
            chunk = img.f.read(min(1 << 20, left))
            if not chunk:
                break
            digest.update(chunk)
            left -= len(chunk)
        return digest.digest()

    total = 0
    digests: dict[str, bytes] = {}
    for i, (path, lba, size) in enumerate(sorted(files, key=lambda e: e[1]), 1):
        if path in skipped:
            digests[path] = hash_entry(lba, size)
            continue
        digests[path] = write_entry(path, lba, size)
        total += size
        if i % 200 == 0:
            print(f"  {i}/{len(files)} files, {total/1e9:.2f} GB", flush=True)

    # The game files hash the port and the online server use (port/render/disc/src/lib.rs):
    # SHA-256 over each file's record, records sorted, concatenated.
    records = []
    for path, lba, size in files:
        records.append(path.encode("utf-8") + b"\0" + struct.pack("<Q", size) + digests[path])
    records.sort()
    files_sha = hashlib.sha256(b"".join(records)).hexdigest()
    (args.out / "files.sha256").write_text(files_sha + "\n")
    print(f"files.sha256: {files_sha}")

    extents.sort()
    with open(args.out / "disc.map", "w", newline="\n") as f:
        for lsn, size, path in extents:
            f.write(f"{lsn}\t{size}\t{path}\n")

    print(f"files: {len(files) - len(skipped)} written, {len(skipped)} skipped")
    print(f"bytes: {total/1e9:.2f} GB")
    print(f"map:   {args.out / 'disc.map'} ({len(extents)} extents)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
