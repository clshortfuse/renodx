"""Extract intact SM3 shaders from local IW4 v276 FastFiles into a warm-up pack."""

import argparse
import ctypes
import hashlib
import json
from pathlib import Path
import re
import struct
import tempfile
import zlib


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("zone_directory", type=Path)
    args = parser.parse_args()
    zones = sorted(args.zone_directory.rglob("*.ff"))
    if not zones:
        parser.error("no .ff archives found")

    compiler = ctypes.WinDLL("d3dcompiler_47.dll")
    compiler.D3DDisassemble.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint,
                                      ctypes.c_char_p, ctypes.POINTER(ctypes.c_void_p)]
    compiler.D3DDisassemble.restype = ctypes.c_long
    release_type = ctypes.WINFUNCTYPE(ctypes.c_ulong, ctypes.c_void_p)
    shaders = {}
    report = []
    failures = []
    skipped_multiplayer = []
    for zone in zones:
        try:
            raw = zone.read_bytes()
            if raw[:8] == b"IWff0100" and (zone.name.startswith("mp_") or zone.name.endswith("_mp.ff")):
                skipped_multiplayer.append(str(zone.relative_to(args.zone_directory)))
                continue
            if raw[:8] != b"IWffu100" or struct.unpack_from("<I", raw, 8)[0] != 276:
                raise ValueError("unsupported FastFile header/version")
            decoder = zlib.decompressobj()
            data = decoder.decompress(raw[21:], 1024 * 1024 * 1024 + 1)
            if len(data) > 1024 * 1024 * 1024 or not decoder.eof:
                raise ValueError("incomplete or oversized FastFile stream")
            accepted = rejected = duplicate = 0
            for match in re.finditer(rb"\x00\x03[\xfe\xff]\xff", data):
                start = match.start()
                offset = start + 4
                end = min(len(data), start + 1024 * 1024)
                while offset + 4 <= end:
                    token = struct.unpack_from("<I", data, offset)[0]
                    opcode = token & 0xFFFF
                    if token == 0xFFFF:
                        offset += 4
                        break
                    if opcode == 0xFFFE:
                        count = (token >> 16) & 0x7FFF
                    elif opcode <= 96 and not token & 0x80000000:
                        count = (token >> 24) & 15
                    else:
                        break
                    offset += (count + 1) * 4
                else:
                    continue
                if offset > end or data[offset - 4:offset] != b"\xff\xff\x00\x00":
                    continue
                shader = data[start:offset]
                if shader in shaders:
                    duplicate += 1
                    continue
                blob = ctypes.c_void_p()
                result = compiler.D3DDisassemble(shader, len(shader), 0, None, ctypes.byref(blob))
                if blob.value:
                    vtable = ctypes.cast(blob, ctypes.POINTER(ctypes.POINTER(ctypes.c_void_p))).contents
                    release_type(vtable[2])(blob)
                if result < 0:
                    rejected += 1
                    continue
                shaders[shader] = str(zone.relative_to(args.zone_directory))
                accepted += 1
            report.append({"zone": str(zone.relative_to(args.zone_directory)),
                           "unique_added": accepted, "duplicates": duplicate,
                           "rejected_by_disassembler": rejected})
            print(f"{zone.name}: +{accepted}, duplicates {duplicate}, total {len(shaders)}", flush=True)
        except (OSError, ValueError, zlib.error, struct.error) as error:
            failures.append({"zone": str(zone), "error": str(error)})
            print(f"FAILED {zone.name}: {error}", flush=True)

    args.output.parent.mkdir(parents=True, exist_ok=True)
    manifest = {"zones_scanned": len(report), "zones_requested": len(zones),
                "scope": "Single-player and Spec Ops archives; signed multiplayer archives excluded",
                "skipped_multiplayer": skipped_multiplayer,
                "unique_shaders": len(shaders),
                "pixel_shaders": sum(shader[:4] == b"\x00\x03\xff\xff" for shader in shaders),
                "vertex_shaders": sum(shader[:4] == b"\x00\x03\xfe\xff" for shader in shaders),
                "validation": "Microsoft D3DDisassemble accepted every unique shader",
                "zones": report, "failures": failures}
    args.output.with_suffix(".manifest.json").write_text(json.dumps(manifest, indent=2))
    if failures or not shaders:
        parser.error("extraction incomplete; inspect the manifest. Existing pack was not replaced")
    pack_size = 12 + sum(4 + len(shader) for shader in shaders)
    if len(shaders) > 100000 or pack_size > 256 * 1024 * 1024:
        parser.error("pack exceeds runtime limits")
    with tempfile.NamedTemporaryFile(dir=args.output.parent, delete=False) as pack:
        temporary = Path(pack.name)
        try:
            pack.write(struct.pack("<4sII", b"RDXS", 1, len(shaders)))
            for shader in shaders:
                pack.write(struct.pack("<I", len(shader)))
                pack.write(shader)
            pack.close()
            temporary.replace(args.output)
        finally:
            pack.close()
            temporary.unlink(missing_ok=True)
    manifest["pack_sha256"] = hashlib.sha256(args.output.read_bytes()).hexdigest()
    manifest["pack_bytes"] = pack_size
    args.output.with_suffix(".manifest.json").write_text(json.dumps(manifest, indent=2))
    print(f"Packed {len(shaders)} validated shaders from {len(report)} archives into {args.output}")


if __name__ == "__main__":
    main()
