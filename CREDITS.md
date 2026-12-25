# Credits and licenses

- **HP-35 / HP-45 / HP-55 cores**: derived from `hp35_lcd.pde` by Pietro
  De Luca (2011), BSD 3-clause license; extended for HP-45 and HP-55.
- **STC15 hardware layer** (`stc15_hw.c/.h`): written for the CAI-150 based
  on the pinout and behavior of the `stc_rpncalc` 1.14 firmware by jjj11x
  (GPLv3).
- **CAI-150 schematic** (`hardware/schematic_cai150.gif`): from
  `stc_rpncalc` 1.14 (GPLv3), in turn referring to the diyleyuan website.
- **CAI-150 photo** (`hardware/cai150_photo.jpg`): from `stc_rpncalc` 1.14
  (GPLv3).
- **HP-35 / HP-45 / HP-55 ROMs**: NOT included in this repository. They are
  copyrighted works of Hewlett-Packard; each user must obtain/produce their
  own dumps within the limits allowed by law and generate them locally with
  `tools/gen_rom_headers.py` (files ignored by git).

The code in this repository is distributed under GNU GPL v3 (see
`LICENSE`), compatible with the BSD license of the original core.
