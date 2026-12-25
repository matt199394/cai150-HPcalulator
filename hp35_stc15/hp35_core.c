/* HP-35 CPU core (original ROM emulation).
 * Ported from hp35_lcd.pde by Pietro De Luca (2011), BSD license.
 *
 * Register model (14 BCD digits per register):
 *   a, b : display registers X/Y (b contains decimal point / sign markers)
 *   c, d, e, f : stack / working registers
 *   m : memory register, t : temp
 *   s[12] : status bits, p : pointer, pc / offset / ret : ROM addressing
 */
#include <stdint.h>
#include "hp35_core.h"
#include "hp35_rom.h"

#define WSIZE 14
#define SSIZE 12

static HP35_XDATA uint8_t a[16];
static HP35_XDATA uint8_t b[16];
static HP35_XDATA uint8_t c[16];
static HP35_XDATA uint8_t d[16];
static HP35_XDATA uint8_t e[16];
static HP35_XDATA uint8_t f[16];
static HP35_XDATA uint8_t m[16];
static HP35_XDATA uint8_t t[16];
static HP35_XDATA uint8_t s[SSIZE];

HP35_XDATA char hp35_disp[16];

static uint8_t p, pc, offset, ret;
static uint8_t carry, prev_carry;
static uint8_t fetch_h, fetch_l, op_code, word_select;
static uint8_t first, last;
static uint8_t key_code, key_rom;
static uint8_t display_enable, update_display, error_flag;
static uint8_t i;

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
    case 0: first = p; last = p; break;
    case 1: first = 3; last = 12; break;
    case 2: first = 0; last = 2; break;
    case 3: first = 0; last = 13; break;
    case 4: first = 0; last = p; break;
    case 5: first = 3; last = 13; break;
    case 6: first = 2; last = 2; break;
    default: first = 13; last = 13; break;
    }
}

void hp35_core_init(void)
{
    uint8_t k;
    for (k = 0; k < 16; k++) {
        a[k] = 0; b[k] = 0; c[k] = 0; d[k] = 0;
        e[k] = 0; f[k] = 0; m[k] = 0; t[k] = 0;
    }
    for (k = 0; k < SSIZE; k++) s[k] = 0;
    for (k = 0; k < 16; k++) hp35_disp[k] = ' ';
    p = 0; pc = 0; offset = 0; ret = 0;
    carry = 0; prev_carry = 0;
    fetch_h = 0; fetch_l = 0; op_code = 0; word_select = 0;
    first = 0; last = 0;
    key_code = 255; key_rom = 0;
    display_enable = 1; update_display = 1; error_flag = 0;
}

uint8_t hp35_core_press(uint8_t code)
{
    if (key_code == 255) {
        key_code = code;
        return 1;
    }
    return 0;
}

uint8_t hp35_core_error(void)
{
    return error_flag;
}

void hp35_core_build_display(void)
{
    uint8_t n = 0;
    int8_t idx;
    for (idx = WSIZE - 1; idx >= 0; idx--) {
        if (b[(uint8_t)idx] >= 8) {
            hp35_disp[n++] = ' ';
        } else if (idx == 2) {
            hp35_disp[n++] = (a[(uint8_t)idx] >= 8) ? '-' : ' ';
        } else if (idx == 13) {
            hp35_disp[n++] = (a[(uint8_t)idx] >= 8) ? '-' : ' ';
        } else {
            hp35_disp[n++] = (char)('0' + a[(uint8_t)idx]);
        }
        if (b[(uint8_t)idx] == 2) {
            hp35_disp[n++] = '.';
        }
    }
    while (n < 16) hp35_disp[n++] = ' ';
}

uint8_t hp35_core_step(void)
{
    uint16_t addr;
    uint8_t tmp;

    prev_carry = carry;
    carry = 0;
    fetch_h = 0;
    fetch_l = 0;

    addr = (uint16_t)((uint16_t)offset * 512u) + (uint16_t)((uint16_t)pc * 2u);
    fetch_h = HP35_ROM_BYTE(addr);
    fetch_l = HP35_ROM_BYTE(addr + 1);

    if ((pc == 191) && (offset == 0)) {
        error_flag = 1;
    }

    pc++;
    pc %= 256;

    /* pending key -> key_rom and status S0 */
    if (key_code < 255) {
        error_flag = 0;
        key_rom = key_code;
        key_code = 255;
        s[0] = 1;
    }

    /* NOP: fetch_l == 0x00 does nothing */

    /* Jump subroutine */
    if ((fetch_l & 0x03) == 0x01) {
        ret = pc;
        pc = ((fetch_l >> 2) & 0x3F) | ((fetch_h << 6) & 0xC0);
    }

    /* Return from subroutine */
    if ((fetch_l & 0x7F) == 0x30) {
        pc = ret;
    }

    /* Select ROM bank */
    if ((fetch_l & 0x7F) == 0x10) {
        offset = ((fetch_h << 1) & 0x06) | ((fetch_l >> 7) & 0x01);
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

    /* Clear all status bits */
    if ((fetch_l & 0x3F) == 0x34) {
        for (i = 0; i < SSIZE; i++) s[i] = 0;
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

    /* Load constant (data entry / display) */
    if ((fetch_l & 0x3F) == 0x18) {
        c[p] = (fetch_l >> 6) | (fetch_h << 2);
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

    /* Conditional branch */
    if ((fetch_l & 0x03) == 0x03) {
        if (prev_carry != 1) {
            pc = ((fetch_l & 0xFC) >> 2) | ((fetch_h & 0x03) << 6);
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

        case 0x02:  /* A - C -> T */
            carry = 0;
            for (i = first; i <= last; i++) t[i] = do_sub(a[i], c[i]);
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
            for (i = last; i > first; i--) a[i] = a[i - 1];
            a[first] = 0;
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

        case 0x10:  /* A - B -> T */
            for (i = first; i <= last; i++) t[i] = do_sub(a[i], b[i]);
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

    /* Display refresh logic (same as original sketch) */
    if (display_enable) {
        update_display = 1;
    }
    if ((!display_enable) && update_display) {
        update_display = 0;
        return 1;
    }
    return 0;
}

