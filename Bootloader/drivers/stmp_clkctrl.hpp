/**
 * @file Bootloader/drivers/stmp_clkctrl.hpp
 * @brief STMP3770 clock-control driver.
 */
#pragma once

#include <stdint.h>

class Clk {
public:
    static void setCPUDivider(uint32_t div);
    static void setHCLKDivider(uint32_t div);
    static void setCPUFracDivider(uint32_t div);
    static void getCoreFreqDIV(uint32_t *CPU_DIV, uint32_t *CPU_Frac, uint32_t *HCLK_DIV);

    static void setSlowMinFrac(uint8_t frac);
    static void enterSlow();
    static void exitSlow();
    static void slowEnable(int mode);

    static void init();

private:
    static uint8_t min_cpu_frac_sd;

    [[gnu::always_inline]] static void PLLEnable(bool enable);
    [[gnu::always_inline]] static void setCPU_HFreqDomain(bool enable);
    [[gnu::always_inline]] static void enableUSBClock(bool enable);
};
