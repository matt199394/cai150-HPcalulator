# CAI-150 HP Calculator — HP-35 / HP-45 / HP-55 emulators

Firmware for the **CAI-150** calculator kit (STC IAP15W413AS, 1T 8051,
13 KB flash, 512 B SRAM, HD44780 16x2 LCD, 20-key keypad) that runs the
**original microcode** of Hewlett-Packard calculators:

| Model | Firmware | Usage documentation | Required ROM |
|---|---|---|---|
| **HP-35** | [`hp35_stc15/`](hp35_stc15/) | [`hp35_stc15/README.md`](hp35_stc15/README.md) | `hp35_stc15/hp35_rom.h` (1536 B) |
| **HP-45** | [`hp45_stc15/`](hp45_stc15/) | [`hp45_stc15/README.md`](hp45_stc15/README.md) | `hp45_stc15/hp45_rom.h` (4096 B) |
| **HP-55** | [`hp55_stc15/`](hp55_stc15/) | [`hp55_stc15/INSTRUCTIONS.md`](hp55_stc15/INSTRUCTIONS.md) | `hp55_stc15/hp55_rom.h` (3841 B) |

## ⚠️ ROMs are not included (copyright)

This repository **does not contain the HP-35, HP-45 or HP-55 ROMs**, nor
binary/derived files that embed them (including prebuilt `.hex` firmware).
The original Hewlett-Packard ROMs are copyrighted works.

The firmware contains only the **emulated CPU core** and the hardware
layer; to build it, generate the ROM header locally from a dump you legally
own. Everything is explained in [`ROM.md`](ROM.md), with the generator
script [`tools/gen_rom_headers.py`](tools/gen_rom_headers.py).

Generated headers (`hp35_rom.h`, `hp45_rom.h`, `hp55_rom.h`) are already in
`.gitignore`: do not commit them.

## CAI-150 hardware, photo and schematic

![CAI-150 calculator kit](hardware/cai150_photo.jpg)

More information about the kit:
[CAI-150 Electronic Calculator Kit Tested](https://chinese-electronics-products-tested.blogspot.com/p/cai-150-electronic-calculator-kit-tested.html)

![CAI-150 schematic](hardware/schematic_cai150.gif)

Pinout, FTDI connections and schematic notes: [`hardware/README.md`](hardware/README.md).

Connection summary:

| Function | MCU pin |
|---|---|
| LCD 16x2 4-bit D4..D7 | P2.4..P2.7 |
| LCD E / RW / RS | P3.5 / P3.6 / P3.7 |
| Backlight (active low) | P3.4 |
| Power latch | P3.2 |
| Keypad (top 4 keys) | P3.0, P3.1, P5.4, P5.5 |
| Keypad (4x4 matrix) | rows P1.0..P1.3, columns P1.4..P1.7 |
| UART ISP | P3.0/RXD (pin 15), P3.1/TXD (pin 16) |
| VCC / GND | pin 12 / pin 14 |

## Requirements

- **SDCC 4.5.0** (`sdcc`, tested with `--opt-code-size`)
- **make**, **gcc** (for host core tests)
- **stcgal** 1.10 (`~/.local/bin/stcgal` or in `PATH`)
- USB-TTL 5 V adapter for UART flashing (TX/RX/GND/5V)

## Quick start

```bash
git clone https://github.com/matt199394/cai150-HPcalulator.git
cd cai150-HPcalulator

# 1) Generate ROM headers from your own files (see ROM.md for formats).
#    Examples:
python3 tools/gen_rom_headers.py hp35 --pde /path/to/hp35_lcd.pde
python3 tools/gen_rom_headers.py hp45 --obj /path/to/cal45.obj
python3 tools/gen_rom_headers.py hp55 --obj /path/to/cal55.obj

# 2) Build and verify the core on a PC
cd hp35_stc15          # or hp45_stc15 / hp55_stc15
make host-test
make                   # produces hpXX_stc15.hex

# 3) Flash on the CAI-150 (then power-cycle when requested)
~/.local/bin/stcgal -P stc15 -b 230400 -p /dev/ttyUSB0 hp35_stc15.hex
```

`stcgal` prints `Waiting for MCU, please cycle power`: at that point remove
and reapply the 5 V supply (pin 12). The STC bootloader starts only after
a power cycle.

## Controls and usage

- **HP-35**: [`hp35_stc15/README.md`](hp35_stc15/README.md) — SHIFT/ARC
  mapping, 20 keys, examples.
- **HP-45**: [`hp45_stc15/README.md`](hp45_stc15/README.md) — 4 MODE
  layers, 58 functions, per-layer tables.
- **HP-55**: [`hp55_stc15/INSTRUCTIONS.md`](hp55_stc15/INSTRUCTIONS.md) —
  full instructions, 5 layers, table of all commands (84 entries),
  programming, statistics, conversions, TIMER, boot splash screen.
  Printable keypad overlay: [`hp55_stc15/CAI-150_HP55_keypad.png`](hp55_stc15/CAI-150_HP55_keypad.png)
  / [`hp55_stc15/CAI-150_HP55_keypad.pdf`](hp55_stc15/CAI-150_HP55_keypad.pdf).

## Repository layout

```
.
├── README.md
├── ROM.md                  # copyright, ROM formats and header generation
├── LICENSE                 # GNU GPL v3
├── CREDITS.md              # component credits and licenses
├── .gitignore              # excludes generated ROM headers and build files
├── hardware/
│   ├── README.md           # pinout, wiring, flashing
│   ├── cai150_photo.jpg    # photo of the CAI-150 kit
│   └── schematic_cai150.gif
├── tools/
│   └── gen_rom_headers.py  # hpXX_rom.h generator from user-supplied dumps
├── hp35_stc15/             # HP-35 firmware
├── hp45_stc15/             # HP-45 firmware
└── hp55_stc15/             # HP-55 firmware
```

Each firmware directory contains:

- `*_core.c/.h` — emulated classic HP CPU (portable host + SDCC);
- `main.c` — CAI-150 key mapping, layer handling, LCD and messages;
- `stc15_hw.c/.h` — 4-bit HD44780 LCD, Timer0 key scan, backlight and
  power latch;
- `host_test.c` — host-side core test;
- `Makefile` — SDCC build and `host-test`.

## Technical notes

- The MCU clock runs at ~11 MHz (instead of the original HP-55 ~196 kHz):
  HP-55 TIMER mode runs ~50 times faster.
- The keypad uses Timer0 every ~5 ms with 3-sample debounce and an 8-key
  queue; `f`/`g` prefixed functions are sent with a 400 CPU-step gap.
- The Timer0 ISR must be in the same file as `main()` for SDCC.

## License and credits

Code is released under **GNU GPL v3** (see [`LICENSE`](LICENSE)).
The original HP core derives from `hp35_lcd.pde` by Pietro De Luca (BSD
3-clause); details in [`CREDITS.md`](CREDITS.md).
