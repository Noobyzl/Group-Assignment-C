/* ============================================================
   yield.c  --  M2 CAPACITY AND YIELD

   Answers two questions:
     1. How many panels fit on the site, and how big is the system?
     2. How much electricity will that system make in a year?

   Units used everywhere:
     irradiance  W/m2        panel size  m / m2
     power       kW          energy      kWh
   ============================================================ */

#include <stdio.h>
#include <math.h>
#include "yield.h"


/* ------------------------------------------------------------
   1. AREA OF ONE PANEL (m2)
   Formula: area = length x width
   ------------------------------------------------------------ */
double panel_area_m2(const Panel *p)
{
    return p->length_m * p->width_m;
}


/* ------------------------------------------------------------
   2. HOW MANY PANELS FIT (whole number)
   Formula: n = floor( site area x USABLE_FRACTION / panel area )
   floor() rounds DOWN because you cannot install half a panel.
   Edge cases: no area or a broken panel size gives 0 panels.
   ------------------------------------------------------------ */
int panels_that_fit(double site_area_m2, const Panel *p)
{
    double one = panel_area_m2(p);

    if (site_area_m2 <= 0.0 || one <= 0.0) {
        return 0;
    }
    return (int)floor(site_area_m2 * USABLE_FRACTION / one);
}


/* ------------------------------------------------------------
   3. SYSTEM SIZE (kWp)
   Formula: kWp = number of panels x panel watts / 1000
   ------------------------------------------------------------ */
double array_kwp(int n_panels, const Panel *p)
{
    if (n_panels <= 0) {
        return 0.0;
    }
    return n_panels * p->rated_w / 1000.0;
}


/* ------------------------------------------------------------
   HELPER: the time between rows, in hours.
   We must NOT assume 1 hour, because the lecturer's second file
   may be different. So we look at the timestamps.

   Each row gets a "hour number" (a rough calendar where every
   month has 31 days). It is only used to find the SMALLEST gap
   between two rows, so the rough calendar is good enough.
   If no gap can be found, we fall back to 1 hour.
   ------------------------------------------------------------ */
static double hour_number(const HourRecord *r)
{
    return (((r->year * 12.0 + (r->month - 1)) * 31.0) + (r->day - 1)) * 24.0
           + r->hour;
}

double time_step_hours(const Dataset *d)
{
    double step = 0.0;                      /* 0 means "not found yet" */

    for (int i = 1; i < d->n; i++) {
        double gap = hour_number(&d->rec[i]) - hour_number(&d->rec[i - 1]);
        if (gap > 0.0 && (step == 0.0 || gap < step)) {
            step = gap;
        }
    }
    if (step == 0.0) {
        step = 1.0;
    }
    return step;
}


/* ------------------------------------------------------------
   4. ANNUAL ENERGY (kWh)
   For each valid row:
       power (kW)  = kWp x (irradiance / 1000) x PERF_RATIO
       energy(kWh) = power x time step (h)
   Then add them all up.
   Rows with valid == 0 are skipped (they have no usable number).
   ------------------------------------------------------------ */
double annual_generation_kwh(const Dataset *d, double kwp)
{
    double sum = 0.0;
    double dt  = time_step_hours(d);

    if (kwp <= 0.0 || d->n <= 0) {
        return 0.0;
    }
    for (int i = 0; i < d->n; i++) {
        if (d->rec[i].valid == 0) {
            continue;                       /* skip bad rows */
        }
        double power_kw = kwp * (d->rec[i].irradiance / 1000.0) * PERF_RATIO;
        sum += power_kw * dt;
    }
    return sum;
}


/* ------------------------------------------------------------
   5. SPECIFIC YIELD (kWh per kWp per year)
   Formula: annual kWh / kWp
   Trick: if kWp = 1, then annual kWh and specific yield are the
   same number, so we reuse annual_generation_kwh with 1 kWp.
   This also avoids dividing by zero.
   ------------------------------------------------------------ */
double specific_yield(const Dataset *d)
{
    return annual_generation_kwh(d, 1.0);
}


/* ------------------------------------------------------------
   EXTRA A: count the rows that were skipped (valid == 0)
   M5 can print this in the report.
   ------------------------------------------------------------ */
int count_invalid_rows(const Dataset *d)
{
    int bad = 0;
    for (int i = 0; i < d->n; i++) {
        if (d->rec[i].valid == 0) {
            bad++;
        }
    }
    return bad;
}


/* ------------------------------------------------------------
   EXTRA B: energy for each month (kWh)
   out[0] = January ... out[11] = December
   Same formula as annual_generation_kwh, but the sum is
   split by month. M5 uses this for monthly.csv and the plots.
   ------------------------------------------------------------ */
void monthly_generation_kwh(const Dataset *d, double kwp, double out[12])
{
    double dt = time_step_hours(d);

    for (int m = 0; m < 12; m++) {
        out[m] = 0.0;
    }
    if (kwp <= 0.0) {
        return;
    }
    for (int i = 0; i < d->n; i++) {
        int m = d->rec[i].month - 1;        /* month 1..12 -> index 0..11 */

        if (d->rec[i].valid == 0 || m < 0 || m > 11) {
            continue;
        }
        out[m] += kwp * (d->rec[i].irradiance / 1000.0) * PERF_RATIO * dt;
    }
}


/* ------------------------------------------------------------
   EXTRA C: PRINT M2 SUMMARY
   One function M5 can call for the report.
   Shows the results AND how many rows were skipped.
   ------------------------------------------------------------ */
void print_m2_summary(const Dataset *d, const Panel *p, double site_area_m2)
{
    int    n     = panels_that_fit(site_area_m2, p);
    double kwp   = array_kwp(n, p);
    int    bad   = count_invalid_rows(d);
    double month[12];

    monthly_generation_kwh(d, kwp, month);

    printf("\n===== M2 CAPACITY AND YIELD =====\n");
    printf("Site area            : %.1f m2\n", site_area_m2);
    printf("Panel                : %s (%.0f W, %.3f m2)\n",
           p->name, p->rated_w, panel_area_m2(p));
    printf("Panels that fit      : %d\n", n);
    printf("System size          : %.2f kWp\n", kwp);

    if (d->n <= 0) {
        printf("No data rows loaded, so no yield can be calculated.\n");
        return;
    }

    printf("Rows used            : %d\n", d->n - bad);
    printf("Rows skipped (bad)   : %d\n", bad);
    printf("Time step            : %.1f h\n", time_step_hours(d));
    printf("Annual generation    : %.2f kWh\n", annual_generation_kwh(d, kwp));
    printf("Specific yield       : %.2f kWh/kWp\n", specific_yield(d));
    printf("Monthly kWh          :");
    for (int m = 0; m < 12; m++) {
        printf(" %.1f", month[m]);
    }
    printf("\n");
}
