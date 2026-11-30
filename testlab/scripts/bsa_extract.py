"""Minimal read-only BSA extractor (SSE v104/v105) for local research. Extracts files whose path matches a prefix/suffix.
Usage: python bsa_extract.py <archive.bsa> <out_dir> [--prefix scripts/] [--suffix .pex]
Never redistribute the extracted proprietary assets."""
import argparse, struct, sys, zlib
from pathlib import Path


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("archive"); ap.add_argument("out")
    ap.add_argument("--prefix", default=""); ap.add_argument("--suffix", default="")
    ap.add_argument("--list", action="store_true")
    a = ap.parse_args()
    data = Path(a.archive).read_bytes()
    magic, ver, foff, flags, fcount, nfiles, flen, nlen, ftypes = struct.unpack_from("<4sIIIIIIIH", data, 0)
    if magic != b"BSA\0" or ver not in (104, 105):
        sys.exit(f"unsupported archive {magic!r} v{ver}")
    rec = 24 if ver == 105 else 16
    folders = []
    pos = foff
    for _ in range(fcount):
        if ver == 105:
            h, cnt, _p, off = struct.unpack_from("<QIIQ", data, pos)
        else:
            h, cnt, off = struct.unpack_from("<QII", data, pos)
        folders.append((cnt, off)); pos += rec
    blocks = []
    pos = foff + rec * fcount
    for cnt, _ in folders:
        n = data[pos]; name = data[pos + 1:pos + n].decode("latin1"); pos += 1 + n
        files = []
        for _ in range(cnt):
            h, size, off = struct.unpack_from("<QII", data, pos); files.append((size, off)); pos += 16
        blocks.append((name, files))
    names = data[pos:pos + nlen].split(b"\0")
    comp_default = bool(flags & 4); embed = bool(flags & 0x100) and ver == 105
    idx = 0; written = 0; out = Path(a.out)
    for dname, files in blocks:
        for size, off in files:
            fname = names[idx].decode("latin1"); idx += 1
            rel = (dname + "/" + fname).replace("\\", "/").lower()
            if not rel.startswith(a.prefix.lower()) or not rel.endswith(a.suffix.lower()):
                continue
            if a.list:
                print(rel); continue
            compressed = comp_default ^ bool(size & 0x40000000)
            size &= 0x3FFFFFFF
            blob = data[off:off + size]
            if embed:
                n = blob[0]; blob = blob[1 + n:]
            if compressed:
                (orig,) = struct.unpack_from("<I", blob, 0); blob = blob[4:]
                if ver == 105:
                    import lz4.frame
                    blob = lz4.frame.decompress(blob)
                else:
                    blob = zlib.decompress(blob)
                assert len(blob) == orig, (rel, len(blob), orig)
            dest = out / rel
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(blob); written += 1
    print(f"extracted {written} file(s)")


main()
