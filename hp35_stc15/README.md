# HP-35 original-ROM emulator for CAI-150 (STC IAP15W413AS)

> **ROM non inclusa:** genera localmente `hp35_rom.h` da un dump
> posseduto legalmente con `python3 ../tools/gen_rom_headers.py hp35 --pde ...`
> (vedi [`../ROM.md`](../ROM.md)).


Firmware che fa girare la ROM originale dell'HP-35 sulla calcolatrice
CAI-150 (la stessa su cui gira `stc_rpncalc`), usando LCD 16x2 e tastiera
20 tasti già presenti sulla scheda.

## Hardware

| Risorsa | Collegamento (come in `stc_rpncalc`) |
|---|---|
| MCU | STC IAP15W413AS, 1T 8051, 13 KB flash, 512 B SRAM, 11.583 MHz |
| LCD HD44780 16x2 (4 bit) | D4..D7 = P2.4..P2.7, E = P3.5, RW = P3.6, RS = P3.7 |
| Tastiera, riga alta (4 tasti) | P3.0, P3.1, P5.4, P5.5 (premuto = basso) |
| Tastiera, matrice 4x4 | righe P1.0..P1.3, colonne pilotate su P1.4..P1.7 |
| Latch alimentazione | P3.2 = 1 acceso, P3.2 = 0 spento |

Scansione tastiera: Timer0 ogni 5 ms (ricarica 0x1DC5, `AUXR |= 0x80`),
debounce su 3 letture consecutive (15 ms).

## Mappatura tasti (fisica CAI-150 -> HP-35)

Disposizione fisica dei 20 tasti:

```
[SHIFT] [x<>y] [ +- ] [CLx]
[  7  ] [  8 ] [  9 ] [ / ]
[  4  ] [  5 ] [  6 ] [ * ]
[  1  ] [  2 ] [  3 ] [ - ]
[  0  ] [  . ] [ENTER] [ + ]
```

| Tasto | Base | Con SHIFT |
|---|---|---|
| SHIFT (in alto a sinistra) | attiva layer | — |
| x<>y | x<>y | 1/x |
| +- | CHS | sqrt(x) |
| CLx | CLX | CLR (clear totale) |
| 7 | 7 | x^y |
| 8 | 8 | ln |
| 9 | 9 | log |
| / | / | pi greco |
| 4 | 4 | R↓ |
| 5 | 5 | e^x |
| 6 | 6 | — |
| * | * | — |
| 1 | 1 | sin |
| 2 | 2 | cos |
| 3 | 3 | tan |
| - | - | ARC (prefisso per sin/cos/tan inverse) |
| 0 | 0 | OFF (spegne la calcolatrice) |
| . | . | STO |
| ENTER | ENTER | RCL |
| + | + | EEX |

Note:
- SHIFT e' "one-shot": si disattiva dopo il tasto successivo.
- ARC e' un prefisso: premere `SHIFT` + `-`, poi `SHIFT` + `1/2/3` per
  arcsin/arccos/arctan.
- Con SHIFT premuto la seconda riga LCD mostra `SHIFT`, `ARC` o `ERR`
  (al posto dei LED della HC-35).
- Spegnimento: `SHIFT` + `0` (anche tenendoli premuti insieme).
- Rispetto alle etichette stampate sul tasto `stc_rpncalc`: `+` con SHIFT
  fa EEX (HP-35 non ha LASTx) e `6` con SHIFT non ha funzione (HP-35 non
  ha 10^x).

## Compilazione

Prerequisiti: `sdcc` (4.5.0 testato) e `make`.

```bash
cd hp35_stc15
make            # produce hp35_stc15.hex (Intel HEX)
make host-test  # test del core su PC (gcc)
```

Risultato verificato (SDCC 4.5.0, `--opt-code-size`):

```
ROM/EPROM/FLASH 0x0000..0x1b37 = 6968 / 13312 byte  (52%)
EXTERNAL RAM    0x0001..0x00cc = 204 / 256 byte
Stack: 0x70..0xff (144 byte disponibili)
```

## Flash sulla CAI-150

Stessa procedura di `stc_rpncalc` (UART del microcontroller: pin 15 RX,
pin 16 TX; GND a P1):

```bash
stcgal -P stc15 -b 230400 hp35_stc15.hex
```

(Il file .ihx e' equivalente; il firmware `stc_rpncalc` resta recuperabile
dalle release GitHub di jjj11x/stc_rpncalc.)

## Struttura

- `hp35_core.c/.h` — CPU HP-35 emulata (port fedele di `hp35_lcd.pde` /
  `hp35_emulator.py`), compilabile anche su host.
- `hp35_rom.h` — ROM originale (768 parole x 10 bit = 1536 byte in `__code`).
- `stc15_hw.c/.h` — LCD HD44780, scansione tastiera con Timer0, latch power.
- `main.c` — mappatura tasti, status LCD, loop principale.
- `host_test.c` — test del core su PC (stessa sequenza di
  `hp35_emulator.py --test`).

## Verifiche eseguite

- `make host-test`: sequenza `2.02`, `LN`, `e^x` produce
  `' 0.' -> ' 2.02' -> ' .7030975114' -> ' 2.02'`, identico all'emulatore
  Python.
- Core compilato con SDCC eseguito in `ucsim_51`: stato interno (registri
  A..T, status, P, PC, carry) confrontato stato-per-stato con
  `hp35_emulator.py` su una sequenza di 43 tasti (aritmetica, stack,
  memoria, trig, log, exp, power, EEX, sqrt, 1/x, CHS, CLR/CLX): sempre
  identico.
- Firmware completo in `ucsim_51`: boot fino a display `' 0.'`, scrittura
  LCD e ricezione tasti dal buffer tastiera verificate.
- Firmware flashato su hardware reale (stcgal, IAP15W413AS, UID
  F562C3E6079937): boot con display `0.`, retroilluminazione accesa,
  tastiera e tutti gli esempi (2.02 ln e^x, 7 ENTER 2 +, sqrt, 1/x,
  arcsin, x^y, EEX, STO/RCL, OFF) verificati funzionanti.

Note per il port su STC15:
- l'ISR del Timer0 deve stare nello stesso file di `main()` (SDCC genera
  il vettore d'interrupt solo lì) e usare `__using(1)` insieme alla
  funzione `hw_key_scan()` chiamata;
- la retroilluminazione LCD è pilotata da `P3.4` (catodo, attiva bassa):
  `P3_4 = 0` con P3.4..P3.7 push-pull.
