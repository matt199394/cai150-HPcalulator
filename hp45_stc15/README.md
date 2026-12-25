# HP-45 original-ROM emulator for CAI-150 (STC IAP15W413AS)

> **ROM non inclusa:** genera localmente `hp45_rom.h` da un dump
> posseduto legalmente con `python3 ../tools/gen_rom_headers.py hp45 --obj ...`
> (vedi [`../ROM.md`](../ROM.md)).


Firmware che fa girare la ROM dell'HP-45 sulla CAI-150 (stesso hardware
della versione HP-35: LCD 16x2 HD44780, tastiera 20 tasti, STC15).

- ROM: 2048 parole (8 banche x 256) da `HP45/cal45.pfl` (listato microcodice
  originale, decodificato XOR 0x55 e assemblato con Nonpareil `uasm`),
  salvata in `hp45_rom.h` (4096 byte in `__code`).
- CPU: core classic HP esteso con 10 registri RAM da 14 cifre e le 3
  istruzioni RAM (`c -> data address`, `c -> data`, `data -> c`).
- Display: stesso formato 15 cifre (registri A/B), riga 2 LCD per stato.

## Compilazione / flash

```bash
cd hp45_stc15
make            # hp45_stc15.hex
make host-test  # test del core su PC
stcgal -P stc15 -b 230400 -p /dev/ttyUSB0 hp45_stc15.hex
```

Dimensioni (SDCC 4.5.0, `--opt-code-size`):

```
ROM/EPROM/FLASH 0x0000..0x2699 = 9882 / 13312 byte (74%)
EXTERNAL RAM    0x0001..0x00fe = 254 / 256 byte
Stack           0xba..0xff (70 byte disponibili)
```

## Tastiera CAI-150

20 tasti fisici; il tasto in alto a sinistra (indice 3) e' **MODE**.
Ogni pressione di MODE avanza il layer (one-shot, si azzera dopo il
tasto successivo):

- **layer 0** = tasti base
- **layer 1** = funzioni scientifiche
- **layer 2** = trig inverse / modi angolari / display / conversioni
- **layer 3** = statistiche / misc

Disposizione fisica:

```
[MODE ] [x<>y] [ +- ] [CLx ]     <- riga alta
[  7  ] [  8 ] [  9 ] [ / ]
[  4  ] [  5 ] [  6 ] [ * ]
[  1  ] [  2 ] [  3 ] [ - ]
[  0  ] [  . ] [ENTER] [ + ]
```

Legenda: `g` = funzione HP-45 "gold" (il firmware invia prima il codice
tasto 0 = gold shift, poi il codice funzione, aspettando ~400 step di CPU
tra i due, come avviene sulla HP-45 premendo gold+key).

### Layer 0 (base)
| Tasto | Funzione |
|---|---|
| MODE | cambia layer |
| x<>y | x<>y |
| +- | CHS |
| CLx | CLX |
| 7 8 9 / 4 5 6 * 1 2 3 - 0 . ENTER + | digiti e operazioni |

### Layer 1 (MODE 1x) — scientifiche
| Tasto | Funzione |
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

### Layer 2 (MODE 2x) — inverse / angoli / display / conversioni
| Tasto | Funzione |
|---|---|
| x<>y | g SIN⁻¹ |
| +- | g COS⁻¹ |
| CLx | g TAN⁻¹ |
| 7 | g DEG |
| 8 | g RAD |
| 9 | g GRD |
| / | g →D.MS |
| 4 | g D.MS→ |
| 5 | FIX (seguito da una cifra 0-9) |
| 6 | g SCI (seguito da una cifra 0-9) |
| * | g CLEAR |
| 1 | g cm/in |
| 2 | g kg/lb |
| 3 | g ltr/gal |

### Layer 3 (MODE 3x) — statistiche / misc
| Tasto | Funzione |
|---|---|
| x<>y | g n! |
| +- | g x̄,s |
| CLx | % |
| / | g Δ% |
| 8 | g Σ− |
| 7 | Σ+ |
| 0 | OFF (spegne la calcolatrice) |

(Le altre posizioni del layer 3 non sono mappate.)

## Note d'uso

- **MODE** e' one-shot a 4 stati: premere MODE n volte e poi il tasto.
  La seconda riga LCD mostra `SHIFT1`, `SHIFT2`, `SHIFT3`; `ERR` in caso di
  errore HP-45 (lampeggio nel calcolatore originale; qui indicato su LCD).
- Le funzioni che richiedono un dato successivo (FIX/SCI + cifra,
  STO/RCL + numero registro 1..9, richiamo aritmetico) vanno completate
  con i tasti digiti, come sull'HP-45.
- **Spegnimento**: MODE 3 volte + `0` (oppure tenere premuto MODE e
  premere 0? no: usare MODE x3 poi 0).
- Al power-on il display mostra `0.00` dopo il boot del microcodice
  (~240 passi di CPU). Aspettare un istante prima di digitare (il ROM
  ignora i tasti durante la primissima routine di accensione, come
  l'originale).
- La precisione/visualizzazione (10 cifre, esponente a 2 cifre, 9 registri
  dati R1..R9) sono quelle originali dell'HP-45: l'emulazione esegue il
  microcodice originale, non un firmware riscritto.

## Verifiche

- `make host-test`: boot `0.00`; `2 ENTER 3 +` = `5.00`; `3 x²` = `9.00`;
  `30 SIN` = `0.50`; `25` + gold √x = `5.00`; `2 ENTER 3` + gold y^x =
  `8.00`; `1.5 EEX 3` = `1.5 03`; `7 STO 1 CLX RCL 1` = `7.00`.
- Core SDCC confrontato stato-per-stato con l'emulatore Python di
  riferimento (235 passi): identico.
- Firmware in `ucsim_51 -t 8052`: boot fino a `0.00` e ricezione tasto
  fisico (7 -> display `7.`).
- Da verificare su hardware reale (flash con stcgal).
