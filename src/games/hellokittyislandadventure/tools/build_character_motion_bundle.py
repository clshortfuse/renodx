"""Author an isolated shader clone from shipped passes; never edit game assets."""

import argparse
import copy
import ctypes
import hashlib
import json
from pathlib import Path
import struct
import sys
import warnings
import zlib

sys.dont_write_bytecode = True
SOURCE_SHA256 = "c87e5f154bd11731dadc10b0f0f1f40867d4d604ced762728e646dea350dd5c0"
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("source", type=Path)
parser.add_argument("--dependency-dir", type=Path, help="Existing local UnityPy package directory (optional)")
args = parser.parse_args()
if not __debug__:
    parser.error("do not run with Python optimization; asset checks require assertions")
destination = Path.cwd() / "renodx-character-motion-marked.bundle"
sidecar = destination.with_suffix(".json")
if any(p.exists() or p.is_symlink() or p.is_reserved() for p in (destination, sidecar)):
    parser.error("run in an empty output directory; the bundle or report already exists")
source = args.source.resolve()
if not source.is_file():
    parser.error("source must be the installed definitions file")
source_bytes = source.read_bytes()
if hashlib.sha256(source_bytes).hexdigest() != SOURCE_SHA256:
    parser.error("unsupported definitions SHA-256; no output was written")
if args.dependency_dir is not None:
    if not (args.dependency_dir / "UnityPy" / "__init__.py").is_file():
        parser.error("dependency directory must contain UnityPy")
    sys.path.insert(0, str(args.dependency_dir.resolve()))
from importlib.metadata import version

if (version("UnityPy"), version("lz4")) != ("1.25.4", "4.4.5"):
    parser.error("requires UnityPy 1.25.4 and lz4 4.4.5")
import UnityPy
from UnityPy.export.ShaderConverter import ShaderSubProgram
from UnityPy.helpers.CompressionHelper import compress_lz4, decompress_lz4
from UnityPy.streams import EndianBinaryReader

UnityPy.config.FALLBACK_UNITY_VERSION = "6000.0.78f1"
warnings.filterwarnings("ignore", message="No valid Unity version found.*")
env = UnityPy.load(source_bytes)
bundle = next(iter(env.files.values()))
assets = next(v for v in bundle.files.values() if hasattr(v, "objects"))
shaders = {o.read().m_ParsedForm.m_Name: o for o in env.objects if o.type.name == "Shader"}
character_object = shaders["Sunblink/Lynx/CustomLitCharacter"]
original_tree = character_object.read_typetree()
character = character_object.read()
stock = shaders["Universal Render Pipeline/Lit"].read()
assert character.platforms == stock.platforms == [4], "Only the shipped D3D11 layout is supported"
motion = copy.deepcopy(next(p for p in stock.m_ParsedForm.m_SubShaders[0].m_Passes
                            if p.m_State.m_Name == "MotionVectors"))
assert all(p.m_State.m_Name != "MotionVectors" for p in character.m_ParsedForm.m_SubShaders[0].m_Passes)

def programs(shader):
    segments = [decompress_lz4(bytes(shader.compressedBlob[o:o + c]), n)
                for o, c, n in zip(shader.offsets[0], shader.compressedLengths[0], shader.decompressedLengths[0])]
    count, = struct.unpack_from("<I", segments[0])
    assert count < 100000
    result = []
    for index in range(count):
        offset, size, segment = struct.unpack_from("<III", segments[0], 4 + index * 12)
        assert segment < len(segments) and offset + size <= len(segments[segment])
        result.append(segments[segment][offset:offset + size])
    return result

original_programs = programs(character)
combined = list(original_programs)
stock_programs = programs(stock)
remapped = {}
marked_programs = {}

if sys.platform != "win32":
    parser.error("generation requires Windows and d3dcompiler_47.dll")
compiler = ctypes.WinDLL("d3dcompiler_47.dll", winmode=0x800)  # System32 only
set_blob_part = compiler.D3DSetBlobPart
set_blob_part.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint, ctypes.c_uint,
                         ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_void_p)]
set_blob_part.restype = ctypes.c_long

def chunks(code):
    count, = struct.unpack_from("<I", code, 28)
    result = []
    for offset in struct.unpack_from(f"<{count}I", code, 32):
        size, = struct.unpack_from("<I", code, offset + 4)
        result.append((code[offset:offset + 4], code[offset + 8:offset + 8 + size]))
    return result

