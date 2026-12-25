# HP-55 original-ROM emulator for CAI-150 (STC IAP15W413AS)

> **ROM non inclusa:** genera localmente `hp55_rom.h` da un dump
> posseduto legalmente con `python3 ../tools/gen_rom_headers.py hp55 --obj ...`
> (vedi [`../ROM.md`](../ROM.md)).


Firmware che fa girare la ROM dell'HP-55 sulla CAI-150 (LCD 16x2 HD44780,
tastiera 20 tasti, STC15).

- ROM: 3072 parole (12 banche: gruppo 0 rom 0..7, gruppo 1 rom 0..3) da
  `HP55/cal55.pfl` (decodificata XOR 0x55, assemblata con Nonpareil uasm),
  impacchettata 10 bit in `hp55_rom.h` (3840 B + 1 pad in `__code`).
- CPU: classic HP esteso:
  - `delayed select rom` / `delayed select group` (s3/s8/s11 per return
    tra ROM), JSB e branch applicano `del_rom`/`del_grp`;
  - 30 registri RAM da 14 cifre in BCD impacchettato (7 B/reg);
    indirizzo = `c[12]*10 + c[11]` (memorie .0-.9 = 0..9, 0-9 = 10..19,
    20..29 interne/LASTx/programma);
  - interruttore modo RUN / PRGM / TIMER emulato forzando s3 / s11.
- Display 15 cifre standard classic (registri A/B), riga 2 per stato.

## Compilazione / flash

```bash
cd hp55_stc15
make            # hp55_stc15.hex
make host-test  # test core su PC
stcgal -P stc15 -b 230400 -p /dev/ttyUSB0 hp55_stc15.hex
```

Risultato build:

```
ROM/EPROM/FLASH 0x0000..0x2ad9 = 10970 / 13312 byte (82%)
EXTERNAL RAM    0x0001..0x00fc = 252 / 256 byte
Stack           0xde..0xff (33 byte disponibili)
```

Guida d'uso completa e tabella di tutti i comandi: [`ISTRUZIONI.md`](ISTRUZIONI.md).

## Tastiera (5 layer)

Tasto in alto a sinistra = **MODE**: ogni pressione avanza il layer
(one-shot, si azzera dopo il tasto successivo):
0 base, 1 scientifico, 2 memoria/display/programma/statistiche,
3 conversioni blu (g) + modi angolari, 4 conversioni oro (f) + P→R/L.R. +
cambio modo + OFF.
Le funzioni con prefisso f (gold) o g (blue) inviano prima il keycode 14 o
12 e poi il tasto, con pausa di 400 passi di CPU.

### Layer 0 (base)
[MODE] [x<>y? no: idx0=CLX, idx1=CHS, idx2=EEX]
```
[MODE ] [EEX ] [CHS ] [CLX ]
[  7  ] [  8 ] [  9 ] [ / ]
[  4  ] [  5 ] [  6 ] [ * ]
[  1  ] [  2 ] [  3 ] [ - ]
[  0  ] [  . ] [ENTER] [ + ]
```

### Layer 1 (MODE 1x) — scientifico
| Tasto | Funzione | Tasto | Funzione |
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

### Layer 2 (MODE 2x) — memoria / display / programma / statistiche
| Tasto | Funzione | Tasto | Funzione |
|---|---|---|---|
| CLx (idx0) | GTO | x<>y (idx2) | STO |
| +- (idx1) | RCL | 7 (idx7) | ŷ |
| 8 (idx6) | Σ+ | 9 (idx5) | FIX (+cifra) |
| / (idx4) | SCI (+cifra) | 4 (idx11) | LASTx |
| 5 (idx10) | x̄ (media) | 6 (idx9) | s (dev.std) |
| * (idx8) | Σ− | 1 (idx15) | BST |
| 2 (idx14) | SST | 3 (idx13) | R/S |
| - (idx12) | H.MS+ | 0 (idx19) | H.MS− |
| . (idx18) | x≤y | ENTER (idx17) | x=y |
| + (idx16) | CLR | | |

### Layer 3 (MODE 3x) — conversioni blu (g) + modi angolari
| Tasto | Funzione | Tasto | Funzione |
|---|---|---|---|
| CLx (idx0) | RAD | +- (idx1) | DEG |
| x<>y (idx2) | R→P | / (idx4) | GRD |
| 9 (idx5) | gal→l | 8 (idx6) | ft→m |
| 7 (idx7) | in→mm | * (idx8) | CL.R |
| 6 (idx9) | °F→°C | 5 (idx10) | lbf→N |
| 4 (idx11) | lbm→kg | 3 (idx13) | Btu→J |
| 2 (idx14) | D→R | 1 (idx15) | H→H.MS |

### Layer 4 (MODE 4x) — conversioni oro (f) + extra
| Tasto | Funzione | Tasto | Funzione |
|---|---|---|---|
| CLx (idx0) | ciclo modo RUN→PRGM→TIMER | +- (idx1) | L.R. |
| x<>y (idx2) | P→R | 9 (idx5) | l→gal |
| 8 (idx6) | m→ft | 7 (idx7) | mm→in |
| 6 (idx9) | °C→°F | 5 (idx10) | N→lbf |
| 4 (idx11) | kg→lbm | 3 (idx13) | J→Btu |
| 2 (idx14) | R→D | 1 (idx15) | H.MS→H |
| 0 (idx19) | **OFF** | | |

## Note d'uso
- All'accensione viene mostrato ` HP55 calculator` per ~1,5 s prima che la
  ROM disegni `0.00`; il messaggio resta finche' non arriva il primo
  aggiornamento reale del display.
- Riga 2 LCD: `SHIFT1..4` (layer attivo), `PRGM`/`TIMER` (modo), `ERR`.
- Per ~1 secondo dopo ogni funzione (cifre escluse), la parte sinistra della
  riga 2 mostra il nome breve della funzione eseguita (es. `SIN`, `x^2`,
  `SQRT`, `STO`, `R->P`, `LBM>KG`, `RUN`); premendo MODE o una cifra il
  messaggio si azzera subito. Implementato con contatore a 200 tick del
  Timer0 (~5.24 ms → ~1.05 s), tabella `LABEL[100][8]` in `__code`
  (800 B, flash totale 10839/13312 = 81%).
- Modo: all'accensione RUN. Per programmare: `MODE` ×4 poi `CLx` per
  passare a PRGM; stessa sequenza per TIMER e per tornare a RUN.
- Spegnimento: `MODE` ×4 poi `0`.
- Attendere un attimo dopo l'accensione prima di digitare.
- FIX/SCI vanno seguiti da una cifra 0..9; STO/RCL da una cifra o da
  `.`+cifra per i registri .0-.9.
- Il timer in modo TIMER gira alla velocità della CPU emulata (~50x
  rispetto all'originale).

## Verifiche
- `make host-test`: boot `0.00`; `2 ENTER 3 +` = `5.00`; `9` + g + `x²`
  = `81.00`; `9` + f + `√x` = `3.00`; `30` + f + `tan` = `.58`;
  `1` + g + `sin⁻¹` = `90.00`; `7 STO .1 CLX RCL .1` = `7.00`;
  `1.5 EEX 3` = `1.5 03`.
- Firmware in `ucsim_51 -t 8052`: boot `0.00`, tasto fisico 7 → `7.`;
  MODE + tasto 1 (layer1 SIN) → riga 2 `SIN` (verificato in ucsim).
- Prima versione (senza messaggi funzione) verificata su hardware reale.
  Nuova versione con messaggi pronta per il flash.
