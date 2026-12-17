#pragma once

class UI_Display;

#define CALC_EXIT_HOME      0
#define CALC_EXIT_SHUTDOWN  1

/* Temporary M2 placeholder — replaced by full Native CalcApp in Milestone 3. */
static inline int RunNativeCalc(UI_Display *disp) {
    (void)disp;
    return CALC_EXIT_HOME;
}
