# HP-55 original-ROM emulator for CAI-150 (STC IAP15W413AS)

> **ROM not included:** generate `hp55_rom.h` locally from a dump you
> legally own with `python3 ../tools/gen_rom_headers.py hp55 --obj ...`
> (see [`../ROM.md`](../ROM.md)).

Firmware that runs the HP-55 ROM on the CAI-150 (16x2 HD44780 LCD, 20-key
keypad, STC15).

- ROM: 3072 words (12 banks: group 0 roms 0..7, group 1 roms 0..3) from
  `cal55.pfl` (decoded with XOR 0x55, assembled with Nonpareil `uasm`),
  packed to 10 bits in `hp55_rom.h` (3840 B + 1 pad in `__code`). The
  header is not included in the repository; generate it locally.
- CPU: extended classic HP core:
  - `delayed select rom` / `delayed select group` (s3/s8/s11 for return
    between ROMs); JSB and taken branches apply `del_rom`/`del_grp`;
  - 30 RAM registers of 14 digits in packed BCD (7 B/register); address =
    `c[12]*10 + c[11]` (registers .0-.9 = 0..9, 0-9 = 10..19, 20..29
    internal/LASTx/program);
  - RUN / PRGM / TIMER mode switch emulated by forcing s3 / s11.
- Display: standard classic 15-digit format (registers A/B), LCD row 2 for
  status.

## Build / flash

```bash
cd hp55_stc15
make            # hp55_stc15.hex
make host-test  # host-side core test
~/.local/bin/stcgal -P stc15 -b 230400 -p /dev/ttyUSB0 hp55_stc15.hex
```

Build result:

```
ROM/EPROM/FLASH 0x0000..0x2ad9 = 10970 / 13312 bytes (82%)
EXTERNAL RAM    0x0001..0x00fc = 252 / 256 bytes
Stack           0xde..0xff (33 bytes available)
```

Full usage instructions and table of all commands:
[`INSTRUCTIONS.md`](INSTRUCTIONS.md).

## Keypad overlay

Printable HP-55 keypad overlay for the CAI-150 (all 5 layers on each key):

[![HP-55 keypad overlay](CAI-150_HP55_keypad.png)](CAI-150_HP55_keypad.png)

- [`CAI-150_HP55_keypad.png`](CAI-150_HP55_keypad.png) — 1800x2240 px, 300 dpi
- [`CAI-150_HP55_keypad.pdf`](CAI-150_HP55_keypad.pdf) — print-ready PDF
- [`tools/make_keypad_overlay.py`](tools/make_keypad_overlay.py) — generator
  script to customize text/colors/sizes (`python3 tools/make_keypad_overlay.py`
  from this directory).

## Keypad (5 layers)

The top-left key is **MODE**: each press advances the layer (one-shot,
resets after the next key):
0 base, 1 scientific, 2 memory/display/program/statistics, 3 blue (g)
conversions + angle modes, 4 gold (f) conversions + P→R/L.R./mode
switch/OFF.
Functions with prefix f (gold) or g (blue) first send keycode 14 or 12 and
then the key, with a 400 CPU-step pause.

### Layer 0 (base)
```
[MODE ] [EEX ] [CHS ] [CLX ]
[  7  ] [  8 ] [  9 ] [ / ]
[  4  ] [  5 ] [  6 ] [ * ]
[  1  ] [  2 ] [  3 ] [ - ]
[  0  ] [  . ] [ENTER] [ + ]
```

### Layer 1 (MODE 1x) — scientific
| Key | Function | Key | Function |
|---|---|---|---|
| CLx (idx0) | y^x | x<>y (idx2) | x<>y |
| +- (idx1) | 1/x | 7 (idx7) | ln |
| 8 (idx6) | log | 9 (idx5) | e^x |
| / (idx4) | 10^x | * (idx8) | π |
| 4 (idx11) | √x | 5 (idx10) | x² |
| 6 (idx9) | n! | 1 (idx15) | sin |
| 2 (idx14) | cos | 3 (idx13) | tan |
| - (idx12) | sin⁻¹ | 0 (idx19) | cos⁻¹ |
| . (idx18) | tan⁻¹ | ENTER (idx17) | R↓ |
| + (idx16) | % | | |

