/* test_yield.c -- tests M2 on its own with fake data.
   Build:  gcc -Wall -Wextra -o test_yield test_yield.c yield.c -lm
   (Do not include this file in the final program: it has its own main.) */
#include <stdio.h>
#include "yield.h"

int main(void)
{
    /* fake data: year, month, day, hour, irradiance, temp, valid */
    HourRecord rows[] = {
        {2025, 1, 15, 10, 1000.0, 30.0, 1},
        {2025, 1, 15, 11,  500.0, 31.0, 1},
        {2025, 1, 15, 12,  800.0, 32.0, 0},   /* bad row: must be skipped */
        {2025, 2, 15, 10,  200.0, 28.0, 1}
    };
    Dataset d = { rows, 4, 0 };

    Panel p = { "Test 550W", 550.0, 2.279, 1.134, 500.0 };

    double area = 100.0;
    int    n    = panels_that_fit(area, &p);
    double kwp  = array_kwp(n, &p);

    printf("Panel area        : %.3f m2   (expect 2.584)\n", panel_area_m2(&p));
    printf("Panels that fit   : %d        (expect 27)\n", n);
    printf("System size       : %.2f kWp  (expect 14.85)\n", kwp);
    printf("Time step         : %.1f h    (expect 1.0)\n", time_step_hours(&d));
    printf("Invalid rows      : %d        (expect 1)\n", count_invalid_rows(&d));
    printf("Specific yield    : %.3f      (expect 1.360)\n", specific_yield(&d));
    printf("Annual kWh        : %.3f      (expect 20.196)\n",
           annual_generation_kwh(&d, kwp));

    double m[12];
    monthly_generation_kwh(&d, 1.0, m);
    printf("Jan / Feb per kWp : %.2f / %.2f (expect 1.20 / 0.16)\n", m[0], m[1]);

    /* edge cases */
    printf("\nEdge cases (all should be 0):\n");
    printf("  zero area       : %d\n", panels_that_fit(0.0, &p));
    printf("  negative area   : %d\n", panels_that_fit(-5.0, &p));
    printf("  panel too big   : %d\n", panels_that_fit(1.0, &p));
    printf("  zero panels kWp : %.1f\n", array_kwp(0, &p));
    printf("  zero kWp energy : %.1f\n", annual_generation_kwh(&d, 0.0));
    return 0;
}