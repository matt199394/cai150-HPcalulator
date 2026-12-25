# ROM HP-35 / HP-45 / HP-55: copyright e come generarle

## Perché le ROM non sono nel repository

Le ROM (microcodice) delle calcolatrici HP-35, HP-45 e HP-55 sono opere
protette da copyright Hewlett-Packard. Questo repository distribuisce solo
l'emulatore della CPU e il firmware per la CAI-150: **non contiene** né le
ROM né file che le incorporano (header generati, `.hex`/`.ihx` compilati,
dump `.bin`/`.obj`/`.pfl`).

Per compilare occorre generare localmente tre header C:

| Progetto | Header da creare | Dimensione | Contenuto |
|---|---|---|---|
| HP-35 | `hp35_stc15/hp35_rom.h` | 1536 byte | 768 parole x 10 bit, 2 byte/parola |
| HP-45 | `hp45_stc15/hp45_rom.h` | 4096 byte | 2048 parole x 10 bit, 2 byte/parola |
| HP-55 | `hp55_stc15/hp55_rom.h` | 3841 byte | 3072 parole x 10 bit packed MSB-first + 1 pad |

Gli header sono elencati in `.gitignore`: non committarli.

## Formato degli header

### HP-35 e HP-45

Ogni parola da 10 bit occupa due byte: `[2*w]` contiene i 2 bit alti
(valore 0..3), `[2*w+1]` gli 8 bit bassi.

```c
#ifndef HP35_ROM_H
#define HP35_ROM_H
#include <stdint.h>
#ifdef __SDCC
#define HP35_ROM_CODE __code
#else
#define HP35_ROM_CODE
#endif

static const uint8_t HP35_ROM_CODE ROM_HP35[1536] = {
    /* 1536 byte: per ogni parola [top2][low8] */
};
#define HP35_ROM_BYTE(i) (ROM_HP35[(i)])
#endif
```

Per l'HP-45 cambiano solo guardia, macro, nome array e dimensione:
`HP45_ROM_H`, `HP45_ROM_CODE`, `ROM_HP45[4096]`, `HP45_ROM_BYTE(i)`.

### HP-55

Le 3072 parole da 10 bit sono packed in un flusso continuo MSB-first
(3840 byte), più 1 byte di padding finale per il fetch a 16 bit:

```c
#ifndef HP55_ROM_H
#define HP55_ROM_H
#include <stdint.h>
#ifdef __SDCC
#define HP55_ROM_CODE __code
#else
#define HP55_ROM_CODE
#endif

static const uint8_t HP55_ROM_CODE ROM_HP55[3841] = {
    /* 3840 byte packed + 1 byte 0x00 */
};
#endif
```

Formula di decodifica usata dal core (`hp55_core.c`):

```c
idx = w + (w >> 2);
V = (ROM_HP55[idx] << 8) | ROM_HP55[idx + 1];
val = (V >> (6 - ((w & 3) << 1))) & 0x3FF;
```

## Generatore automatico

Lo script `tools/gen_rom_headers.py` converte un dump fornito
dall'utilizzatore nel formato corretto. I file di output predefiniti sono
quelli attesi dai Makefile.

### HP-35

Formati accettati:

- `--pde FILE`: estrae l'array `rom[] = { ... }` da un sorgente tipo
  `hp35_lcd.pde` (già 1536 byte `[top2][low8]`);
- `--unpacked FILE`: binario di 1536 byte nello stesso formato;
- `--obj FILE`: file `.obj` Nonpareil con 768 parole in ottale
  (`aaaa:oooo`).

```bash
python3 tools/gen_rom_headers.py hp35 --pde /percorso/hp35_lcd.pde
# oppure
python3 tools/gen_rom_headers.py hp35 --unpacked /percorso/hp35_rom.bin
# oppure
python3 tools/gen_rom_headers.py hp35 --obj /percorso/35.obj
```

### HP-45

Formati accettati:

- `--obj FILE`: file `.obj` Nonpareil (2048 parole in ottale);
- `--unpacked FILE`: binario 4096 byte (`[top2][low8]`);
- `--packed FILE`: binario packed 10-bit (2560 byte).

```bash
python3 tools/gen_rom_headers.py hp45 --obj /percorso/cal45.obj
# oppure
python3 tools/gen_rom_headers.py hp45 --packed /percorso/cal45_rom_packed10.bin
# oppure
python3 tools/gen_rom_headers.py hp45 --unpacked /percorso/cal45_rom.bin
```

Se si parte dal listato microcodice `.pfl` (XOR `0x55`, header
`NeWe\r<len>\r`), occorre prima decodificarlo e assemblarlo con Nonpareil
`uasm` (con le direttive `.rom` ogni 256 istruzioni) ottenendo un `.obj`,
poi usare `--obj`.

### HP-55

Formati accettati:

- `--obj FILE`: file `.obj` Nonpareil (3072 parole in ottale);
- `--packed FILE`: binario packed 10-bit (3840 byte).

```bash
python3 tools/gen_rom_headers.py hp55 --obj /percorso/cal55.obj
# oppure
python3 tools/gen_rom_headers.py hp55 --packed /percorso/hp55_rom_packed10.bin
```

Per l'HP-55 il generatore accetta anche un file packed da 3841 byte
(ignora il byte di padding e lo rigenera a zero).

### Output personalizzato

Ogni sottocomando accetta `-o/--output` per scrivere l'header altrove:

```bash
python3 tools/gen_rom_headers.py hp45 --obj cal45.obj -o /tmp/hp45_rom.h
```

## Verifica e compilazione

Dopo aver generato gli header:

```bash
cd hp35_stc15      # oppure hp45_stc15 / hp55_stc15
make host-test     # test del core su PC (gcc)
make               # firmware Intel HEX per il flash
```

Se `hpXX_rom.h` manca, il `Makefile` si ferma con un messaggio che ricorda
il comando da eseguire. I test host verificano che il core esegua
correttamente semplici calcoli; se i risultati sono sbagliati, ricontrollare
il formato/orientamento dei byte della ROM.

## Flash sulla CAI-150

Collegare l'adattatore USB-TTL 5 V: TXD → P3.0/RXD (pin 15), RXD →
P3.1/TXD (pin 16), 5 V → pin 12, GND → pin 14.

```bash
cd hp35_stc15      # oppure hp45_stc15 / hp55_stc15
~/.local/bin/stcgal -P stc15 -b 230400 -p /dev/ttyUSB0 hp35_stc15.hex
```

Quando compare `Waiting for MCU, please cycle power:`, togliere e
riapplicare l'alimentazione a 5 V. Esempio per HP-45/HP-55: sostituire il
nome del file con `hp45_stc15.hex` / `hp55_stc15.hex`.

## Nota legale

Usare solo dump di ROM ottenuti legalmente (es. da hardware o supporti di
propria proprietà, secondo le leggi applicabili nel proprio Paese). Questo
repository non fornisce né facilita la distribuzione di materiale protetto
da copyright.
