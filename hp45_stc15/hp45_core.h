/* HP-45 CPU core (classic HP ROM emulation).
 * Based on hp35_core.c (Pietro De Luca's HP-35 sketch, BSD license)
 * extended with HP-45 features: 8 ROM banks, 10 data RAM registers and
 * the three data-RAM instructions (c -> data address, c -> data, data -> c).
 *
 * Portable C: compiles with SDCC (mcs51) and with a host C compiler.
 */
#ifndef HP45_CORE_H
#define HP45_CORE_H

#include <stdint.h>

#ifdef __SDCC
#define HP45_XDATA __xdata
#define HP45_IDATA __idata
#define HP45_CODE  __code
#else
#define HP45_XDATA
#define HP45_IDATA
#define HP45_CODE
#endif

/* 16-char display buffer, filled by hp45_core_build_display(). */
extern HP45_XDATA char hp45_disp[16];

void hp45_core_init(void);
/* Returns 1 if the key code was accepted (no key pending), 0 otherwise. */
uint8_t hp45_core_press(uint8_t code);
/* Execute one instruction. Returns 1 when the display must be refreshed. */
uint8_t hp45_core_step(void);
/* Fill hp45_disp[16] from registers A and B (HP classic display format). */
void hp45_core_build_display(void);
/* 1 while the ROM is in the error blink loop. */
uint8_t hp45_core_error(void);

#endif
