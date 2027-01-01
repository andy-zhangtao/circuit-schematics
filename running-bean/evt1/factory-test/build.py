"""Offline build only. No programmer, SDK or device access."""
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent


def build():
    with tempfile.TemporaryDirectory(dir=ROOT) as tmp:
        env = dict(os.environ, TMPDIR=tmp, ZIG_GLOBAL_CACHE_DIR=tmp + "/global",
                   ZIG_LOCAL_CACHE_DIR=tmp + "/local")
        elf = Path(tmp) / "evt1.elf"
        image = Path(tmp) / "evt1.bin"
        subprocess.run([
            "zig", "cc", "-target", "thumb-freestanding-eabi", "-mcpu=cortex_m4",
            "-Oz", "-ffreestanding", "-fno-stack-protector", "-nostdlib",
            "-Wall", "-Wextra", "-Werror", "-T", "evt1.ld", "-Wl,-e,reset",
            "selftest.c", "-o", elf,
        ], cwd=ROOT, env=env, check=True)
        subprocess.run(["zig", "objcopy", "-O", "binary", elf, image],
                       cwd=ROOT, env=env, check=True)
        entry, = struct.unpack_from("<I", elf.read_bytes(), 24)  # ELF32 e_entry
        data = image.read_bytes()
    sp, reset, *handlers = struct.unpack_from("<64I", data)
    if (len(data) > 4096 or sp != 0x20040000 or reset != entry or
            not all(pc & 1 and 256 <= (pc & ~1) < len(data) for pc in [reset, *handlers])):
        raise ValueError(f"bad image: {len(data)=}, {sp=:#x}, {reset=:#x}, {entry=:#x}")
    print(f"{len(data)} bytes, MSP={sp:#010x}, reset={reset:#010x}")
    return data


if __name__ == "__main__":
    data = build()
    # One flash page at zero: only Intel HEX data and EOF records are needed.
    lines = []
    for addr in range(0, len(data), 16):
        chunk = data[addr:addr + 16]
        record = struct.pack(">BHB", len(chunk), addr, 0) + chunk
        lines.append(f":{record.hex().upper()}{-sum(record) & 255:02X}\n")
    payload = ("".join(lines) + ":00000001FF\n").encode("ascii")
    (ROOT / "evt1.hex").write_bytes(payload)
    print("evt1.hex SHA-256:", hashlib.sha256(payload).hexdigest())
