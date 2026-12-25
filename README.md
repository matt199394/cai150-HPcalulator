# CAI-150 HP Calculator — emulatori HP-35 / HP-45 / HP-55

Firmware per la calcolatrice **CAI-150** (STC IAP15W413AS, 1T 8051,
13 KB flash, 512 B SRAM, LCD HD44780 16x2, tastiera 20 tasti) che esegue
il **microcodice originale** delle calcolatrici Hewlett-Packard:

| Modello | Firmware | Documentazione d'uso | ROM richiesta |
|---|---|---|---|
| **HP-35** | [`hp35_stc15/`](hp35_stc15/) | [`hp35_stc15/README.md`](hp35_stc15/README.md) | `hp35_stc15/hp35_rom.h` (1536 B) |
| **HP-45** | [`hp45_stc15/`](hp45_stc15/) | [`hp45_stc15/README.md`](hp45_stc15/README.md) | `hp45_stc15/hp45_rom.h` (4096 B) |
| **HP-55** | [`hp55_stc15/`](hp55_stc15/) | [`hp55_stc15/ISTRUZIONI.md`](hp55_stc15/ISTRUZIONI.md) | `hp55_stc15/hp55_rom.h` (3841 B) |

## ⚠️ ROM non incluse (copyright)

Questo repository **non contiene le ROM HP-35, HP-45 e HP-55** né file
binari/derivati che le incorporano (inclusi firmware `.hex` già compilati).
Le ROM originali Hewlett-Packard sono opere protette da copyright.

I firmware includono solo il **core CPU emulato** e il codice hardware; per
compilare bisogna generare localmente il file header della ROM a partire da
un dump posseduto legalmente. Tutto è spiegato in [`ROM.md`](ROM.md), con lo
script [`tools/gen_rom_headers.py`](tools/gen_rom_headers.py).

Gli header generati (`hp35_rom.h`, `hp45_rom.h`, `hp55_rom.h`) sono già in
`.gitignore`: non vanno committati.

## Hardware CAI-150 e schema elettrico

![Schema elettrico CAI-150](hardware/schematic_cai150.gif)

Pinout, collegamenti FTDI e note sullo schema: [`hardware/README.md`](hardware/README.md).

Riassunto collegamenti:

| Funzione | Pin MCU |
|---|---|
| LCD 16x2 4-bit D4..D7 | P2.4..P2.7 |
| LCD E / RW / RS | P3.5 / P3.6 / P3.7 |
| Backlight (attivo basso) | P3.4 |
| Latch alimentazione | P3.2 |
| Tastiera (4 tasti alti) | P3.0, P3.1, P5.4, P5.5 |
| Tastiera (matrice 4x4) | righe P1.0..P1.3, colonne P1.4..P1.7 |
| UART ISP | P3.0/RXD (pin 15), P3.1/TXD (pin 16) |
| VCC / GND | pin 12 / pin 14 |

## Requisiti

- **SDCC 4.5.0** (`sdcc`, testato con `--opt-code-size`)
- **make**, **gcc** (per i test host del core)
- **stcgal** 1.10 (`~/.local/bin/stcgal` o nel PATH)
- Adattatore USB-TTL 5 V per il flash UART (TX/RX/GND/5V)

## Avvio rapido

```bash
git clone https://github.com/matt199394/cai150-HPcalulator.git
cd cai150-HPcalulator

# 1) Genera gli header ROM dai propri file (vedere ROM.md per i formati).
#    Esempi:
python3 tools/gen_rom_headers.py hp35 --pde /percorso/hp35_lcd.pde
python3 tools/gen_rom_headers.py hp45 --obj /percorso/cal45.obj
python3 tools/gen_rom_headers.py hp55 --obj /percorso/cal55.obj

# 2) Compila e verifica il core su PC
cd hp35_stc15          # oppure hp45_stc15 / hp55_stc15
make host-test
make                   # produce hpXX_stc15.hex

# 3) Flash sulla CAI-150 (poi power-cycle quando richiesto)
~/.local/bin/stcgal -P stc15 -b 230400 -p /dev/ttyUSB0 hp35_stc15.hex
```

`stcgal` mostra `Waiting for MCU, please cycle power`: in quel momento
staccare e riattaccare l'alimentazione a 5 V (pin 12). Il bootloader STC
parte solo con un power cycle.

## Comandi e uso

- **HP-35**: [`hp35_stc15/README.md`](hp35_stc15/README.md) — mappatura
  SHIFT/ARC, 20 tasti, esempi.
- **HP-45**: [`hp45_stc15/README.md`](hp45_stc15/README.md) — 4 layer
  MODE, 58 funzioni, tabelle per layer.
- **HP-55**: [`hp55_stc15/ISTRUZIONI.md`](hp55_stc15/ISTRUZIONI.md) —
  istruzioni complete, 5 layer, tabella di tutti i comandi (84 voci),
  programmazione, statistiche, conversioni, TIMER, splash di avvio.

## Struttura del repository

```
.
├── README.md
├── ROM.md                  # copyright, formati ROM e generazione header
├── LICENSE                 # GNU GPL v3
├── CREDITS.md              # attribuzioni e licenze componenti
├── .gitignore              # esclude header ROM generati e artefatti build
├── hardware/
│   ├── README.md           # pinout, collegamenti, flash
│   └── schematic_cai150.gif
├── tools/
│   └── gen_rom_headers.py  # generatore hpXX_rom.h da dump utente
├── hp35_stc15/             # firmware HP-35
├── hp45_stc15/             # firmware HP-45
└── hp55_stc15/             # firmware HP-55
```

Ogni firmware contiene:

- `*_core.c/.h` — CPU classic HP emulata (portabile host + SDCC);
- `main.c` — mappatura tastiera CAI-150, gestione layer, LCD e messaggi;
- `stc15_hw.c/.h` — LCD HD44780 4-bit, scansione tastiera con Timer0,
  backlight e latch alimentazione;
- `host_test.c` — test del core su PC;
- `Makefile` — build SDCC e `host-test`.

## Note tecniche

- Il timer/clock del MCU gira a ~11 MHz (invece dei ~196 kHz originali
  dell'HP-55): il modo TIMER dell'HP-55 scorre ~50 volte più veloce.
- La tastiera usa Timer0 ogni ~5 ms con debounce a 3 letture e coda di 8
  tasti; le funzioni con prefisso `f`/`g` vengono inviate con pausa di 400
  passi di CPU.
- L'ISR di Timer0 deve stare nello stesso file di `main()` per SDCC.

## Licenza e crediti

Codice distribuito sotto **GNU GPL v3** (vedi [`LICENSE`](LICENSE)).
Il core HP originale deriva da `hp35_lcd.pde` di Pietro De Luca (BSD
3-clause); dettagli in [`CREDITS.md`](CREDITS.md).
