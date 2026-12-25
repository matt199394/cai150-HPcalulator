/* STC15 (CAI-150) hardware layer: HD44780 LCD, 20-key keypad, power latch.
 * Pinout taken from the stc_rpncalc firmware for the same board:
 *   LCD 1602 4-bit: D4..D7 = P2.4..P2.7, E = P3.5, RW = P3.6, RS = P3.7
 *   Keypad: top row 4 keys on P3.0, P3.1, P5.4, P5.5
 *           4x4 matrix: rows P1.0..P1.3, columns driven on P1.4..P1.7
 *   Power latch: P3.2 = 1 keep on, P3.2 = 0 turn off
 */
#ifndef STC15_HW_H
#define STC15_HW_H

#include <stdint.h>

#ifdef __SDCC
#define HW_XDATA __xdata
#else
#define HW_XDATA
#endif

void hw_init(void);
void hw_delay_ms(uint16_t ms);
void hw_lcd_write_row(uint8_t row, const char *buf16);
/* Returns pressed key index 0..19 (row*4+bit), or -1 if queue is empty. */
int8_t hw_get_key(void);
void hw_key_scan(void) __using(1);
void hw_power_off(void);

/* Key indices (scan order):
 *   0 = top row rightmost (CLx)      1 = +- (sqrt shift)
 *   2 = x<>y (1/x shift)             3 = top row leftmost (SHIFT)
 *   rows 1..4 (indices 4..19) are the 4x4 matrix; bit0 = rightmost column,
 *   physical rows top to bottom:  7 8 9 /   4 5 6 *   1 2 3 -   0 . = +
 */

#endif
