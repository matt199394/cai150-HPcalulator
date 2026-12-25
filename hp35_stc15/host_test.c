/* Host-side test for the HP-35 core (same sequence as hp35_emulator.py --test). */
#include <stdio.h>
#include <string.h>
#include "hp35_core.h"

static void run(unsigned long n)
{
    while (n--) {
        if (hp35_core_step()) hp35_core_build_display();
    }
}

static void press_and_run(uint8_t code, unsigned long n)
{
    if (!hp35_core_press(code)) printf("press failed!\n");
    run(n);
}

static void show(const char *label)
{
    char line[17];
    hp35_core_build_display();
    memcpy(line, (const char *)hp35_disp, 16);
    line[16] = 0;
    printf("%-12s '%s'\n", label, line);
}

int main(void)
{
    hp35_core_init();
    run(20000);
    show("initial:");

    press_and_run(27, 2000); show("after '2':");   /* 2 */
    press_and_run(35, 2000); show("after '.':");   /* . */
    press_and_run(36, 2000); show("after '0':");   /* 0 */
    press_and_run(27, 2000); show("after '2':");   /* 2 */
    press_and_run(3, 5000);  show("after LN:");    /* ln */
    press_and_run(2, 5000);  show("after e^x:");   /* e^x */
    return 0;
}