### Layer 2 (MODE 2x) — memory / display / program / statistics
| Key | Function | Key | Function |
|---|---|---|---|
| CLx (idx0) | GTO | x<>y (idx2) | STO |
| +- (idx1) | RCL | 7 (idx7) | ŷ |
| 8 (idx6) | Σ+ | 9 (idx5) | FIX (+digit) |
| / (idx4) | SCI (+digit) | 4 (idx11) | LASTx |
| 5 (idx10) | x̄ (mean) | 6 (idx9) | s (std dev) |
| * (idx8) | Σ− | 1 (idx15) | BST |
| 2 (idx14) | SST | 3 (idx13) | R/S |
| - (idx12) | H.MS+ | 0 (idx19) | H.MS− |
| . (idx18) | x≤y | ENTER (idx17) | x=y |
| + (idx16) | CLR | | |

### Layer 3 (MODE 3x) — blue (g) conversions + angle modes
| Key | Function | Key | Function |
|---|---|---|---|
| CLx (idx0) | RAD | +- (idx1) | DEG |
| x<>y (idx2) | R→P | / (idx4) | GRD |
| 9 (idx5) | gal→l | 8 (idx6) | ft→m |
| 7 (idx7) | in→mm | * (idx8) | CL.R |
| 6 (idx9) | °F→°C | 5 (idx10) | lbf→N |
| 4 (idx11) | lbm→kg | 3 (idx13) | Btu→J |
| 2 (idx14) | D→R | 1 (idx15) | H→H.MS |

### Layer 4 (MODE 4x) — gold (f) conversions + extras
| Key | Function | Key | Function |
|---|---|---|---|
| CLx (idx0) | mode cycle RUN→PRGM→TIMER | +- (idx1) | L.R. |
| x<>y (idx2) | P→R | 9 (idx5) | l→gal |
| 8 (idx6) | m→ft | 7 (idx7) | mm→in |
| 6 (idx9) | °C→°F | 5 (idx10) | N→lbf |
| 4 (idx11) | kg→lbm | 3 (idx13) | J→Btu |
| 2 (idx14) | R→D | 1 (idx15) | H.MS→H |
| 0 (idx19) | **OFF** | | |

## Usage notes
- At power-on, ` HP55 calculator` is shown for ~1.5 s before the ROM draws
  `0.00`; the message stays until the first real display update arrives.
- LCD row 2: `SHIFT1..4` (active layer), `PRGM`/`TIMER` (mode), `ERR`.
- For ~1 second after each function (digits excluded), the left side of row
  2 shows the short function name (e.g. `SIN`, `x^2`, `SQRT`, `STO`,
  `R->P`, `LBM>KG`, `RUN`); pressing MODE or a digit clears the message
  immediately. Implemented with a 200-tick Timer0 counter (~5.24 ms →
  ~1.05 s), `LABEL[100][8]` table in `__code` (800 B, total flash
  10970/13312 = 82%).
- Mode: RUN at power-on. To program: `MODE` x4 then `CLx` to switch to
  PRGM; same sequence for TIMER and back to RUN.
- Power off: `MODE` x4 then `0`.
- Wait a moment after power-on before typing.
- FIX/SCI must be followed by a digit 0..9; STO/RCL by a digit or
  `.`+digit for registers .0-.9.
- The timer in TIMER mode runs at the emulated CPU speed (~50x faster than
  the original).

## Verification
- `make host-test`: boot `0.00`; `2 ENTER 3 +` = `5.00`; `9` + g + `x²`
  = `81.00`; `9` + f + `√x` = `3.00`; `30` + f + `tan` = `.58`;
  `1` + g + `sin⁻¹` = `90.00`; `7 STO .1 CLX RCL .1` = `7.00`;
  `1.5 EEX 3` = `1.5 03`.
- Firmware in `ucsim_51 -t 8052`: boot `0.00`, physical key 7 → `7.`;
  MODE + key 1 (layer1 SIN) → row 2 `SIN` (verified in ucsim).
- First version (without function messages) verified on real hardware.
  New version with function messages and boot splash screen flashed on real
  hardware (stcgal, IAP15W413AS, UID F562C3E6079937).
