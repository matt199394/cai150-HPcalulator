#!/usr/bin/env python3
"""Generate the HP-35 / HP-45 / HP-55 ROM C headers locally.

The original HP ROMs are copyrighted and are NOT included in this
repository. This script converts a user-supplied ROM dump (Nonpareil .obj,
binary dump, or .pde source for the HP-35) into the headers expected by the
firmware:

    hp35_stc15/hp35_rom.h   1536 bytes (768 words x 10 bits, 2 bytes/word)
    hp45_stc15/hp45_rom.h   4096 bytes (2048 words x 10 bits, 2 bytes/word)
    hp55_stc15/hp55_rom.h   3841 bytes (3072 words x 10 bits packed + 1 pad)

Generated files are already listed in .gitignore: do not commit them.
"""

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def die(msg):
    print("ERROR: " + msg, file=sys.stderr)
    sys.exit(1)


def parse_obj(path, expected_words):
    """Read a Nonpareil .obj file: 'aaaa:oooo' lines in octal."""
    data = {}
    text = Path(path).read_text(errors="replace")
    for lineno, raw in enumerate(text.splitlines(), 1):
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue
        if ":" not in line:
            die(f"{path}:{lineno}: invalid .obj format: {raw!r}")
        addr_s, word_s = line.split(":", 1)
        addr_s = addr_s.strip()
        word_s = word_s.strip().split()[0]
        try:
            addr = int(addr_s, 8)
            word = int(word_s, 8)
        except ValueError:
            die(f"{path}:{lineno}: address/word not octal: {raw!r}")
        if not (0 <= addr < expected_words):
            die(f"{path}:{lineno}: address {addr} out of range")
        if not (0 <= word <= 0x3FF):
            die(f"{path}:{lineno}: word {word:#x} is not 10-bit")
        if addr in data and data[addr] != word:
            die(f"{path}:{lineno}: duplicate address {addr} with a different value")
        data[addr] = word
    if len(data) != expected_words:
        missing = sorted(set(range(expected_words)) - set(data))
        die(
            f"{path}: expected {expected_words} words, found {len(data)} "
            f"(e.g. missing: {missing[:8]})"
        )
    return [data[i] for i in range(expected_words)]


def parse_pde_rom(path, expected_bytes):
    """Extract the `rom[] = { ... }` array from hp35_lcd.pde (or similar)."""
    text = Path(path).read_text(errors="replace")
    m = re.search(r"\brom\s*\[\s*\]\s*=\s*\{", text)
    if not m:
        die(f"{path}: `rom[] = {{ ... }}` array not found")
    start = m.end()
    end = text.find("}", start)
    if end < 0:
        die(f"{path}: array closing `}}` not found")
    body = text[start:end]
    # strip any C comments
    body = re.sub(r"/\*.*?\*/", " ", body, flags=re.S)
    body = re.sub(r"//[^\n]*", " ", body)
    vals = []
    for tok in re.findall(r"0[xX][0-9a-fA-F]+|\d+", body):
        vals.append(int(tok, 0))
    if len(vals) != expected_bytes:
        die(f"{path}: expected {expected_bytes} bytes, found {len(vals)}")
    if any(v < 0 or v > 255 for v in vals):
        die(f"{path}: value out of range 0..255")
    return bytes(vals)


def unpacked_from_words(words):
    out = bytearray()
    for w in words:
        out.append((w >> 8) & 0x03)
        out.append(w & 0xFF)
    return bytes(out)


def words_from_unpacked(data, expected_words):
    if len(data) != expected_words * 2:
        die(
            f"unpacked dump: expected {expected_words * 2} bytes, "
            f"found {len(data)}"
        )
    words = []
    for w in range(expected_words):
        top = data[2 * w]
        low = data[2 * w + 1]
        if top & 0xFC:
            die(f"unpacked dump: invalid high byte at word {w}: {top:#x}")
        words.append(((top & 0x03) << 8) | low)
    return words


def words_from_packed(data, expected_words):
    packed_len = expected_words * 10 // 8
    if len(data) < packed_len:
        die(f"packed dump: expected at least {packed_len} bytes, found {len(data)}")
    words = []
    for w in range(expected_words):
        idx = w + (w >> 2)
        v = (data[idx] << 8) | data[idx + 1]
        shift = 6 - ((w & 3) << 1)
        words.append((v >> shift) & 0x3FF)
    return words


