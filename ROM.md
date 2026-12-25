# HP-35 / HP-45 / HP-55 ROMs: copyright and how to generate them

## Why the ROMs are not in the repository

The microcode ROMs of the HP-35, HP-45 and HP-55 calculators are
copyrighted works of Hewlett-Packard. This repository distributes only the
CPU emulator and the CAI-150 firmware: it **does not contain** the ROMs or
any files that embed them (generated headers, compiled `.hex`/`.ihx`
firmware, `.bin`/`.obj`/`.pfl` dumps).

To build the firmware you must generate three C headers locally:

| Project | Header to create | Size | Contents |
|---|---|---|---|
| HP-35 | `hp35_stc15/hp35_rom.h` | 1536 bytes | 768 words x 10 bits, 2 bytes/word |
| HP-45 | `hp45_stc15/hp45_rom.h` | 4096 bytes | 2048 words x 10 bits, 2 bytes/word |
| HP-55 | `hp55_stc15/hp55_rom.h` | 3841 bytes | 3072 words x 10 bits packed MSB-first + 1 pad |

The headers are listed in `.gitignore`: do not commit them.

## Header format

### HP-35 and HP-45

Each 10-bit word occupies two bytes: `[2*w]` holds the top 2 bits
(value 0..3), `[2*w+1]` holds the lower 8 bits.

```c
#ifndef HP35_ROM_H
#define HP35_ROM_H
#include <stdint.h>
#ifdef __SDCC
#define HP35_ROM_CODE __code
#else
#define HP35_ROM_CODE
#endif

static const uint8_t HP35_ROM_CODE ROM_HP35[1536] = {
    /* 1536 bytes: for each word [top2][low8] */
};
#define HP35_ROM_BYTE(i) (ROM_HP35[(i)])
#endif
```

For the HP-45 only the guard, macro, array name and size change:
`HP45_ROM_H`, `HP45_ROM_CODE`, `ROM_HP45[4096]`, `HP45_ROM_BYTE(i)`.

### HP-55

The 3072 10-bit words are packed into a continuous MSB-first bitstream
(3840 bytes), plus 1 trailing padding byte for 16-bit fetch:

```c
#ifndef HP55_ROM_H
#define HP55_ROM_H
#include <stdint.h>
#ifdef __SDCC
#define HP55_ROM_CODE __code
#else
#define HP55_ROM_CODE
#endif

static const uint8_t HP55_ROM_CODE ROM_HP55[3841] = {
    /* 3840 packed bytes + 1 byte 0x00 */
};
#endif
```

Decoding formula used by the core (`hp55_core.c`):

```c
idx = w + (w >> 2);
V = (ROM_HP55[idx] << 8) | ROM_HP55[idx + 1];
val = (V >> (6 - ((w & 3) << 1))) & 0x3FF;
```

## Automatic generator

The `tools/gen_rom_headers.py` script converts a user-supplied dump into
the expected format. Default output paths are the ones expected by the
Makefiles.

### HP-35

Accepted formats:

- `--pde FILE`: extracts the `rom[] = { ... }` array from a source file
  such as `hp35_lcd.pde` (already 1536 bytes `[top2][low8]`);
- `--unpacked FILE`: 1536-byte binary in the same format;
- `--obj FILE`: Nonpareil `.obj` file with 768 octal words (`aaaa:oooo`).

```bash
python3 tools/gen_rom_headers.py hp35 --pde /path/to/hp35_lcd.pde
# or
python3 tools/gen_rom_headers.py hp35 --unpacked /path/to/hp35_rom.bin
# or
python3 tools/gen_rom_headers.py hp35 --obj /path/to/35.obj
```

### HP-45

Accepted formats:

- `--obj FILE`: Nonpareil `.obj` file (2048 octal words);
- `--unpacked FILE`: 4096-byte binary (`[top2][low8]`);
- `--packed FILE`: 10-bit packed binary (2560 bytes).

```bash
python3 tools/gen_rom_headers.py hp45 --obj /path/to/cal45.obj
# or
python3 tools/gen_rom_headers.py hp45 --packed /path/to/cal45_rom_packed10.bin
# or
python3 tools/gen_rom_headers.py hp45 --unpacked /path/to/cal45_rom.bin
```

Starting from a `.pfl` microcode listing (XOR `0x55`, header
`NeWe\r<len>\r`) requires decoding and assembling it first with Nonpareil
`uasm` (inserting `.rom` directives every 256 instructions) to produce an
`.obj`, then use `--obj`.

### HP-55

Accepted formats:

- `--obj FILE`: Nonpareil `.obj` file (3072 octal words);
- `--packed FILE`: 10-bit packed binary (3840 bytes).

```bash
python3 tools/gen_rom_headers.py hp55 --obj /path/to/cal55.obj
# or
python3 tools/gen_rom_headers.py hp55 --packed /path/to/hp55_rom_packed10.bin
```

For the HP-55 the generator also accepts a 3841-byte packed file (it
ignores the padding byte and regenerates it as zero).

### Custom output

Every subcommand accepts `-o/--output` to write the header elsewhere:

```bash
python3 tools/gen_rom_headers.py hp45 --obj cal45.obj -o /tmp/hp45_rom.h
```

## Verification and build

After generating the headers:

```bash
cd hp35_stc15      # or hp45_stc15 / hp55_stc15
make host-test     # host-side core test (gcc)
make               # Intel HEX firmware for flashing
```

If `hpXX_rom.h` is missing, the `Makefile` stops with a message reminding
you of the command to run. The host tests verify that the core performs
simple calculations correctly; if the results are wrong, check the ROM byte
format/bit order.

## Flashing on the CAI-150

Connect the 5 V USB-TTL adapter: TXD → P3.0/RXD (pin 15), RXD → P3.1/TXD
(pin 16), 5 V → pin 12, GND → pin 14.

```bash
cd hp35_stc15      # or hp45_stc15 / hp55_stc15
~/.local/bin/stcgal -P stc15 -b 230400 -p /dev/ttyUSB0 hp35_stc15.hex
```

When `Waiting for MCU, please cycle power:` appears, remove and reapply the
5 V supply. For HP-45/HP-55 replace the filename with `hp45_stc15.hex` /
`hp55_stc15.hex`.

## Legal notice

Use only ROM dumps obtained legally (e.g. from hardware or media you own,
under the laws applicable in your country). This repository does not
provide or facilitate distribution of copyrighted material.
