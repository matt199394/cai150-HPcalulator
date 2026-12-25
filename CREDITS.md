# Crediti e licenze

- **Core HP-35 / HP-45 / HP-55**: derivato da `hp35_lcd.pde` di Pietro De
  Luca (2011), licenza BSD 3-clause; esteso per HP-45 e HP-55.
- **Layer hardware STC15** (`stc15_hw.c/.h`): scritto per la CAI-150 sulla
  base del pinout e del comportamento del firmware `stc_rpncalc` 1.14 di
  jjj11x (GPLv3).
- **Schema elettrico CAI-150** (`hardware/schematic_cai150.gif`): tratto da
  `stc_rpncalc` 1.14 (GPLv3), a sua volta riferito al sito diyleyuan.
- **ROM HP-35 / HP-45 / HP-55**: NON incluse in questo repository. Sono
  opere protette da copyright Hewlett-Packard; ogni utilizzatore deve
  procurarsi/produrre i propri dump nei limiti consentiti dalla legge e
  generarli localmente con `tools/gen_rom_headers.py` (file ignorati da git).

Il codice di questo repository è distribuito sotto GNU GPL v3 (vedi
`LICENSE`), compatibile con la licenza BSD del core originale.
