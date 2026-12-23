import argparse
from pathlib import Path
import struct
import tempfile


def main():
    parser = argparse.ArgumentParser(description="Pack locally extracted BO1 D3D9 shaders for RenoDX.")
    parser.add_argument("output", type=Path, help="Path to renodx-dev/native-shaders.bin in the game folder")
    parser.add_argument("sources", type=Path, nargs="+", help="OpenAssetTools shader dump directories")
    args = parser.parse_args()

    shaders = {}
    for source in args.sources:
        if not source.is_dir():
            parser.error(f"not a shader dump directory: {source}")
        for path in sorted(source.rglob("*.cso")):
            data = path.read_bytes()
            if (
                len(data) < 8
                or len(data) > 1024 * 1024
                or len(data) % 4
                or data[:4] not in (b"\x00\x03\xfe\xff", b"\x00\x03\xff\xff")
                or data[-4:] != b"\xff\xff\x00\x00"
            ):
                parser.error(f"not a supported BO1 Shader Model 3 binary: {path}")
            shaders[data] = None

    if not shaders:
        parser.error("no .cso files found")

    args.output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=args.output.parent, delete=False) as pack:
        temporary_path = Path(pack.name)
        try:
            pack.write(struct.pack("<4sII", b"RDXS", 1, len(shaders)))
            for data in shaders:
                pack.write(struct.pack("<I", len(data)))
                pack.write(data)
            pack.close()
            temporary_path.replace(args.output)
        finally:
            pack.close()
            temporary_path.unlink(missing_ok=True)

    print(f"Packed {len(shaders)} unique shaders in {args.output}")


if __name__ == "__main__":
    main()
