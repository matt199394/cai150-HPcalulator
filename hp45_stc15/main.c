/* HP-45 original-ROM emulator for the CAI-150 calculator
 * (STC IAP15W413AS, HD44780 16x2 LCD, 20-key keypad).
 *
 * CPU/ROM core: hp45_core.c + hp45_rom.h (HP-45 microcode from HP45/cal45.pfl)
 * Hardware: stc15_hw.c (CAI-150 pinout from stc_rpncalc firmware)
 *
 * Key mapping: the HP-45 has 35 keys (34 functions + gold shift) with 24
 * gold functions = 58 functions, while the CAI-150 has 20 keys.
 * One key (top-left, index 3) is MODE and cycles through 4 one-shot layers:
 *   layer 0: base keys
 *   layer 1: scientific functions
 *   layer 2: inverse trig / angle modes / display / conversions
 *   layer 3: statistics / misc
 * A function marked 0x80|code in KEYMAP is an HP-45 "gold" function:
 * the firmware sends HP-45 keycode 0 (gold shift) then the key code,
 * waiting a short gap between the two.
 */
#include <8051.h>
#include <stdint.h>
#include "hp45_core.h"
#include "stc15_hw.h"

#define KEY_NONE  0xFF
#define MODE_KEY  3
#define GOLD_FLAG 0x80
#define KEY_OFF   0xFE

/* Physical keys (scan order):
 *   top:  0=CLx 1=+- 2=x<>y 3=MODE
 *   rows: 4=/ 5=9 6=8 7=7 | 8=* 9=6 10=5 11=4 | 12=- 13=3 14=2 15=1
 *         16=+ 17=ENTER 18=. 19=0
 * HP-45 keycodes:
 *   0=gold shift, 2=FIX, 3=e^x, 4=ln, 6=1/x, 8=%, 10=RCL, 11=STO, 12=Rdn,
 *   14=x<>y, 18=6, 19=5, 20=4, 22=+, 26=3, 27=2, 28=1, 30=*, 34=Sigma+,
 *   35=., 36=0, 38=/, 40=tan, 42=cos, 43=sin, 44=P->R, 46=x^2, 50=9, 51=8,
 *   52=7, 54=-, 56=CLX, 58=EEX, 59=CHS, 62=ENTER.
 */
static const __code uint8_t KEYMAP[4][20] = {
    /* layer 0: base */
    {
        56, 59, 14, KEY_NONE,          /* CLX, CHS, x<>y, MODE */
        38, 50, 51, 52,                /* /, 9, 8, 7 */
        30, 18, 19, 20,                /* *, 6, 5, 4 */
        54, 26, 27, 28,                /* -, 3, 2, 1 */
        22, 62, 35, 36                 /* +, ENTER, ., 0 */
    },
    /* layer 1: scientific */
    {
        46, GOLD_FLAG | 46, 6, KEY_NONE,   /* x^2, sqrt(x), 1/x, MODE */
        GOLD_FLAG | 35, GOLD_FLAG | 4, 4, GOLD_FLAG | 6, /* pi, log, ln, y^x */
        GOLD_FLAG | 44, GOLD_FLAG | 3, 3, 44,            /* ->R, 10^x, e^x, ->P */
        12, 40, 42, 43,                /* Rdn, tan, cos, sin */
        GOLD_FLAG | 36, 58, 10, 11     /* LASTx, EEX, RCL, STO */
    },
    /* layer 2: inverse trig / angle / display / conversions */
    {
        GOLD_FLAG | 40, GOLD_FLAG | 42, GOLD_FLAG | 43, KEY_NONE, /* tan-1, cos-1, sin-1, MODE */
        GOLD_FLAG | 11, GOLD_FLAG | 58, GOLD_FLAG | 59, GOLD_FLAG | 62, /* ->D.MS, GRD, RAD, DEG */
        GOLD_FLAG | 56, GOLD_FLAG | 2, 2, GOLD_FLAG | 10, /* CLEAR, SCI, FIX, D.MS-> */
        KEY_NONE, GOLD_FLAG | 50, GOLD_FLAG | 51, GOLD_FLAG | 52, /* -, ltr/gal, kg/lb, cm/in */
        KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE
    },
    /* layer 3: statistics / misc */
    {
        8, GOLD_FLAG | 12, GOLD_FLAG | 14, KEY_NONE, /* %, mean/s, n!, MODE */
        GOLD_FLAG | 8, KEY_NONE, GOLD_FLAG | 34, 34, /* delta%, -, Sigma-, Sigma+ */
        KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE,
        KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE,
        KEY_NONE, KEY_NONE, KEY_NONE, KEY_OFF   /* layer3: 0 = OFF */
    }
};

