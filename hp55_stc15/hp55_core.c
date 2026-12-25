/* HP-55 CPU core (classic HP ROM emulation).
 * Based on hp45_core.c / hp35_core.c (Pietro De Luca 2011, BSD license).
 *
 * Memory layout on STC15 (512 B total):
 *   xdata: a,b,c (3*14=42) + packed RAM (30*7=210) = 252 bytes
 *   idata: d,e,f,m (4*14=56) + s[12] + hp55_disp[16] = 84 bytes
 *   data : scalars
 * (display shadow / status buffers live in main.c idata)
 */
#include <stdint.h>
#include "hp55_core.h"
#include "hp55_rom.h"

#define WSIZE 14
#define SSIZE 12
#define RAM_REGS 30
#define RAM_BYTES (RAM_REGS * 7)

/* xdata */
static HP55_XDATA uint8_t a[WSIZE];
static HP55_XDATA uint8_t b[WSIZE];
static HP55_XDATA uint8_t c[WSIZE];
static HP55_XDATA uint8_t ram[RAM_BYTES];

/* idata */
HP55_IDATA char hp55_disp[16];
static HP55_IDATA uint8_t d[WSIZE];
static HP55_IDATA uint8_t e[WSIZE];
static HP55_IDATA uint8_t f[WSIZE];
static HP55_IDATA uint8_t m[WSIZE];
static HP55_IDATA uint8_t s[SSIZE];

/* scalars */
static uint8_t p, pc, ret;
static uint8_t group, bankrom, del_grp, del_rom;
static uint8_t carry, prev_carry;
static uint8_t fetch_h, fetch_l, op_code, word_select;
static uint8_t first, last;
static uint8_t key_code, key_rom;
static uint8_t display_enable, update_display;
static uint8_t i, tmp;
static uint8_t ram_addr;
static uint8_t mode_switch;

static uint8_t do_add(uint8_t x, uint8_t y)
{
    uint8_t res = x + y + carry;
    if (res > 9) {
        res -= 10;
        carry = 1;
    } else {
        carry = 0;
    }
    return res;
}

static uint8_t do_sub(uint8_t x, uint8_t y)
{
    uint8_t res;
    if ((int)x - (int)y - (int)carry < 0) {
        res = (uint8_t)((int)x - (int)y - (int)carry + 10);
        carry = 1;
    } else {
        res = (uint8_t)((int)x - (int)y - (int)carry);
        carry = 0;
    }
    return res;
}

static void get_f_l(void)
{
    switch (word_select) {
    case 0: /* p */
        if (p < WSIZE) { first = p; last = p; }
        else { first = WSIZE; last = 0; }
        break;
    case 1: first = 3; last = 12; break;   /* m */
    case 2: first = 0; last = 2; break;    /* x */
    case 3: first = 0; last = 13; break;   /* w */
    case 4: first = 0; last = (p < WSIZE) ? p : 13; break; /* wp */
    case 5: first = 3; last = 13; break;   /* ms */
    case 6: first = 2; last = 2; break;    /* xs */
    default: first = 13; last = 13; break; /* s */
    }
}

/* Packed 10-bit ROM fetch: 3072 words MSB-first packed into 3840 bytes. */
static uint16_t rom_word(uint16_t w)
{
    uint16_t idx = (uint16_t)(w + (w >> 2));
    uint16_t v = ((uint16_t)ROM_HP55[idx] << 8) | (uint16_t)ROM_HP55[idx + 1];
    uint8_t shift = (uint8_t)(6 - ((w & 3) << 1));
    return (uint16_t)((v >> shift) & 0x03FF);
}

/* Packed BCD RAM access: 2 digits per byte (even index low nibble). */
static uint8_t ram_get(uint8_t reg, uint8_t idx)
{
    uint8_t b = ram[(uint8_t)(reg * 7 + (idx >> 1))];
    return (idx & 1) ? (uint8_t)(b >> 4) : (uint8_t)(b & 0x0F);
}

