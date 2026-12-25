/* Host-side test for the HP-45 core (cal45.pfl ROM, assembled). */
#include <stdio.h>
#include <string.h>
#include "hp45_core.h"

extern char hp45_disp[16];

static void run(unsigned long n)
{
    while (n--) {
        if (hp45_core_step()) hp45_core_build_display();
    }
}

static void press_seq(const uint8_t *codes, int n, unsigned long per)
{
    int i;
    for (i = 0; i < n; i++) {
        if (!hp45_core_press(codes[i])) printf("press failed!\n");
        run(per);
    }
}

static void show(const char *label)
{
    char line[17];
    hp45_core_build_display();
    memcpy(line, (const char *)hp45_disp, 16);
    line[16] = 0;
    printf("%-18s '%s'\n", label, line);
}

int main(void)
{
    static const uint8_t s_2e3p[] = {27, 62, 26, 22};        /* 2 ENTER 3 + */
    static const uint8_t s_3sq[] = {26, 46};                /* 3 x^2 */
    static const uint8_t s_30sin[] = {26, 36, 43};          /* 30 SIN */
    static const uint8_t s_sqrt[] = {27, 19, 0, 46};        /* 25 shift sqrt */
    static const uint8_t s_yx[] = {27, 62, 26, 0, 6};       /* 2 ENTER 3 shift 1/x */
    static const uint8_t s_eex[] = {28, 35, 19, 58, 26};    /* 1.5 EEX 3 */
    static const uint8_t s_sto[] = {52, 11, 28, 56, 10, 28};/* 7 STO 1 CLX RCL 1 */

    hp45_core_init();
    run(50000);
    show("boot:");

    press_seq(s_2e3p, 4, 4000); show("2 ENTER 3 +:");
    hp45_core_init(); run(50000);
    press_seq(s_3sq, 2, 4000); show("3 x^2:");
    hp45_core_init(); run(50000);
    press_seq(s_30sin, 3, 4000); show("30 SIN:");
    hp45_core_init(); run(50000);
    press_seq(s_sqrt, 4, 4000); show("25 sqrt:");
    hp45_core_init(); run(50000);
    press_seq(s_yx, 5, 4000); show("2 ENTER 3 y^x:");
    hp45_core_init(); run(50000);
    press_seq(s_eex, 5, 4000); show("1.5 EEX 3:");
    hp45_core_init(); run(50000);
    press_seq(s_sto, 6, 4000); show("7 STO 1 CLX RCL 1:");
    return 0;
}