/* idata buffers: xdata is already 254/256 used by core (see hp45_core.c) */
static __idata char disp_shadow[16];
static __idata char status_shadow[16];
static __idata char status_buf[16];

static uint8_t layer;
static uint8_t status_dirty;
static uint8_t disp_dirty;
static uint8_t last_error;

/* queue of HP-45 keycodes to send to the CPU core */
static uint8_t rom_q[8];
static uint8_t rq_head;
static uint8_t rq_tail;
static uint16_t key_gap;
#define KEY_GAP_STEPS 400

/* SDCC generates the Timer0 interrupt vector only for ISRs defined in the
 * same file as main(), so the ISR lives here (like in stc_rpncalc). */
void timer0_isr(void) __interrupt(1) __using(1)
{
    hw_key_scan();
}

static void q_push(uint8_t code)
{
    uint8_t nxt = (uint8_t)((rq_head + 1) & 7);
    if (nxt != rq_tail) {
        rom_q[rq_head] = code;
        rq_head = nxt;
    }
}

static void build_status(void)
{
    uint8_t k;
    for (k = 0; k < 16; k++) status_buf[k] = ' ';
    if (layer) {
        status_buf[0] = 'S'; status_buf[1] = 'H'; status_buf[2] = 'I';
        status_buf[3] = 'F'; status_buf[4] = 'T';
        status_buf[5] = (char)('0' + layer);
    }
    if (hp45_core_error()) {
        status_buf[8] = 'E'; status_buf[9] = 'R'; status_buf[10] = 'R';
    }
}

static void handle_physical_key(uint8_t idx)
{
    uint8_t code;

    if (idx == MODE_KEY) {
        layer = (uint8_t)((layer + 1) & 3);
        status_dirty = 1;
        return;
    }

    code = KEYMAP[layer][idx];
    if (layer) {
        layer = 0;
        status_dirty = 1;
    }
    if (code == KEY_NONE) return;
    if (code == KEY_OFF) {
        hw_power_off();
    }

    if (code & GOLD_FLAG) {
        q_push(0);                      /* HP-45 gold shift keycode */
        q_push((uint8_t)(code & 0x7F));
    } else {
        q_push(code);
    }
}

int main(void)
{
    uint8_t k;
    int8_t key;

    hw_init();
    hp45_core_init();

    for (k = 0; k < 16; k++) {
        disp_shadow[k] = ' ';
        status_shadow[k] = ' ';
    }
    hw_lcd_write_row(0, disp_shadow);
    hw_lcd_write_row(1, status_shadow);

    layer = 0;
    status_dirty = 1;
    disp_dirty = 0;
    last_error = 0;
    rq_head = 0;
    rq_tail = 0;
    key_gap = 0;

    for (;;) {
        /* physical keypad events from the Timer0 ISR queue */
        key = hw_get_key();
        if (key >= 0) {
            handle_physical_key((uint8_t)key);
        }

        /* send next queued HP-45 keycode, with a gap between shift and key */
        if (rq_tail != rq_head) {
            if (key_gap == 0) {
                if (hp45_core_press(rom_q[rq_tail])) {
                    rq_tail = (uint8_t)((rq_tail + 1) & 7);
                    key_gap = KEY_GAP_STEPS;
                }
            }
        }
        if (key_gap) key_gap--;

        /* one HP-45 instruction */
        if (hp45_core_step()) {
            disp_dirty = 1;
        }

        if (disp_dirty) {
            uint8_t diff = 0;
            hp45_core_build_display();
            for (k = 0; k < 16; k++) {
                if (hp45_disp[k] != disp_shadow[k]) { diff = 1; break; }
            }
            if (diff) {
                for (k = 0; k < 16; k++) disp_shadow[k] = hp45_disp[k];
                hw_lcd_write_row(0, hp45_disp);
            }
            disp_dirty = 0;
        }

        if (hp45_core_error() != last_error) {
            last_error = hp45_core_error();
            status_dirty = 1;
        }
        if (status_dirty) {
            uint8_t diff = 0;
            build_status();
            for (k = 0; k < 16; k++) {
                if (status_buf[k] != status_shadow[k]) { diff = 1; break; }
            }
            if (diff) {
                for (k = 0; k < 16; k++) status_shadow[k] = status_buf[k];
                hw_lcd_write_row(1, status_shadow);
            }
            status_dirty = 0;
        }
    }
}
