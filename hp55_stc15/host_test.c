/* Host-side test for the HP-55 core (cal55.pfl ROM, assembled). */
#include <stdio.h>
#include <string.h>
#include "hp55_core.h"

static void run(unsigned long n)
{
    while (n--) {
        if (hp55_core_step()) hp55_core_build_display();
    }
}

static void press_seq(const uint8_t *codes, int n, unsigned long per)
{
    int i;
    for (i = 0; i < n; i++) {
        if (!hp55_core_press(codes[i])) printf("press failed!\n");
        run(per);
    }
}

static void show(const char *label)
{
    char line[17];
    hp55_core_build_display();
    memcpy(line, (const char *)hp55_disp, 16);
    line[16] = 0;
    printf("%-22s '%s'\n", label, line);
}

static void test(const char *label, const uint8_t *codes, int n, unsigned long per)
{
    hp55_core_init();
    run(60000);
    press_seq(codes, n, per);
    show(label);
}

int main(void)
{
    static const uint8_t s_add[] = {27, 62, 26, 22};        /* 2 ENTER 3 + */
    static const uint8_t s_sq[] = {50, 12, 59};             /* 9 g x^2 */
    static const uint8_t s_sqrt[] = {50, 14, 59};           /* 9 f sqrt */
    static const uint8_t s_sin[] = {26, 36, 14, 2};         /* 30 f tan? */
    static const uint8_t s_asin[] = {28, 12, 4};            /* 1 g sin-1 */
    static const uint8_t s_sto[] = {52, 11, 35, 28, 56, 10, 35, 28}; /* 7 STO .1 CLX RCL .1 */
    static const uint8_t s_eex[] = {28, 35, 19, 58, 26};    /* 1.5 EEX 3 */

    hp55_core_init();
    run(60000);
    show("boot");

    test("2 ENTER 3 +", s_add, 4, 8000);
    test("9 g x^2", s_sq, 3, 8000);
    test("9 f sqrt", s_sqrt, 3, 8000);
    test("30 f tan", s_sin, 4, 8000);
    test("1 g sin-1", s_asin, 3, 8000);
    test("7 STO .1 CLX RCL .1", s_sto, 8, 8000);
    test("1.5 EEX 3", s_eex, 5, 8000);
    return 0;
}
