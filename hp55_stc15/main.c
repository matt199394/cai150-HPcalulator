/* HP-55 original-ROM emulator for the CAI-150 calculator
 * (STC IAP15W413AS, HD44780 16x2 LCD, 20-key keypad).
 *
 * CPU/ROM core: hp55_core.c + hp55_rom.h (HP-55 microcode from HP55/cal55.pfl)
 * Hardware: stc15_hw.c (CAI-150 pinout from stc_rpncalc firmware)
 *
 * Key mapping: the HP-55 has 33 function keys + two prefix keys (f gold,
 * g blue) = 82 functions; the CAI-150 has 20 keys.
 * Top-left key (index 3) is MODE and cycles 5 one-shot layers:
 *   layer 0: base (digits, arithmetic, CLX/CHS/EEX/ENTER)
 *   layer 1: scientific
 *   layer 2: memory / display / program / stats / angle arithmetic
 *   layer 3: blue conversions (English->metric) + angle modes
 *   layer 4: gold conversions (metric->English) + P->R / L.R. / mode switch / OFF
 *
 * KEYMAP encoding:
 *   0..62        direct HP-55 keycode
 *   0x80 | code  f-prefixed (send keycode 14 = f, then code)
 *   0x40 | code  g-prefixed (send keycode 12 = g, then code)
 *   0xFC         local OFF (power latch)
 *   0xFD         local mode switch cycle RUN -> PRGM -> TIMER
 */
#include <8051.h>
#include <stdint.h>
#include "hp55_core.h"
#include "stc15_hw.h"

#define KEY_NONE   0xFF
#define KEY_OFF    0xFC
#define KEY_MODESW 0xFD
#define FLAG_F     0x80
#define FLAG_G     0x40
#define MODE_KEY   3

static const __code uint8_t KEYMAP[5][20] = {
    /* layer 0: base */
    {
        56, 59, 58, KEY_NONE,          /* CLX, CHS, EEX, MODE */
        38, 50, 51, 52,                /* /, 9, 8, 7 */
        30, 18, 19, 20,                /* *, 6, 5, 4 */
        54, 26, 27, 28,                /* -, 3, 2, 1 */
        22, 62, 35, 36                 /* +, ENTER, ., 0 */
    },
    /* layer 1: scientific */
    {
        4, 3, 44, KEY_NONE,            /* y^x, 1/x, x<>y, MODE */
        FLAG_G | 43, FLAG_G | 44, FLAG_F | 43, FLAG_F | 44, /* 10^x, e^x, log, ln */
        FLAG_F | 35, FLAG_F | 58, FLAG_G | 59, FLAG_F | 59, /* pi, n!, x^2, sqrt(x) */
        FLAG_G | 4, FLAG_F | 2, FLAG_F | 3, FLAG_F | 4,     /* sin-1, tan, cos, sin */
        2, 43, FLAG_G | 2, FLAG_G | 3                       /* %, Rdn, tan-1, cos-1 */
    },
    /* layer 2: memory / display / program / stats / angle arithmetic */
    {
        8, 10, 11, KEY_NONE,           /* GTO, RCL, STO, MODE */
        FLAG_F | 42, 42, 6, 46,        /* SCI, FIX, Sigma+, y-hat */
        FLAG_F | 6, FLAG_G | 11, FLAG_F | 11, FLAG_F | 10, /* Sigma-, s, mean, LASTx */
        FLAG_F | 62, 34, 40, 0,        /* H.MS+, R/S, SST, BST */
        FLAG_F | 56, FLAG_G | 8, FLAG_F | 8, FLAG_G | 62   /* CLR, x=y, x<=y, H.MS- */
    },
    /* layer 3: blue (g) English->metric conversions + angle modes */
    {
        FLAG_F | 22, FLAG_F | 54, FLAG_G | 36, KEY_NONE, /* RAD, DEG, R->P, MODE */
        FLAG_F | 30, FLAG_G | 50, FLAG_G | 51, FLAG_G | 52, /* GRD, gal->l, ft->m, in->mm */
        FLAG_G | 56, FLAG_G | 18, FLAG_G | 19, FLAG_G | 20, /* CL.R, F->C, lbf->N, lbm->kg */
        KEY_NONE, FLAG_G | 26, FLAG_G | 27, FLAG_G | 28,   /* -, Btu->J, D->R, H->H.MS */
        KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE
    },
    /* layer 4: gold (f) metric->English conversions + P->R / L.R. / mode / OFF */
    {
        KEY_MODESW, FLAG_F | 46, FLAG_F | 36, KEY_NONE, /* mode sw, L.R., P->R, MODE */
        KEY_NONE, FLAG_F | 50, FLAG_F | 51, FLAG_F | 52,   /* -, l->gal, m->ft, mm->in */
        KEY_NONE, FLAG_F | 18, FLAG_F | 19, FLAG_F | 20,   /* -, C->F, N->lbf, kg->lbm */
        KEY_NONE, FLAG_F | 26, FLAG_F | 27, FLAG_F | 28,   /* -, J->Btu, R->D, H.MS->H */
        KEY_NONE, KEY_NONE, KEY_NONE, KEY_OFF              /* OFF on 0 */
    }
};

