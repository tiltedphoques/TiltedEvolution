"""EVB-ENG-01: resolve Address Library IDs (versionlib-1-7-104-0.bin) to RVAs and read the prologue bytes from SkyrimSE.exe."""
import struct, sys, pathlib, re
GAME = pathlib.Path(r"F:/SteamLibrary/steamapps/common/Skyrim Special Edition")
def load_db(path):
    d = path.read_bytes(); o = 0
    def rd(fmt):
        nonlocal o
        v = struct.unpack_from("<" + fmt, d, o)[0]; o += struct.calcsize(fmt); return v
    fmt = rd("i"); ver = [rd("i") for _ in range(4)]
    if fmt >= 5: o += 64; psz = rd("i"); rd("i"); cnt = rd("i")  # format 5: fixed 64-byte module name, then psz, reserved, count
    else: tl = rd("i"); o += tl; psz = rd("i"); cnt = rd("i")
    if fmt >= 5:  # format 5: flat u32 RVA table indexed by ID (verified: (size-0x60)/4 == count)
        arr = struct.unpack_from("<%dI" % cnt, d, o)
        return fmt, ver, {i: v for i, v in enumerate(arr) if v}
    out = {}; pid = 0; poff = 0
    for _ in range(cnt):
        t = rd("B"); lo, hi = t & 15, t >> 4
        if lo == 0: i = rd("Q")
        elif lo == 1: i = pid + 1
        elif lo == 2: i = pid + rd("B")
        elif lo == 3: i = pid - rd("B")
        elif lo == 4: i = pid + rd("H")
        elif lo == 5: i = pid - rd("H")
        elif lo == 6: i = rd("H")
        else: i = rd("I")
        tp = poff // psz if hi & 8 else poff
        k = hi & 7
        if k == 0: off = rd("Q")
        elif k == 1: off = tp + 1
        elif k == 2: off = tp + rd("B")
        elif k == 3: off = tp - rd("B")
        elif k == 4: off = tp + rd("H")
        elif k == 5: off = tp - rd("H")
        elif k == 6: off = rd("H")
        else: off = rd("I")
        if hi & 8: off *= psz
        out[i] = off; pid = i; poff = off
    return fmt, ver, out
def pe_sections(b):
    pe = struct.unpack_from("<I", b, 0x3C)[0]
    ns = struct.unpack_from("<H", b, pe + 6)[0]; osz = struct.unpack_from("<H", b, pe + 20)[0]
    s = pe + 24 + osz; secs = []
    for n in range(ns):
        vs, va, raw_sz, raw = struct.unpack_from("<IIII", b, s + 40 * n + 8)
        name = b[s + 40 * n:s + 40 * n + 8].rstrip(b"\0").decode()
        secs.append((name, va, vs, raw_sz, raw))
    return secs
if __name__ == "__main__":
    fmt, ver, db = load_db(GAME / "Data/SKSE/Plugins/versionlib-1-7-104-0.bin")
    print("format", fmt, "version", ver, "entries", len(db))
    exe = (GAME / "SkyrimSE.exe").read_bytes(); secs = pe_sections(exe)
    def bytes_at(rva, n=16):
        for name, va, vs, rs, raw in secs:
            if va <= rva < va + max(vs, rs):
                return name, exe[raw + rva - va: raw + rva - va + n].hex(" ")
        return "?", ""
    for i in [int(x) for x in sys.argv[1:]]:
        print(i, hex(db.get(i, -1)) if i in db else "MISSING", *(bytes_at(db[i]) if i in db else ()))