# Only actual GPU program blobs receive the marker; parameter blobs remain exact.
gpu_blob_indexes = {variant.m_BlobIndex for stage in (motion.progVertex, motion.progFragment)
                    for variants in stage.m_PlayerSubPrograms for variant in variants}
for index in sorted(gpu_blob_indexes):
    raw = stock_programs[index]
    reader = EndianBinaryReader(raw, endian="<")
    program = bytes(ShaderSubProgram(reader).m_ProgramCode)
    program_start = reader.Position - ((len(program) + 3) & ~3)
    assert raw[program_start:program_start + len(program)] == program
    dxbc_start = program.index(b"DXBC")
    dxbc_size, = struct.unpack_from("<I", program, dxbc_start + 24)
    code = program[dxbc_start:dxbc_start + dxbc_size]
    assert not any(tag == b"PRIV" for tag, _ in chunks(code))
    marker = b"RenoDX Hello Kitty private native MotionVectors attribution v1\0"
    output = ctypes.c_void_p()
    result = set_blob_part(code, len(code), 10, 0, marker, len(marker), ctypes.byref(output))
    if result < 0 or not output.value:
        raise RuntimeError(f"D3DSetBlobPart failed: {result:#x}")
    table = ctypes.cast(output, ctypes.POINTER(ctypes.POINTER(ctypes.c_void_p))).contents
    try:
        pointer = ctypes.WINFUNCTYPE(ctypes.c_void_p, ctypes.c_void_p)(table[3])(output)
        size = ctypes.WINFUNCTYPE(ctypes.c_size_t, ctypes.c_void_p)(table[4])(output)
        marked = ctypes.string_at(pointer, size)
    finally:
        ctypes.WINFUNCTYPE(ctypes.c_ulong, ctypes.c_void_p)(table[2])(output)
    assert [(tag, payload) for tag, payload in chunks(marked) if tag != b"PRIV"] == chunks(code)
    assert any(tag == b"PRIV" and payload == marker for tag, payload in chunks(marked))
    replacement = program[:dxbc_start] + marked + program[dxbc_start + dxbc_size:]
    stock_programs[index] = (raw[:program_start - 4] + struct.pack("<I", len(replacement))
                             + replacement + bytes((-len(replacement)) % 4) + raw[reader.Position:])
    marked_programs[index] = {"originalCrc32": f"0x{zlib.crc32(code):08X}",
                              "markedCrc32": f"0x{zlib.crc32(marked):08X}",
                              "nonPrivateChunksPreserved": True}

def append_blob(index):
    if index not in remapped:
        remapped[index] = len(combined)
        combined.append(stock_programs[index])
    return remapped[index]

keyword_map = {}
for index, (name, flags) in enumerate(zip(stock.m_ParsedForm.m_KeywordNames, stock.m_ParsedForm.m_KeywordFlags)):
    if name not in character.m_ParsedForm.m_KeywordNames:
        character.m_ParsedForm.m_KeywordNames.append(name)
        character.m_ParsedForm.m_KeywordFlags.append(flags)
    keyword_map[index] = character.m_ParsedForm.m_KeywordNames.index(name)

# This player's passes use per-platform player programs, not legacy subprograms.
for stage in (motion.progVertex, motion.progFragment, motion.progGeometry, motion.progHull, motion.progDomain):
    assert not stage.m_SubPrograms, "Unexpected legacy subprogram references"
    for variants in stage.m_PlayerSubPrograms:
        for variant in variants:
            variant.m_BlobIndex = append_blob(variant.m_BlobIndex)
            variant.m_KeywordIndices = [keyword_map[i] for i in variant.m_KeywordIndices]
    stage.m_ParameterBlobIndices = [[append_blob(i) for i in group] for group in stage.m_ParameterBlobIndices]
    if stage.m_SerializedKeywordStateMask is not None:
        stage.m_SerializedKeywordStateMask = [keyword_map[i] for i in stage.m_SerializedKeywordStateMask]
if motion.m_SerializedKeywordStateMask is not None:
    motion.m_SerializedKeywordStateMask = [keyword_map[i] for i in motion.m_SerializedKeywordStateMask]
assert motion.m_GlobalKeywordMask is None and motion.m_LocalKeywordMask is None