static void ram_set(uint8_t reg, uint8_t idx, uint8_t val)
{
    uint8_t pos = (uint8_t)(reg * 7 + (idx >> 1));
    uint8_t b = ram[pos];
    if (idx & 1) {
        ram[pos] = (uint8_t)((b & 0x0F) | (val << 4));
    } else {
        ram[pos] = (uint8_t)((b & 0xF0) | (val & 0x0F));
    }
}

void hp55_core_init(void)
{
    uint8_t k;
    for (k = 0; k < WSIZE; k++) {
        a[k] = 0; b[k] = 0; c[k] = 0;
        d[k] = 0; e[k] = 0; f[k] = 0; m[k] = 0;
    }
    for (k = 0; k < RAM_BYTES; k++) ram[k] = 0;
    for (k = 0; k < SSIZE; k++) s[k] = 0;
    for (k = 0; k < 16; k++) hp55_disp[k] = ' ';
    p = 0; pc = 0; ret = 0;
    group = 0; bankrom = 0; del_grp = 0; del_rom = 0;
    carry = 0; prev_carry = 0;
    fetch_h = 0; fetch_l = 0; op_code = 0; word_select = 0;
    first = 0; last = 0;
    key_code = 255; key_rom = 0;
    display_enable = 1; update_display = 1;
    ram_addr = 0;
    mode_switch = HP55_MODE_RUN;
}

void hp55_core_set_mode(uint8_t mode)
{
    mode_switch = mode;
}

uint8_t hp55_core_get_mode(void)
{
    return mode_switch;
}

uint8_t hp55_core_press(uint8_t code)
{
    if (key_code == 255) {
        key_code = code;
        return 1;
    }
    return 0;
}

uint8_t hp55_core_error(void)
{
    /* HP-55 error blink loop: bank 8 (group 1, rom 0), pc 128..133, s5=1 */
    if (group == 1 && bankrom == 0 && pc >= 128 && pc <= 133 && s[5]) return 1;
    return 0;
}

void hp55_core_build_display(void)
{
    uint8_t n = 0;
    int8_t idx;
    for (idx = WSIZE - 1; idx >= 0; idx--) {
        if (b[(uint8_t)idx] >= 8) {
            hp55_disp[n++] = ' ';
        } else if (idx == 2) {
            hp55_disp[n++] = (a[(uint8_t)idx] >= 8) ? '-' : ' ';
        } else if (idx == 13) {
            hp55_disp[n++] = (a[(uint8_t)idx] >= 8) ? '-' : ' ';
        } else {
            hp55_disp[n++] = (char)('0' + a[(uint8_t)idx]);
        }
        if (b[(uint8_t)idx] == 2) {
            hp55_disp[n++] = '.';
        }
    }
    while (n < 16) hp55_disp[n++] = ' ';
}

