# Hardware CAI-150

La CAI-150 è una calcolatrice kit basata su **STC IAP15W413AS** (1T 8051,
13 KB flash, 512 B SRAM, clock interno ~11.58 MHz), con display LCD
HD44780 16x2, tastiera a 20 tasti e latch di alimentazione soft.

## Schema elettrico

![Schema elettrico CAI-150](schematic_cai150.gif)

Lo schema è tratto dal repository `stc_rpncalc` 1.14 (GPLv3), a sua volta
riferito al sito diyleyuan.

**Nota:** nel simbolo del microcontrollore dello schema i pin `P5.4` e
`P5.5` sono etichettati per errore come `P0.0` e `P0.1`; i nomi di rete
(`S1`..`S4`, `P5.4`, `P5.5`, ecc.) sono corretti.

## Pinout verificato

| Funzione | Pin MCU |
|---|---|
| LCD HD44780 4-bit dati D4..D7 | P2.4..P2.7 (`P2 = nibble << 4`) |
| LCD E / RW / RS | P3.5 / P3.6 / P3.7 |
| Backlight (catodo, attivo basso) | P3.4 (`P3_4 = 0` acceso) |
| Latch alimentazione | P3.2 = 1 acceso, P3.2 = 0 spento |
| Tastiera, riga alta (4 tasti) | P3.0, P3.1, P5.4, P5.5 (premuto = 0) |
| Tastiera, matrice 4x4 | righe P1.0..P1.3, colonne P1.4..P1.7 |
| UART ISP / bootloader | P3.0/RXD (pin 15), P3.1/TXD (pin 16) |
| VCC / GND MCU | pin 12 / pin 14 |
| Alimentazione programmatore | 5 V sul pin 12, GND sul pin 14 |

Disposizione fisica dei 20 tasti (indici usati dal firmware):

```
[MODE ] [x<>y] [ +- ] [CLx ]
[  7  ] [  8 ] [  9 ] [ / ]
[  4  ] [  5 ] [  6 ] [ * ]
[  1  ] [  2 ] [  3 ] [ - ]
[  0  ] [  . ] [ENTER] [ + ]
```

## Flash via UART (stcgal)

Collegare un adattatore USB-TTL 5 V:

| FTDI | MCU |
|---|---|
| TXD | P3.0/RXD (pin 15) |
| RXD | P3.1/TXD (pin 16) |
| 5 V | pin 12 (VCC) |
| GND | pin 14 (GND) |

Poi:

```bash
cd hp35_stc15   # oppure hp45_stc15 / hp55_stc15
make
~/.local/bin/stcgal -P stc15 -b 230400 -p /dev/ttyUSB0 hp35_stc15.hex
```

`stcgal` mostra `Waiting for MCU, please cycle power`: in quel momento
togliere e riapplicare l'alimentazione a 5 V. Il bootloader STC parte solo
dopo il power cycle.