def packed_from_words(words):
    """Pack 10-bit words MSB-first (same format as hp55_rom.h)."""
    out = bytearray((len(words) * 10 + 7) // 8)
    for w, val in enumerate(words):
        bitpos = w * 10
        for k in range(10):
            if (val >> (9 - k)) & 1:
                pos = bitpos + k
                out[pos >> 3] |= 1 << (7 - (pos & 7))
    return bytes(out)


def format_bytes(data, per_line=16):
    lines = []
    for i in range(0, len(data), per_line):
        chunk = data[i : i + per_line]
        lines.append("    " + ",".join(f"0x{b:02X}" for b in chunk) + ",")
    return "\n".join(lines)


def write_header(path, guard, macro, array_name, size, data, comment):
    text = f"""/* {comment}
 * File generated locally by tools/gen_rom_headers.py — DO NOT COMMIT.
 */
#ifndef {guard}
#define {guard}

#include <stdint.h>

#ifdef __SDCC
#define {macro} __code
#else
#define {macro}
#endif

static const uint8_t {macro} {array_name}[{size}] = {{
{format_bytes(data)}
}};
"""
    if guard in ("HP35_ROM_H", "HP45_ROM_H"):
        prefix = "HP35" if guard == "HP35_ROM_H" else "HP45"
        text += f"\n#define {prefix}_ROM_BYTE(i) ({array_name}[(i)])\n"
    text += f"#endif /* {guard} */\n"
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text)
    print(f"Wrote {path} ({len(data)} bytes)")


def main():
    ap = argparse.ArgumentParser(
        description="Generate hpXX_rom.h from user-supplied ROM dumps."
    )
    sub = ap.add_subparsers(dest="model", required=True)

    p35 = sub.add_parser("hp35", help="generate hp35_stc15/hp35_rom.h")
    g35 = p35.add_mutually_exclusive_group(required=True)
    g35.add_argument("--pde", help="source file with rom[] array (e.g. hp35_lcd.pde)")
    g35.add_argument("--unpacked", help="1536-byte binary (2 bytes/word)")
    g35.add_argument("--obj", help="Nonpareil .obj file (768 octal words)")
    p35.add_argument("-o", "--output", default=str(ROOT / "hp35_stc15/hp35_rom.h"))

    p45 = sub.add_parser("hp45", help="generate hp45_stc15/hp45_rom.h")
    g45 = p45.add_mutually_exclusive_group(required=True)
    g45.add_argument("--obj", help="Nonpareil .obj file (2048 octal words)")
    g45.add_argument("--unpacked", help="4096-byte binary (2 bytes/word)")
    g45.add_argument("--packed", help="10-bit packed binary (2560 bytes)")
    p45.add_argument("-o", "--output", default=str(ROOT / "hp45_stc15/hp45_rom.h"))

    p55 = sub.add_parser("hp55", help="generate hp55_stc15/hp55_rom.h")
    g55 = p55.add_mutually_exclusive_group(required=True)
    g55.add_argument("--obj", help="Nonpareil .obj file (3072 octal words)")
    g55.add_argument("--packed", help="10-bit packed binary (3840 bytes)")
    p55.add_argument("-o", "--output", default=str(ROOT / "hp55_stc15/hp55_rom.h"))

    args = ap.parse_args()

    if args.model == "hp35":
        if args.pde:
            data = parse_pde_rom(args.pde, 1536)
        elif args.unpacked:
            data = Path(args.unpacked).read_bytes()
            if len(data) != 1536:
                die(f"unpacked dump: expected 1536 bytes, found {len(data)}")
        else:
            words = parse_obj(args.obj, 768)
            data = unpacked_from_words(words)
        write_header(
            args.output,
            "HP35_ROM_H",
            "HP35_ROM_CODE",
            "ROM_HP35",
            1536,
            data,
            "HP-35 ROM: 768 words x 10 bits, 2 bytes/word [top2][low8].",
        )
    elif args.model == "hp45":
        if args.obj:
            words = parse_obj(args.obj, 2048)
        elif args.unpacked:
            raw = Path(args.unpacked).read_bytes()
            words = words_from_unpacked(raw, 2048)
        else:
            raw = Path(args.packed).read_bytes()
            words = words_from_packed(raw, 2048)
        data = unpacked_from_words(words)
        write_header(
            args.output,
            "HP45_ROM_H",
            "HP45_ROM_CODE",
            "ROM_HP45",
            4096,
            data,
            "HP-45 ROM: 2048 words x 10 bits, 2 bytes/word [top2][low8].",
        )
    else:
        if args.obj:
            words = parse_obj(args.obj, 3072)
        else:
            raw = Path(args.packed).read_bytes()
            words = words_from_packed(raw, 3072)
        packed = packed_from_words(words)
        if len(packed) != 3840:
            die(f"internal packing: expected 3840 bytes, got {len(packed)}")
        data = packed + b"\x00"  # padding for 16-bit fetch
        write_header(
            args.output,
            "HP55_ROM_H",
            "HP55_ROM_CODE",
            "ROM_HP55",
            3841,
            data,
            "HP-55 ROM: 3072 words x 10 bits packed MSB-first, 3840 B + 1 pad.",
        )


if __name__ == "__main__":
    main()