uint8_t hp55_core_step(void)
{
    uint16_t w;
    uint16_t word;

    prev_carry = carry;
    carry = 0;

    w = (uint16_t)((uint16_t)((group << 3) | bankrom) << 8) + pc;
    word = rom_word(w);
    fetch_h = (uint8_t)(word >> 8);
    fetch_l = (uint8_t)(word & 0xFF);

    pc++;
    pc %= 256;

    /* pending key -> key_rom and status S0 */
    if (key_code < 255) {
        key_rom = key_code;
        key_code = 255;
        s[0] = 1;
    }

    /* hardware mode switch forces s3 (PRGM) / s11 (TIMER) every cycle */
    if (mode_switch == HP55_MODE_PRGM) s[3] = 1;
    else if (mode_switch == HP55_MODE_TIMER) s[11] = 1;

    /* NOP: fetch_l == 0x00 does nothing */

    /* Jump subroutine (applies delayed select regististers) */
    if ((fetch_l & 0x03) == 0x01) {
        ret = pc;
        pc = ((fetch_l >> 2) & 0x3F) | ((fetch_h << 6) & 0xC0);
        bankrom = del_rom;
        group = del_grp;
    }

    /* Return from subroutine (PC only; bank unchanged) */
    if ((fetch_l & 0x7F) == 0x30) {
        pc = ret;
    }

    /* Select ROM (applies delayed group) */
    if ((fetch_l & 0x7F) == 0x10) {
        bankrom = (uint8_t)(((fetch_h << 1) & 0x06) | ((fetch_l >> 7) & 0x01));
        group = del_grp;
        del_rom = bankrom;
    }

    /* Delayed select ROM (opcodes 0x074 + (i<<7)) */
    if ((fetch_l & 0x7F) == 0x74) {
        del_rom = (uint8_t)(((fetch_h << 1) & 0x06) | ((fetch_l >> 7) & 0x01));
    }

    /* Delayed select group (0x234 -> group 0, 0x2b4 -> group 1) */
    if (((fetch_h & 0x03) == 0x02) && (fetch_l == 0x34 || fetch_l == 0xB4)) {
        del_grp = (uint8_t)((fetch_l >> 7) & 0x01);
    }

    /* KEYROM: jump to key handler */
    if (fetch_l == 0xD0) {
        pc = key_rom;
        s[0] = 0;
    }

    /* Status bit test -> carry */
    if ((fetch_l & 0x3F) == 0x14) {
        carry = s[((fetch_h & 0x03) << 2) | ((fetch_l & 0xC0) >> 6)];
    }

    /* Set status bit */
    if ((fetch_l & 0x3F) == 0x04) {
        s[((fetch_h & 0x03) << 2) | ((fetch_l & 0xC0) >> 6)] = 1;
    }

    /* Reset status bit */
    if ((fetch_l & 0x3F) == 0x24) {
        s[((fetch_h & 0x03) << 2) | ((fetch_l & 0xC0) >> 6)] = 0;
    }

    /* Clear all status bits (excluding delayed select opcodes) */
    if ((fetch_l & 0x3F) == 0x34) {
        uint8_t is_delrom = (uint8_t)((fetch_l & 0x7F) == 0x74);
        uint8_t is_delgrp = (uint8_t)(((fetch_h & 0x03) == 0x02) &&
                                       (fetch_l == 0x34 || fetch_l == 0xB4));
        if (!(is_delrom || is_delgrp)) {
            for (i = 0; i < SSIZE; i++) s[i] = 0;
        }
    }

    /* Test P == n */
    if ((fetch_l & 0x3F) == 0x2C) {
        carry = 0;
        if (p == (((fetch_h & 0x03) << 2) | ((fetch_l & 0xC0) >> 6))) carry = 1;
    }

    /* Set P = n */
    if ((fetch_l & 0x3F) == 0x0C) {
        p = ((fetch_h & 0x03) << 2) | ((fetch_l & 0xC0) >> 6);
    }

    /* Increment P */
    if ((fetch_l & 0x3F) == 0x3C) {
        p = (p + 1) & 0x0F;
    }

    /* Decrement P */
    if ((fetch_l & 0x3F) == 0x1C) {
        p = (p - 1) & 0x0F;
    }

    /* Load constant (p >= 14 does not modify C) */
    if ((fetch_l & 0x3F) == 0x18) {
        if (p < WSIZE) c[p] = (fetch_l >> 6) | (fetch_h << 2);
        p = (p - 1) & 0x0F;
    }

    /* Special register instructions (mask 0xEF ignores bit 4) */
    if (((fetch_h & 0x03) == 0x00) && ((fetch_l & 0xEF) == 0xA8)) {
        /* exch_m: C <-> M */
        for (i = 0; i < WSIZE; i++) {
            tmp = c[i]; c[i] = m[i]; m[i] = tmp;
        }
    }

    if (((fetch_h & 0x03) == 0x01) && ((fetch_l & 0xEF) == 0x28)) {
        /* c_to_stack */
        for (i = 0; i < WSIZE; i++) {
            f[i] = e[i];
            e[i] = d[i];
            d[i] = c[i];
        }
    }

    if (((fetch_h & 0x03) == 0x01) && ((fetch_l & 0xEF) == 0xA8)) {
        /* stack_to_a */
        for (i = 0; i < WSIZE; i++) {
            a[i] = d[i];
            d[i] = e[i];
            e[i] = f[i];
        }
    }

    if (((fetch_h & 0x03) == 0x02) && ((fetch_l & 0xEF) == 0xA8)) {
        /* m_to_c */
        for (i = 0; i < WSIZE; i++) c[i] = m[i];
    }

    if (((fetch_h & 0x03) == 0x03) && ((fetch_l & 0xEF) == 0x28)) {
        /* down_rotate */
        for (i = 0; i < WSIZE; i++) {
            tmp = c[i];
            c[i] = d[i];
            d[i] = e[i];
            e[i] = f[i];
            f[i] = tmp;
        }
    }

    if (((fetch_h & 0x03) == 0x03) && ((fetch_l & 0xEF) == 0xA8)) {
        /* clear_reg */
        for (i = 0; i < WSIZE; i++) {
            a[i] = 0; b[i] = 0; c[i] = 0; d[i] = 0;
            e[i] = 0; f[i] = 0; m[i] = 0;
        }
    }

    if (((fetch_h & 0x03) == 0x00) && ((fetch_l & 0xEF) == 0x28)) {
        /* display off / blank */
        display_enable = 0;
        update_display = 0;
    }

    if (((fetch_h & 0x03) == 0x02) && ((fetch_l & 0xEF) == 0x28)) {
        /* display toggle */
        display_enable = !display_enable;
        if (display_enable) {
            update_display = 1;
        }
    }

    /* HP-55 data RAM access instructions (30 packed registers) */
    if (((fetch_h & 0x03) == 0x02) && (fetch_l == 0x70)) {
        /* c -> data address: two-digit address c[12]*10 + c[11] */
        ram_addr = (uint8_t)(c[12] * 10 + c[11]);
    }

    if (((fetch_h & 0x03) == 0x02) && (fetch_l == 0xF0)) {
        /* c -> data (packed BCD) */
        if (ram_addr < RAM_REGS) {
            for (i = 0; i < WSIZE; i++) ram_set(ram_addr, i, c[i]);
        }
    }

    if ((fetch_l & 0xEF) == 0xE8) {
        /* data -> c (packed BCD) */
        if (ram_addr < RAM_REGS) {
            for (i = 0; i < WSIZE; i++) c[i] = ram_get(ram_addr, i);
        } else {
            for (i = 0; i < WSIZE; i++) c[i] = 0;
        }
    }

    /* Conditional branch (applies delayed select registers when taken) */
    if ((fetch_l & 0x03) == 0x03) {
        if (prev_carry != 1) {
            pc = ((fetch_l & 0xFC) >> 2) | ((fetch_h & 0x03) << 6);
            bankrom = del_rom;
            group = del_grp;
        }
    }

    /* A&R (arithmetic & register) instructions */
    if ((fetch_l & 0x03) == 0x02) {
        word_select = (fetch_l >> 2) & 0x07;
        op_code = ((fetch_l >> 5) & 0x07) | ((fetch_h << 3) & 0x18);
        get_f_l();

        switch (op_code) {
        case 0x00:  /* 0+B: carry = (B != 0) */
            carry = 0;
            for (i = first; i <= last; i++)
                if (b[i] != 0) carry = 1;
            break;

        case 0x01:  /* 0 -> B */
            for (i = first; i <= last; i++) b[i] = 0;
            carry = 0;
            break;

        case 0x02:  /* A - C -> T (T not stored, carry chain matters) */
            carry = 0;
            for (i = first; i <= last; i++) tmp = do_sub(a[i], c[i]);
            break;

        case 0x03:  /* test C == 0 */
            carry = 1;
            for (i = first; i <= last; i++)
                if (c[i] != 0) carry = 0;
            break;

        case 0x04:  /* B -> C */
            for (i = first; i <= last; i++) c[i] = b[i];
            carry = 0;
            break;

        case 0x05:  /* 0 - C -> C */
            carry = 0;
            for (i = first; i <= last; i++) c[i] = do_sub(0, c[i]);
            break;

        case 0x06:  /* 0 -> C */
            for (i = first; i <= last; i++) c[i] = 0;
            carry = 0;
            break;

        case 0x07:  /* 0 - C - 1 -> C */
            carry = 1;
            for (i = first; i <= last; i++) c[i] = do_sub(0, c[i]);
            break;

        case 0x08:  /* shift A left */
            if (first <= last) {
                for (i = last; i > first; i--) a[i] = a[i - 1];
                a[first] = 0;
            }
            carry = 0;
            break;

        case 0x09:  /* A -> B */
            for (i = first; i <= last; i++) b[i] = a[i];
            carry = 0;
            break;

        case 0x0A:  /* A - C -> C */
            carry = 0;
            for (i = first; i <= last; i++) c[i] = do_sub(a[i], c[i]);
            break;

        case 0x0B:  /* C - 1 -> C */
            carry = 1;
            for (i = first; i <= last; i++) c[i] = do_sub(c[i], 0);
            break;

        case 0x0C:  /* C -> A */
            for (i = first; i <= last; i++) a[i] = c[i];
            carry = 0;
            break;

        case 0x0D:  /* 0-C (flags only) */
            carry = 0;
            for (i = first; i <= last; i++)
                if (c[i] != 0) carry = 1;
            break;

        case 0x0E:  /* A + C -> C */
            carry = 0;
            for (i = first; i <= last; i++) c[i] = do_add(a[i], c[i]);
            break;

        case 0x0F:  /* C + 1 -> C */
            carry = 1;
            for (i = first; i <= last; i++) c[i] = do_add(c[i], 0);
            break;

        case 0x10:  /* A - B -> T (discarded, carry chain matters) */
            for (i = first; i <= last; i++) tmp = do_sub(a[i], b[i]);
            break;

        case 0x11:  /* B <-> C */
            for (i = first; i <= last; i++) {
                tmp = b[i]; b[i] = c[i]; c[i] = tmp;
            }
            carry = 0;
            break;

        case 0x12:  /* shift C right */
            for (i = first; i <= last; i++)
                c[i] = (i == last) ? 0 : c[i + 1];
            carry = 0;
            break;

        case 0x13:  /* test A == 0 */
            carry = 1;
            for (i = first; i <= last; i++)
                if (a[i] != 0) carry = 0;
            break;

        case 0x14:  /* shift B right */
            for (i = first; i <= last; i++)
                b[i] = (i == last) ? 0 : b[i + 1];
            carry = 0;
            break;

        case 0x15:  /* C + C -> C */
            carry = 0;
            for (i = first; i <= last; i++) c[i] = do_add(c[i], c[i]);
            break;

        case 0x16:  /* shift A right */
            for (i = first; i <= last; i++)
                a[i] = (i == last) ? 0 : a[i + 1];
            carry = 0;
            break;

        case 0x17:  /* 0 -> A */
            for (i = first; i <= last; i++) a[i] = 0;
            carry = 0;
            break;

        case 0x18:  /* A - B -> A */
            carry = 0;
            for (i = first; i <= last; i++) a[i] = do_sub(a[i], b[i]);
            break;

        case 0x19:  /* A <-> B */
            for (i = first; i <= last; i++) {
                tmp = a[i]; a[i] = b[i]; b[i] = tmp;
            }
            carry = 0;
            break;

        case 0x1A:  /* A - C -> A */
            carry = 0;
            for (i = first; i <= last; i++) a[i] = do_sub(a[i], c[i]);
            break;

        case 0x1B:  /* A - 1 -> A */
            carry = 1;
            for (i = first; i <= last; i++) a[i] = do_sub(a[i], 0);
            break;

        case 0x1C:  /* A + B -> A */
            carry = 0;
            for (i = first; i <= last; i++) a[i] = do_add(a[i], b[i]);
            break;

        case 0x1D:  /* C <-> A */
            for (i = first; i <= last; i++) {
                tmp = a[i]; a[i] = c[i]; c[i] = tmp;
            }
            carry = 0;
            break;

        case 0x1E:  /* A + C -> A */
            carry = 0;
            for (i = first; i <= last; i++) a[i] = do_add(a[i], c[i]);
            break;

        case 0x1F:  /* A + 1 -> A */
            carry = 1;
            for (i = first; i <= last; i++) a[i] = do_add(a[i], 0);
            break;
        }
    }

    /* Display refresh logic (same as HP-35 sketch) */
    if (display_enable) {
        update_display = 1;
    }
    if ((!display_enable) && update_display) {
        update_display = 0;
        return 1;
    }
    return 0;
}
