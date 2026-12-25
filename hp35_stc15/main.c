/* HP-35 original-ROM emulator for the CAI-150 calculator
 * (STC IAP15W413AS, HD44780 16x2 LCD, 20-key keypad).
 *
 * CPU core: hp35_core.c (HP-35 ROM by Pietro De Luca, BSD license)
 * Hardware: stc15_hw.c (CAI-150 pinout from stc_rpncalc firmware)
 */
#include <8051.h>
#include <stdint.h>
#include "hp35_core.h"
#include "stc15_hw.h"

#define KEY_LOCAL_NONE  255
#define KEY_LOCAL_SHIFT 255
#define KEY_LOCAL_OFF   254

/* Key index -> HP-35 ROM key code.
 * Physical layout of the CAI-150 (see stc15_hw.h):
 *   top row: [SHIFT] [x<>y] [+-] [CLx]
 *   matrix:   7 8 9 /     4 5 6 *     1 2 3 -     0 . ENTER +
 * Scan indices:
 *   top:  0=CLx, 1=+-, 2=x<>y, 3=SHIFT
 *   rows: 4=/,5=9,6=8,7=7 | 8=*,9=6,10=5,11=4 | 12=-,13=3,14=2,15=1
 *         16=+,17=ENTER,18=.,19=0
 */
static const __code uint8_t KEY_BASE[20] = {
    /* top row: CLx, +- (CHS), x<>y, SHIFT */
    56, 59, 12, KEY_LOCAL_SHIFT,
    /* row 1: /  9  8  7 */
    38, 50, 51, 52,
    /* row 2: *  6  5  4 */
    30, 18, 19, 20,
    /* row 3: -  3  2  1 */
    54, 26, 27, 28,
    /* row 4: +  ENTER  .  0 */
    22, 62, 35, 36
};

static const __code uint8_t KEY_SHIFT[20] = {
    /* top row: CLR, sqrt, 1/x, SHIFT */
    0, 46, 14, KEY_LOCAL_SHIFT,
    /* row 1: pi  log  ln  y^x */
    34, 4, 3, 6,
    /* row 2: -   -   e^x  Rdn */
    KEY_LOCAL_NONE, KEY_LOCAL_NONE, 2, 11,
    /* row 3: ARC  tan  cos  sin */
    44, 40, 42, 43,
    /* row 4: EEX  RCL  STO  OFF */
    58, 8, 10, KEY_LOCAL_OFF
};

static __xdata char disp_shadow[16];
static __xdata char status_shadow[16];
static __xdata char status_buf[16];

static uint8_t shift_active;
static uint8_t arc_pending;
static uint8_t status_dirty;
static uint8_t disp_dirty;
static uint8_t pending_key;
static uint8_t pending_valid;
static uint8_t last_error;

static uint8_t row_differs(__xdata const char *a, __xdata const char *b)
{
    uint8_t k;
    for (k = 0; k < 16; k++) {
        if (a[k] != b[k]) return 1;
    }
    return 0;
}

static void copy16(__xdata char *dst, __xdata const char *src)
{
    uint8_t k;
    for (k = 0; k < 16; k++) dst[k] = src[k];
}

static void handle_key(uint8_t idx)
{
    uint8_t code;

    if (idx == 3) {
        /* SHIFT: local layer toggle */
        shift_active = !shift_active;
        status_dirty = 1;
        return;
    }

    code = shift_active ? KEY_SHIFT[idx] : KEY_BASE[idx];
    if (shift_active) {
        shift_active = 0;
        status_dirty = 1;
    }

    if (code == KEY_LOCAL_OFF) {
        hw_power_off();
    }
    if (code == KEY_LOCAL_NONE || code == KEY_LOCAL_SHIFT) {
        return;
    }

    /* ARC is a prefix: remember it for the status line */
    arc_pending = (code == 44) ? 1 : 0;
    status_dirty = 1;

    if (hp35_core_press(code)) {
        pending_valid = 0;
    } else {
        pending_key = code;
        pending_valid = 1;
    }
}

static void build_status(void)
{
    uint8_t k;
    for (k = 0; k < 16; k++) status_buf[k] = ' ';
    if (shift_active) {
        status_buf[0] = 'S'; status_buf[1] = 'H'; status_buf[2] = 'I';
        status_buf[3] = 'F'; status_buf[4] = 'T';
    }
    if (arc_pending) {
        status_buf[6] = 'A'; status_buf[7] = 'R'; status_buf[8] = 'C';
    }
    if (hp35_core_error()) {
        status_buf[10] = 'E'; status_buf[11] = 'R'; status_buf[12] = 'R';
    }
}

void timer0_isr(void) __interrupt(1) __using(1)
{
    hw_key_scan();
}

int main(void)
{
    uint8_t k;

    hw_init();
    hp35_core_init();

    for (k = 0; k < 16; k++) {
        disp_shadow[k] = ' ';
        status_shadow[k] = ' ';
    }
    hw_lcd_write_row(0, disp_shadow);
    hw_lcd_write_row(1, status_shadow);

    shift_active = 0;
    arc_pending = 0;
    status_dirty = 1;
    disp_dirty = 1;
    pending_valid = 0;
    last_error = 0;

    for (;;) {
        int8_t key;

        /* pending key waiting to be consumed by the HP-35 ROM */
        if (!pending_valid) {
            key = hw_get_key();
            if (key >= 0) {
                handle_key((uint8_t)key);
            }
        }
        if (pending_valid && hp35_core_press(pending_key)) {
            pending_valid = 0;
        }

        /* one HP-35 instruction */
        if (hp35_core_step()) {
            disp_dirty = 1;
        }

        if (disp_dirty) {
            hp35_core_build_display();
            if (row_differs(hp35_disp, disp_shadow)) {
                copy16(disp_shadow, hp35_disp);
                hw_lcd_write_row(0, disp_shadow);
            }
            disp_dirty = 0;
        }

        if (hp35_core_error() != last_error) {
            last_error = hp35_core_error();
            status_dirty = 1;
        }
        if (status_dirty) {
            build_status();
            if (row_differs(status_buf, status_shadow)) {
                copy16(status_shadow, status_buf);
                hw_lcd_write_row(1, status_shadow);
            }
            status_dirty = 0;
        }
    }
}
