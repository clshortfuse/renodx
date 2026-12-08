import hashlib
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path


def check_pixels(data):
    if len(data) != 64:
        raise ValueError(f"expected four 2x2 RGBA captures, got {len(data)} bytes")
    for i, (name, expected) in enumerate([
        ("depth", "000000ff bcbcbcff ff00ffff 898989ff"),
        ("depth recapture", "000000ff ffffffff ff00ffff bcbcbcff"),
        ("direction", "ff8989ff 00e1e1ff ff00ffff 000000ff"),
        ("magnitude", "bcbcbcff bcbcbcff ff00ffff 000000ff"),
    ]):
        actual = data[16 * i:16 * (i + 1)]
        if actual != bytes.fromhex(expected):
            raise ValueError(f"{name}: expected {expected}, got {actual.hex(' ')}")


if __name__ == "__main__":
    host, addon, runtime = map(Path, sys.argv[1:])
    if hashlib.sha256(runtime.read_bytes()).hexdigest() != "0cee63f9c9f13f3ac909c5b4903f4dbb4b719a7ab3b4f13b0deaf83c814b94f7":
        sys.exit("Expected ReShade 6.8.0 x64 with add-on support")
    with tempfile.TemporaryDirectory(prefix="devkit-panel-") as tmp:
        root = Path(tmp)
        shutil.copy(host, root / "host.exe")
        shutil.copy(addon, root / "devkit-panel.addon64")
        shutil.copy(runtime, root / "dxgi.dll")
        result = subprocess.run([root / "host.exe"], cwd=root, timeout=60)
        log = (root / "ReShade.log").read_text(errors="replace")
        if result.returncode or 'Registered add-on "RenoDX DevKit"' not in log:
            sys.exit(f"Host exit {result.returncode}\n{log[-4096:]}")
        if error := (root / "done.txt").read_text():
            sys.exit(error)
        if (root / "cleanup.txt").read_text() != "1":
            sys.exit("Panel private data survived runtime destruction")
        pixels = (root / "pixels.bin").read_bytes()
        check_pixels(pixels)
        try:
            check_pixels(pixels[:16] + pixels[:16] + pixels[32:])
        except ValueError as error:
            if not str(error).startswith("depth recapture:"):
                raise
        else:
            sys.exit("Negative control accepted a stale capture")
