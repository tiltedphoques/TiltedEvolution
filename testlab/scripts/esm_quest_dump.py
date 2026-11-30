"""Read-only research helper: dump the alias table of a QUST record from a local Skyrim ESM.
Usage: python esm_quest_dump.py <Skyrim.esm> <formid hex, load-order index 00>
Prints alias id, name, flags and whether the alias CREATES a reference (ALCO) - i.e. each client that starts the quest
creates its own dynamic actor. Never redistribute extracted proprietary data."""
import struct, sys, zlib


def subrecords(data):
    pos = 0
    while pos + 6 <= len(data):
        t = data[pos:pos + 4]; (n,) = struct.unpack_from("<H", data, pos + 4); pos += 6
        if t == b"XXXX":
            (n,) = struct.unpack_from("<I", data, pos); pos += 4
            t = data[pos:pos + 4]; pos += 6
        yield t, data[pos:pos + n]; pos += n


def walk(buf, pos, end, want):
    while pos + 24 <= end:
        t = buf[pos:pos + 4]; (size,) = struct.unpack_from("<I", buf, pos + 4)
        if t == b"GRUP":
            yield from walk(buf, pos + 24, pos + size, want)
            pos += size
            continue
        flags, fid = struct.unpack_from("<II", buf, pos + 8)
        if t == b"QUST" and fid == want:
            body = buf[pos + 24:pos + 24 + size]
            if flags & 0x40000:
                body = zlib.decompress(body[4:])
            yield body
        pos += 24 + size


def main():
    buf = open(sys.argv[1], "rb").read(); want = int(sys.argv[2], 16)
    for body in walk(buf, 0, len(buf), want):
        alias = None
        for t, d in subrecords(body):
            if t == b"EDID": print("EDID", d.rstrip(b"\0").decode("latin1"))
            elif t == b"ALST":
                alias = {"id": struct.unpack("<I", d[:4])[0], "name": "?", "flags": 0, "create": False, "kind": "ref"}
                print("")
            elif t == b"ALLS":
                alias = {"id": struct.unpack("<I", d[:4])[0], "name": "?", "flags": 0, "create": False, "kind": "location"}
            elif t == b"ALID" and alias is not None:
                alias["name"] = d.rstrip(b"\0").decode("latin1"); print(f"ALIAS {alias['id']:>3} {alias['name']}", end="")
            elif t == b"FNAM" and alias is not None and len(d) == 4:
                alias["flags"] = struct.unpack("<I", d)[0]; print(f" flags=0x{alias['flags']:x}", end="")
            elif t == b"ALCO" and alias is not None:
                print(f" CREATE-REFERENCE-TO-OBJECT {struct.unpack('<I', d[:4])[0]:08X}", end="")
            elif t == b"ALFE" and alias is not None:
                print(f" fill-event {d[:4]!r}", end="")
            elif t == b"ALFR" and alias is not None:
                print(f" forced-ref {struct.unpack('<I', d[:4])[0]:08X}", end="")
            elif t == b"ALUA" and alias is not None:
                print(f" unique-actor {struct.unpack('<I', d[:4])[0]:08X}", end="")
            elif t == b"ALCA" and alias is not None:
                print(f" create-at {d.hex()}", end="")
    print()


main()