/* Short labels shown on LCD row 2 for ~1 s after a function key.
 * Same [layer][physical key index] layout as KEYMAP. Max 7 chars. */
static const __code char LABEL[100][8] = {
    /* layer 0: base */
    "CLX", "CHS", "EEX", "",
    "/", "", "", "",
    "*", "", "", "",
    "-", "", "", "",
    "+", "ENTER", ".", "",
    /* layer 1: scientific */
    "y^x", "1/x", "x<>y", "",
    "10^x", "e^x", "LOG", "LN",
    "PI", "n!", "x^2", "SQRT",
    "SIN-1", "TAN", "COS", "SIN",
    "%", "RDN", "TAN-1", "COS-1",
    /* layer 2: memory/display/program/stats */
    "GTO", "RCL", "STO", "",
    "SCI", "FIX", "SIG+", "YHAT",
    "SIG-", "STDEV", "MEAN", "LASTX",
    "HMS+", "R/S", "SST", "BST",
    "CLR", "x=y", "x<=y", "HMS-",
    /* layer 3: blue conversions + angle modes */
    "RAD", "DEG", "R->P", "",
    "GRD", "GAL>L", "FT->M", "IN>MM",
    "CLR", "F->C", "LBF>N", "LBM>KG",
    "", "BTU>J", "D->R", "H>HMS",
    "", "", "", "",
    /* layer 4: gold conversions + extras
     * idx0/idx3/idx4 = "PRGM"/"RUN"/"TIMER" mode-switch labels */
    "PRGM", "L.R.", "P->R", "RUN",
    "TIMER", "L>GAL", "M>FT", "MM>IN",
    "", "C->F", "N>LBF", "KG>LBM",
    "", "J>BTU", "R->D", "HMS>H",
    "", "", "", "OFF"
};

/* Power-on splash screen shown before the ROM draws 0.00 */
static const __code char SPLASH0[17] = " HP55 calculator";
static const __code char SPLASH1[17] = "                ";

/* idata buffers */
static __idata char disp_shadow[16];
static __idata char status_buf[16];

static uint8_t layer;
static uint8_t mode;          /* 0 RUN, 1 PRGM, 2 TIMER */
static uint8_t status_dirty;
static uint8_t disp_dirty;
static uint8_t last_status_state;

/* temporary function-name message on row 2 (replaces SHIFTn for ~1 s) */
static uint8_t msg_active;
static uint8_t msg_ticks;
static uint8_t msg_idx;
#define MSG_TICKS 200         /* Timer0 tick ~5.24 ms -> ~1.05 s */

/* queue of HP-55 keycodes to send to the CPU core */
static uint8_t rom_q[8];
static uint8_t rq_head;
static uint8_t rq_tail;
static uint16_t key_gap;
#define KEY_GAP_STEPS 400

/* SDCC generates the Timer0 interrupt vector only for ISRs in the same
 * file as main(), so the ISR lives here (like in stc_rpncalc). */
void timer0_isr(void) __interrupt(1) __using(1)
{
    hw_key_scan();
    if (msg_ticks) msg_ticks--;
}

static void q_push(uint8_t code)
{
    uint8_t nxt = (uint8_t)((rq_head + 1) & 7);
    if (nxt != rq_tail) {
        rom_q[rq_head] = code;
        rq_head = nxt;
    }
}

static void clear_message(void)
{
    if (msg_active) {
        msg_active = 0;
        status_dirty = 1;
    }
}

static void set_message(uint8_t idx)
{
    msg_idx = idx;
    msg_active = 1;
    msg_ticks = MSG_TICKS;
    status_dirty = 1;
}

static void build_status(void)
{
    uint8_t k;
    for (k = 0; k < 16; k++) status_buf[k] = ' ';
    if (msg_active) {
        uint8_t done = 0;
        for (k = 0; k < 8; k++) {
            char c = LABEL[msg_idx][k];
            if (done || c == 0) {
                done = 1;
                status_buf[k] = ' ';
            } else {
                status_buf[k] = c;
            }
        }
    } else if (layer) {
        status_buf[0] = 'S'; status_buf[1] = 'H'; status_buf[2] = 'I';
        status_buf[3] = 'F'; status_buf[4] = 'T';
        status_buf[5] = (char)('0' + layer);
    }
    if (mode == HP55_MODE_PRGM) {
        status_buf[8] = 'P'; status_buf[9] = 'R'; status_buf[10] = 'G';
        status_buf[11] = 'M';
    } else if (mode == HP55_MODE_TIMER) {
        status_buf[8] = 'T'; status_buf[9] = 'I'; status_buf[10] = 'M';
        status_buf[11] = 'E'; status_buf[12] = 'R';
    }
    if (hp55_core_error()) {
        status_buf[13] = 'E'; status_buf[14] = 'R'; status_buf[15] = 'R';
    }
}

