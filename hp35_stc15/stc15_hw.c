/* STC15 (CAI-150) hardware layer.
 * Clock: 11.583 MHz internal oscillator (same as stc_rpncalc firmware).
 */
#include <8051.h>
#include <stdint.h>
#include "stc15_hw.h"

/* STC15 extra SFRs */
__sfr __at (0x91) P1M1;
__sfr __at (0x92) P1M0;
__sfr __at (0x93) P2M1;
__sfr __at (0x94) P2M0;
__sfr __at (0xB1) P3M1;
__sfr __at (0xB2) P3M0;
__sfr __at (0xC8) P5;
__sfr __at (0xC9) P5M1;
__sfr __at (0xCA) P5M0;
__sfr __at (0x8E) AUXR;
__sbit __at (0xCC) P5_4;
__sbit __at (0xCD) P5_5;

#define LCD_E  P3_5
#define LCD_RW P3_6
#define LCD_RS P3_7

/* ------------------------------------------------------------------ */
/* Delays (tuned for 11.583 MHz, 1T 8051)                             */
/* ------------------------------------------------------------------ */
static void delay_us(uint8_t us)
{
    us;
    __asm
        mov  a, dpl
        jz   00002$
    00001$:
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        djnz dpl, 00001$
    00002$:
    __endasm;
}

static void delay_ms(uint8_t ms)
{
    ms;
    __asm
    ms_delay$:
        mov  b, #10
    ms_outer$:
        mov  a, #230
    ms_inner$:
        djnz acc, ms_inner$
        djnz b, ms_outer$
        djnz dpl, ms_delay$
    __endasm;
}

/* ------------------------------------------------------------------ */
/* LCD HD44780 16x2, 4-bit write-only                                 */
/* ------------------------------------------------------------------ */
static void lcd_nibble(uint8_t nib)
{
    P2 = (uint8_t)(nib << 4);
    LCD_E = 1;
    delay_us(2);
    LCD_E = 0;
    delay_us(2);
}

static void lcd_send(uint8_t val, uint8_t rs)
{
    LCD_RS = rs;
    LCD_RW = 0;
    lcd_nibble((uint8_t)(val >> 4));
    lcd_nibble((uint8_t)(val & 0x0F));
    delay_us(60);
}

static void lcd_init(void)
{
    delay_ms(30);
    lcd_nibble(0x03);
    delay_ms(5);
    lcd_nibble(0x03);
    delay_us(150);
    lcd_nibble(0x03);
    delay_us(150);
    lcd_nibble(0x02);       /* 4-bit mode */
    delay_us(150);
    lcd_send(0x28, 0);      /* 4-bit, 2 lines, 5x7 */
    lcd_send(0x0C, 0);      /* display on, cursor off */
    lcd_send(0x06, 0);      /* increment, no shift */
    lcd_send(0x01, 0);      /* clear */
    delay_ms(2);
}

void hw_lcd_write_row(uint8_t row, HW_XDATA const char *buf16)
{
    uint8_t k;
    lcd_send(row ? 0xC0 : 0x80, 0);
    for (k = 0; k < 16; k++) {
        lcd_send((uint8_t)buf16[k], 1);
    }
}

/* ------------------------------------------------------------------ */
/* Keypad scan in Timer0 interrupt every 5 ms                          */
/* ------------------------------------------------------------------ */
static uint8_t keys_raw[5];
static uint8_t keys_stable[5];
static uint8_t keys_cnt[5];

volatile uint8_t key_queue[8];
volatile uint8_t key_head;
volatile uint8_t key_tail;

