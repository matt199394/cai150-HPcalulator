# CAI-150 hardware

The CAI-150 is a calculator kit based on the **STC IAP15W413AS** (1T 8051,
13 KB flash, 512 B SRAM, ~11.58 MHz internal clock), with a 16x2 HD44780
LCD, 20-key keypad and soft power latch.

More information about the kit:
[CAI-150 Electronic Calculator Kit Tested](https://chinese-electronics-products-tested.blogspot.com/p/cai-150-electronic-calculator-kit-tested.html)

![CAI-150 calculator kit](cai150_photo.jpg)

## Schematic

![CAI-150 schematic](schematic_cai150.gif)

The schematic comes from the `stc_rpncalc` 1.14 repository (GPLv3), in turn
referring to the diyleyuan website.

**Note:** in the schematic's microcontroller symbol, pins `P5.4` and `P5.5`
are mislabeled as `P0.0` and `P0.1`; the net names (`S1`..`S4`, `P5.4`,
`P5.5`, etc.) are correct.

## Verified pinout

| Function | MCU pin |
|---|---|
| LCD HD44780 4-bit data D4..D7 | P2.4..P2.7 (`P2 = nibble << 4`) |
| LCD E / RW / RS | P3.5 / P3.6 / P3.7 |
| Backlight (cathode, active low) | P3.4 (`P3_4 = 0` on) |
| Power latch | P3.2 = 1 on, P3.2 = 0 off |
| Keypad, top row (4 keys) | P3.0, P3.1, P5.4, P5.5 (pressed = 0) |
| Keypad, 4x4 matrix | rows P1.0..P1.3, columns P1.4..P1.7 |
| UART ISP / bootloader | P3.0/RXD (pin 15), P3.1/TXD (pin 16) |
| MCU VCC / GND | pin 12 / pin 14 |
| Programmer supply | 5 V on pin 12, GND on pin 14 |

Physical layout of the 20 keys (indices used by the firmware):

```
[MODE ] [x<>y] [ +- ] [CLx ]
[  7  ] [  8 ] [  9 ] [ / ]
[  4  ] [  5 ] [  6 ] [ * ]
[  1  ] [  2 ] [  3 ] [ - ]
[  0  ] [  . ] [ENTER] [ + ]
```

## UART flashing (stcgal)

Connect a 5 V USB-TTL adapter:

| FTDI | MCU |
|---|---|
| TXD | P3.0/RXD (pin 15) |
| RXD | P3.1/TXD (pin 16) |
| 5 V | pin 12 (VCC) |
| GND | pin 14 (GND) |

Then:

```bash
cd hp35_stc15   # or hp45_stc15 / hp55_stc15
make
~/.local/bin/stcgal -P stc15 -b 230400 -p /dev/ttyUSB0 hp35_stc15.hex
```

`stcgal` prints `Waiting for MCU, please cycle power`: at that point remove
and reapply the 5 V supply. The STC bootloader starts only after the power
cycle.
