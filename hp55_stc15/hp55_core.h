/* HP-55 CPU core (classic HP ROM emulation).
 * Based on hp45_core.c / hp35_core.c (Pietro De Luca 2011, BSD license)
 * extended for HP-55:
 *   - 12 ROM banks (group 0: roms 0..7, group 1: roms 0..3), packed 10-bit ROM
 *   - delayed select rom / delayed select group semantics
 *   - 30 RAM registers x 14 digits stored packed BCD (7 bytes/reg)
 *   - c -> data address uses c[12]*10 + c[11]
 *   - mode switch RUN / PRGM / TIMER (forces s3 / s11 like the hardware switch)
 *   - display/register math same as HP-45 (14-digit BCD CPU registers)
 */
#ifndef HP55_CORE_H
#define HP55_CORE_H

#include <stdint.h>

#ifdef __SDCC
#define HP55_XDATA __xdata
#define HP55_IDATA __idata
#define HP55_CODE  __code
#else
#define HP55_XDATA
#define HP55_IDATA
#define HP55_CODE
#endif

/* 16-char display buffer (idata), filled by hp55_core_build_display(). */
extern HP55_IDATA char hp55_disp[16];

/* mode switch */
#define HP55_MODE_RUN   0
#define HP55_MODE_PRGM  1
#define HP55_MODE_TIMER 2

void hp55_core_init(void);
void hp55_core_set_mode(uint8_t mode);
uint8_t hp55_core_get_mode(void);
/* Returns 1 if the key code was accepted (no key pending), 0 otherwise. */
uint8_t hp55_core_press(uint8_t code);
/* Execute one instruction. Returns 1 when the display must be refreshed. */
uint8_t hp55_core_step(void);
/* Fill hp55_disp[16] from registers A and B (HP classic display format). */
void hp55_core_build_display(void);
/* 1 while the ROM is in the error blink loop. */
uint8_t hp55_core_error(void);

#endif
