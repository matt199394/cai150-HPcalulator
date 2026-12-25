/* HP-35 CPU core (original ROM emulation).
 * Ported from hp35_lcd.pde by Pietro De Luca (2011), BSD license,
 * and from hp35_emulator.py / hp35_hc35_bluepill.ino of this project.
 *
 * Portable C: compiles with SDCC (mcs51) and with a host C compiler.
 */
#ifndef HP35_CORE_H
#define HP35_CORE_H

#include <stdint.h>

#ifdef __SDCC
#define HP35_XDATA __xdata
#define HP35_CODE  __code
#else
#define HP35_XDATA
#define HP35_CODE
#endif

/* 16-char display buffer, filled by hp35_core_build_display(). */
extern HP35_XDATA char hp35_disp[16];

void hp35_core_init(void);
/* Returns 1 if the key was accepted (no key pending), 0 otherwise. */
uint8_t hp35_core_press(uint8_t code);
/* Execute one instruction. Returns 1 when the display must be refreshed. */
uint8_t hp35_core_step(void);
/* Fill hp35_disp[16] from registers A and B (HP-35 display format). */
void hp35_core_build_display(void);
/* 1 while the ROM is in the error address (pc==191, bank 0). */
uint8_t hp35_core_error(void);

#endif