static void handle_physical_key(uint8_t idx)
{
    uint8_t code;
    uint8_t use_layer;

    if (idx == MODE_KEY) {
        clear_message();
        layer = (uint8_t)(layer + 1);
        if (layer >= 5) layer = 0;
        status_dirty = 1;
        return;
    }

    use_layer = layer;
    code = KEYMAP[use_layer][idx];
    if (layer) {
        layer = 0;
        status_dirty = 1;
    }
    if (code == KEY_NONE) {
        clear_message();
        return;
    }

    if (code == KEY_OFF) {
        hw_power_off();
        return;
    }
    if (code == KEY_MODESW) {
        mode = (uint8_t)(mode + 1);
        if (mode > 2) mode = 0;
        hp55_core_set_mode(mode);
        layer = use_layer;          /* keep layer 4: CLx repeated cycles modes */
        status_dirty = 1;
        if (mode == 0) set_message(83);       /* RUN */
        else if (mode == 1) set_message(80);  /* PRGM */
        else set_message(84);                 /* TIMER */
        return;
    }

    /* show the function name briefly on row 2 */
    {
        uint8_t li = (uint8_t)(use_layer * 20 + idx);
        if (LABEL[li][0] != 0) set_message(li);
        else clear_message();
    }

    if (code & FLAG_F) {
        q_push(14);                       /* HP-55 f (gold) prefix keycode */
        q_push((uint8_t)(code & 0x3F));
    } else if (code & FLAG_G) {
        q_push(12);                       /* HP-55 g (blue) prefix keycode */
        q_push((uint8_t)(code & 0x3F));
    } else {
        q_push(code);
    }
}

int main(void)
{
    uint8_t k;
    int8_t key;

    hw_init();

    /* show "HP55 calculator" for ~1.5 s before the emulated ROM starts */
    hw_lcd_write_row(0, SPLASH0);
    hw_lcd_write_row(1, SPLASH1);
    hw_delay_ms(1500);

    hp55_core_init();

    /* Row 0 is left showing the splash until the ROM produces its first
     * real display update (typically 0.00); row 1 starts blank. */
    for (k = 0; k < 16; k++) {
        disp_shadow[k] = ' ';
        status_buf[k] = ' ';
    }
    hw_lcd_write_row(1, status_buf);

    layer = 0;
    mode = HP55_MODE_RUN;
    status_dirty = 1;
    disp_dirty = 0;
    last_status_state = 0xFF;
    rq_head = 0;
    rq_tail = 0;
    key_gap = 0;
    msg_active = 0;
    msg_ticks = 0;
    msg_idx = 0;

    for (;;) {
        /* expire temporary function-name message */
        if (msg_active && msg_ticks == 0) {
            msg_active = 0;
            status_dirty = 1;
        }

        /* physical keypad events from the Timer0 ISR queue */
        key = hw_get_key();
        if (key >= 0) {
            handle_physical_key((uint8_t)key);
        }

        /* send next queued HP-55 keycode, with a gap between prefix and key */
        if (rq_tail != rq_head) {
            if (key_gap == 0) {
                if (hp55_core_press(rom_q[rq_tail])) {
                    rq_tail = (uint8_t)((rq_tail + 1) & 7);
                    key_gap = KEY_GAP_STEPS;
                }
            }
        }
        if (key_gap) key_gap--;

        /* one HP-55 instruction */
        if (hp55_core_step()) {
            disp_dirty = 1;
        }

        if (disp_dirty) {
            uint8_t diff = 0;
            hp55_core_build_display();
            for (k = 0; k < 16; k++) {
                if (hp55_disp[k] != disp_shadow[k]) { diff = 1; break; }
            }
            if (diff) {
                for (k = 0; k < 16; k++) disp_shadow[k] = hp55_disp[k];
                hw_lcd_write_row(0, hp55_disp);
            }
            disp_dirty = 0;
        }

        {
            uint8_t state = (uint8_t)(layer | (mode << 3) |
                                      ((uint8_t)hp55_core_error() << 5));
            if (state != last_status_state) {
                last_status_state = state;
                status_dirty = 1;
            }
        }
        if (status_dirty) {
            build_status();
            hw_lcd_write_row(1, status_buf);
            status_dirty = 0;
        }
    }
}
