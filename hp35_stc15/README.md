# HP-35 original-ROM emulator for CAI-150 (STC IAP15W413AS)

> **ROM not included:** generate `hp35_rom.h` locally from a dump you
> legally own with `python3 ../tools/gen_rom_headers.py hp35 --pde ...`
> (see [`../ROM.md`](../ROM.md)).

Firmware that runs the original HP-35 ROM on the CAI-150 calculator (the
same board used by `stc_rpncalc`), using the on-board 16x2 LCD and 20-key
keypad.

## Hardware

| Resource | Connection (as in `stc_rpncalc`) |
|---|---|
| MCU | STC IAP15W413AS, 1T 8051, 13 KB flash, 512 B SRAM, 11.583 MHz |
| LCD HD44780 16x2 (4 bit) | D4..D7 = P2.4..P2.7, E = P3.5, RW = P3.6, RS = P3.7 |
| Keypad, top row (4 keys) | P3.0, P3.1, P5.4, P5.5 (pressed = low) |
| Keypad, 4x4 matrix | rows P1.0..P1.3, columns driven on P1.4..P1.7 |
| Power latch | P3.2 = 1 on, P3.2 = 0 off |

Keypad scan: Timer0 every 5 ms (reload 0x1DC5, `AUXR |= 0x80`), debounce
over 3 consecutive readings (15 ms).

## Key mapping (CAI-150 physical keys -> HP-35)

Physical layout of the 20 keys:

```
[SHIFT] [x<>y] [ +- ] [CLx]
[  7  ] [  8 ] [  9 ] [ / ]
[  4  ] [  5 ] [  6 ] [ * ]
[  1  ] [  2 ] [  3 ] [ - ]
[  0  ] [  . ] [ENTER] [ + ]
```

| Key | Base | With SHIFT |
|---|---|---|
| SHIFT (top-left) | activates layer | — |
| x<>y | x<>y | 1/x |
| +- | CHS | sqrt(x) |
| CLx | CLX | CLR (clear all) |
| 7 | 7 | x^y |
| 8 | 8 | ln |
| 9 | 9 | log |
| / | / | pi |
| 4 | 4 | R↓ |
| 5 | 5 | e^x |
| 6 | 6 | — |
| * | * | — |
| 1 | 1 | sin |
| 2 | 2 | cos |
| 3 | 3 | tan |
| - | - | ARC (prefix for inverse sin/cos/tan) |
| 0 | 0 | OFF (power off) |
| . | . | STO |
| ENTER | ENTER | RCL |
| + | + | EEX |

Notes:
- SHIFT is **one-shot**: it turns off after the next key.
- ARC is a prefix: press `SHIFT` + `-`, then `SHIFT` + `1/2/3` for
  arcsin/arccos/arctan.
- When SHIFT is pressed, LCD row 2 shows `SHIFT`, `ARC` or `ERR` (in place
  of the HC-35 LEDs).
- Power off: `SHIFT` + `0` (also works with both keys held together).
- Compared with the labels printed for `stc_rpncalc`: `+` with SHIFT sends
  EEX (the HP-35 has no LASTx), and `6` with SHIFT has no function (the
  HP-35 has no 10^x).

## Build

Prerequisites: `sdcc` (4.5.0 tested) and `make`.

```bash
cd hp35_stc15
make            # produces hp35_stc15.hex (Intel HEX)
make host-test  # host-side core test (gcc)
```

Verified result with SDCC 4.5.0 (`--opt-code-size`):

```
ROM/EPROM/FLASH 0x0000..0x1b4a = 6987 / 13312 bytes (52%)
EXTERNAL RAM    0x0001..0x00cc = 204 / 256 bytes
Stack: 0x70..0xff (144 bytes available)
```

## Flashing on the CAI-150

Same procedure as `stc_rpncalc` (MCU UART: pin 15 RX, pin 16 TX; GND to P1):

```bash
~/.local/bin/stcgal -P stc15 -b 230400 -p /dev/ttyUSB0 hp35_stc15.hex
```

(The `.ihx` file is equivalent; the original `stc_rpncalc` firmware can be
recovered from the GitHub releases of jjj11x/stc_rpncalc.)

## Structure

- `hp35_core.c/.h` — emulated HP-35 CPU (faithful port of `hp35_lcd.pde` /
  `hp35_emulator.py`), also builds on the host.
- `hp35_rom.h` — original ROM (768 words x 10 bits = 1536 bytes in `__code`);
  **not included**, generate it locally (see [`../ROM.md`](../ROM.md)).
- `stc15_hw.c/.h` — HD44780 LCD, Timer0 keypad scan, power latch.
- `main.c` — key mapping, LCD status, main loop.
- `host_test.c` — host-side core test (same sequence as
  `hp35_emulator.py --test`).

## Verification performed

- `make host-test`: sequence `2.02`, `LN`, `e^x` produces
  `' 0.' -> ' 2.02' -> ' .7030975114' -> ' 2.02'`, identical to the Python
  emulator.
- SDCC-built core executed in `ucsim_51`: internal state (registers A..T,
  status, P, PC, carry) compared state-by-state with `hp35_emulator.py`
  over a 43-key sequence (arithmetic, stack, memory, trig, log, exp, power,
  EEX, sqrt, 1/x, CHS, CLR/CLX): always identical.
- Full firmware in `ucsim_51`: boot up to display `' 0.'`, LCD writes and
  key reception from the keypad buffer verified.
- Firmware flashed on real hardware (stcgal, IAP15W413AS, UID
  F562C3E6079937): display `0.` at boot, backlight on, keypad and all
  examples (2.02 ln e^x, 7 ENTER 2 +, sqrt, 1/x, arcsin, x^y, EEX, STO/RCL,
  OFF) verified working.

Notes for the STC15 port:
- the Timer0 ISR must be in the same file as `main()` (SDCC generates the
  interrupt vector only there) and use `__using(1)`, together with the
  called `hw_key_scan()` function;
- the LCD backlight is driven by `P3.4` (cathode, active low): `P3_4 = 0`
  with P3.4..P3.7 push-pull.