#pragma nooverlay
void hw_key_scan(void) __using(1)
{
    uint8_t r, j, newly;
    uint8_t nxt;

    /* top row: P3.0, P3.1, P5.4, P5.5 (pressed = low) */
    keys_raw[0] = 0;
    P3M0 |= 0x03;
    P3 &= (uint8_t)~0x03;
    P3 |= 0x03;
    P3M0 &= (uint8_t)~0x03;
    if (!P3_0) keys_raw[0] |= 0x01;
    if (!P3_1) keys_raw[0] |= 0x02;
    if (!P5_4) keys_raw[0] |= 0x04;
    if (!P5_5) keys_raw[0] |= 0x08;

    /* 4x4 matrix: drive one column low, read rows */
    for (r = 0; r < 4; r++) {
        keys_raw[r + 1] = 0;
        for (j = 0; j < 4; j++) {
            P1 = (uint8_t)~(1 << (j + 4));
            if (!(P1 & (1 << r))) keys_raw[r + 1] |= (uint8_t)(1 << j);
            P1 = 0xFF;
        }
    }

    /* debounce: update after 3 equal consecutive scans (15 ms) */
    for (r = 0; r < 5; r++) {
        if (keys_raw[r] == keys_stable[r]) {
            keys_cnt[r] = 0;
            continue;
        }
        if (keys_cnt[r] < 2) {
            keys_cnt[r]++;
            continue;
        }
        keys_cnt[r] = 0;
        newly = (uint8_t)(keys_raw[r] & ~keys_stable[r]);
        keys_stable[r] = keys_raw[r];
        while (newly) {
            uint8_t bit = 0;
            uint8_t m = newly;
            while (!(m & 0x01)) { m >>= 1; bit++; }
            nxt = (uint8_t)((key_head + 1) & 7);
            if (nxt != key_tail) {
                key_queue[key_head] = (uint8_t)(r * 4 + bit);
                key_head = nxt;
            }
            newly &= (uint8_t)~(1 << bit);
        }
    }

    /* SHIFT (idx 3) + 0 (idx 19) held -> power off even if CPU busy */
    if ((keys_stable[0] & 0x08) && (keys_stable[4] & 0x08)) {
        P3_2 = 0;
    }
}

static void timer0_init(void)
{
    /* 5 ms period: 65536 - 11583000/200 = 7621 = 0x1DC5 */
    AUXR |= 0x80;           /* timer 0 runs at FOSC (no /12) */
    TL0 = 0xC5;
    TH0 = 0x1D;
    TF0 = 0;
    TR0 = 1;
    ET0 = 1;
    EA  = 1;
}

/* ------------------------------------------------------------------ */
/* Init / power                                                       */
/* ------------------------------------------------------------------ */
void hw_init(void)
{
    uint8_t i;

    /* keep soft power switch latched on (P3.2 push-pull high) */
    P3M1 &= (uint8_t)~0x04;
    P3M0 |= 0x04;
    P3_2 = 1;

    /* LCD: P2 push-pull data bus, P3.4/3.5/3.6/3.7 push-pull control.
     * P3.4 drives the backlight cathode (active low): keep it on. */
    P2M1 = 0;
    P2M0 = 0xFF;
    P3M1 &= (uint8_t)~0xF0;
    P3M0 |= 0xF0;
    P3_4 = 0;
    LCD_E = 0;
    LCD_RW = 0;
    LCD_RS = 0;
    P2 = 0;

    /* keypad: quasi-bidirectional with pull-ups */
    P1M1 = 0;
    P1M0 = 0;
    P1 = 0xFF;
    P3M1 &= (uint8_t)~0x03;
    P3M0 &= (uint8_t)~0x03;
    P3 |= 0x03;
    P5M1 &= (uint8_t)~0x30;
    P5M0 &= (uint8_t)~0x30;
    P5 |= 0x30;

    key_head = 0;
    key_tail = 0;
    for (i = 0; i < 5; i++) {
        keys_raw[i] = 0;
        keys_stable[i] = 0;
        keys_cnt[i] = 0;
    }

    lcd_init();
    timer0_init();
}

int8_t hw_get_key(void)
{
    uint8_t key;
    if (key_head == key_tail) return -1;
    key = key_queue[key_tail];
    key_tail = (uint8_t)((key_tail + 1) & 7);
    return (int8_t)key;
}

void hw_power_off(void)
{
    P3_2 = 0;
    for (;;) {
    }
}
