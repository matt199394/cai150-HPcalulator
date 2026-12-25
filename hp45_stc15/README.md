# HP-45 original-ROM emulator for CAI-150 (STC IAP15W413AS)

> **ROM not included:** generate `hp45_rom.h` locally from a dump you
> legally own with `python3 ../tools/gen_rom_headers.py hp45 --obj ...`
> (see [`../ROM.md`](../ROM.md)).

Firmware that runs the HP-45 ROM on the CAI-150 (same hardware as the HP-35
version: 16x2 HD44780 LCD, 20-key keypad, STC15).

- ROM: 2048 words (8 banks x 256) from the original `cal45.pfl` microcode
  listing (decoded with XOR 0x55 and assembled with Nonpareil `uasm`),
  stored in `hp45_rom.h` (4096 bytes in `__code`). The header is not
  included in the repository; generate it locally.
- CPU: classic HP core extended with 10 data RAM registers of 14 digits
  and the 3 RAM instructions (`c -> data address`, `c -> data`, `data -> c`).
- Display: same 15-digit format (registers A/B), LCD row 2 for status.

## Build / flash

```bash
cd hp45_stc15
make            # hp45_stc15.hex
make host-test  # host-side core test
~/.local/bin/stcgal -P stc15 -b 230400 -p /dev/ttyUSB0 hp45_stc15.hex
```

Sizes (SDCC 4.5.0, `--opt-code-size`):

```
ROM/EPROM/FLASH 0x0000..0x2699 = 9882 / 13312 bytes (74%)
EXTERNAL RAM    0x0001..0x00fe = 254 / 256 bytes
Stack           0xba..0xff (70 bytes available)
```

## CAI-150 keypad

20 physical keys; the top-left key (index 3) is **MODE**. Each press of
MODE advances the layer (one-shot, resets after the next key):

- **layer 0** = base keys
- **layer 1** = scientific functions
- **layer 2** = inverse trig / angle modes / display / conversions
- **layer 3** = statistics / misc

Physical layout:

```
[MODE ] [x<>y] [ +- ] [CLx ]     <- top row
[  7  ] [  8 ] [  9 ] [ / ]
[  4  ] [  5 ] [  6 ] [ * ]
[  1  ] [  2 ] [  3 ] [ - ]
[  0  ] [  . ] [ENTER] [ + ]
```

Legend: `g` = HP-45 "gold" function (the firmware first sends keycode 0 =
gold shift, then the function code, waiting ~400 CPU steps between them, as
when pressing gold+key on a real HP-45).

### Layer 0 (base)
| Key | Function |
|---|---|
| MODE | change layer |
| x<>y | x<>y |
| +- | CHS |
| CLx | CLX |
| 7 8 9 / 4 5 6 * 1 2 3 - 0 . ENTER + | digits and operations |

### Layer 1 (MODE 1x) — scientific
| Key | Function |
|---|---|
| x<>y | 1/x |
| +- | g √x |
| CLx | x² |
| 7 | g y^x |
| 8 | ln |
| 9 | g log |
| / | g π |
| 4 | x→P (→P) |
| 5 | e^x |
| 6 | g 10^x |
| * | g →R |
| 1 | SIN |
| 2 | COS |
| 3 | TAN |
| - | R↓ |
| 0 | STO |
| . | RCL |
| ENTER | EEX |
| + | g LASTx |

### Layer 2 (MODE 2x) — inverse / angles / display / conversions
| Key | Function |
|---|---|
| x<>y | g SIN⁻¹ |
| +- | g COS⁻¹ |
| CLx | g TAN⁻¹ |
| 7 | g DEG |
| 8 | g RAD |
| 9 | g GRD |
| / | g →D.MS |
| 4 | g D.MS→ |
| 5 | FIX (followed by a digit 0-9) |
| 6 | g SCI (followed by a digit 0-9) |
| * | g CLEAR |
| 1 | g cm/in |
| 2 | g kg/lb |
| 3 | g ltr/gal |

### Layer 3 (MODE 3x) — statistics / misc
| Key | Function |
|---|---|
| x<>y | g n! |
| +- | g x̄,s |
| CLx | % |
| / | g Δ% |
| 8 | g Σ− |
| 7 | Σ+ |
| 0 | OFF (power off) |

(The other layer 3 positions are not mapped.)

## Usage notes

- **MODE** is a 4-state one-shot: press MODE n times, then the key.
  LCD row 2 shows `SHIFT1`, `SHIFT2`, `SHIFT3`; `ERR` on HP-45 error (blink
  on the original calculator; shown on the LCD here).
- Functions that require a following value (FIX/SCI + digit, STO/RCL +
  register number 1..9, arithmetic recall) must be completed with digit
  keys, just like on the HP-45.
- **Power off**: MODE 3 times + `0` (or hold MODE and press 0? no: use
  MODE x3 then 0).
- At power-on the display shows `0.00` after the microcode boot (~240 CPU
  steps). Wait a moment before typing (the ROM ignores keys during the very
  first power-up routine, like the original).
- Precision/display format (10 digits, 2-digit exponent, 9 data registers
  R1..R9) are the original HP-45 ones: emulation runs the original
  microcode, not a rewritten firmware.

## Verification

- `make host-test`: boot `0.00`; `2 ENTER 3 +` = `5.00`; `3 x²` = `9.00`;
  `30 SIN` = `0.50`; `25` + gold √x = `5.00`; `2 ENTER 3` + gold y^x =
  `8.00`; `1.5 EEX 3` = `1.5 03`; `7 STO 1 CLX RCL 1` = `7.00`.
- SDCC core compared state-by-state with the reference Python emulator (235
  steps): identical.
- Firmware in `ucsim_51 -t 8052`: boot up to `0.00` and physical key
  reception (7 -> display `7.`).
- Verified on real hardware (`stcgal` flash, UID F562C3E6079937).