# Pass-local names and constant-buffer parameters remain the shipped values.
character.m_ParsedForm.m_SubShaders[0].m_Passes.append(motion)
character.m_ParsedForm.m_Name = "RenoDX/HelloKitty/CustomLitCharacterMotion"
header_size = 4 + len(combined) * 12
blob = bytearray(struct.pack("<I", len(combined)) + bytes(len(combined) * 12))
for index, program in enumerate(combined):
    while len(blob) % 4:
        blob.append(0)
    struct.pack_into("<III", blob, 4 + index * 12, len(blob), len(program), 0)
    blob.extend(program)
compressed = compress_lz4(bytes(blob))
character.compressedBlob = compressed
character.offsets = [[0]]
character.compressedLengths = [[len(compressed)]]
character.decompressedLengths = [[len(blob)]]
character.save()

# Avoid clashing with the already loaded addressables CAB. Keep dependencies in
# this separate bundle unchanged rather than rewriting their internal pointers.
old_name = assets.name
new_name = "CAB-renodx-hellokitty-character-motion-marked"
assets.name = new_name
bundle.files = {(new_name + key[len(old_name):] if key.startswith(old_name) else key): value
                for key, value in bundle.files.items()}
asset_path = None
for obj in assets.objects.values():
    if obj.type.name != "AssetBundle":
        continue
    data = obj.read()
    data.m_Name = "renodx-hellokitty-character-motion"
    data.m_AssetBundleName = data.m_Name
    matching = [(key, info) for key, info in data.m_Container if info.asset.m_PathID == character_object.path_id]
    assert len(matching) == 1, "Cannot resolve the character shader's bundle asset path"
    asset_path = matching[0][0]
    data.m_Container = matching
    data.save()
if asset_path != "1daf30252524ac44d94bc2f3e33d1569" or {p["markedCrc32"] for p in marked_programs.values()} != {"0x554BCB2D", "0xB48BECF3"}:
    parser.error("generated character motion does not match the addon")
bundle_bytes = bundle.save()

# Artifact integrity inspection, not a game-motion or shader-math test harness.
reopened = UnityPy.load(bundle_bytes)
written = next(o.read() for o in reopened.objects if o.type.name == "Shader"
               and o.read().m_ParsedForm.m_Name == character.m_ParsedForm.m_Name)
assert programs(written)[:len(original_programs)] == original_programs
written_tree = next(o.read_typetree() for o in reopened.objects if o.type.name == "Shader"
                    and o.read().m_ParsedForm.m_Name == character.m_ParsedForm.m_Name)
original_form = original_tree["m_ParsedForm"]
written_form = written_tree["m_ParsedForm"]
assert len(original_form["m_SubShaders"]) == len(written_form["m_SubShaders"])
for original_sub, written_sub in zip(original_form["m_SubShaders"], written_form["m_SubShaders"]):
    assert written_sub["m_Passes"][:len(original_sub["m_Passes"])] == original_sub["m_Passes"]
assert written_form["m_KeywordNames"][:len(original_form["m_KeywordNames"])] == original_form["m_KeywordNames"]
assert written_form["m_KeywordFlags"][:len(original_form["m_KeywordFlags"])] == original_form["m_KeywordFlags"]
assert programs(written) == combined
assert written.m_ParsedForm.m_SubShaders[0].m_Passes[-1].m_State.m_Name == "MotionVectors"
report = {"source": str(source), "output": str(destination), "assetPath": asset_path,
          "sourceSha256": SOURCE_SHA256,
          "shaderName": character.m_ParsedForm.m_Name, "originalProgramsPreserved": len(original_programs),
          "appendedPrograms": len(combined) - len(original_programs),
          "originalPassMetadataPreserved": True, "originalKeywordPrefixPreserved": True,
          "markedMotionPrograms": marked_programs,
          "passes": [p.m_State.m_Name for p in written.m_ParsedForm.m_SubShaders[0].m_Passes],
          "sha256": hashlib.sha256(bundle_bytes).hexdigest()}
report_text = json.dumps(report, indent=2)
created = []
try:
    for path, contents in ((destination, bundle_bytes), (sidecar, (report_text + "\n").encode("utf-8"))):
        with path.open("xb") as output:
            created.append(path)
            output.write(contents)
except BaseException:
    for path in reversed(created):
        path.unlink()
    raise
print(report_text)