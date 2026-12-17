/**
 * @file Bootloader/drivers/display/stmp_lcdif.hpp
 * @brief STMP3770 LCDIF display controller driver.
 */
#pragma once

#include <stdint.h>

extern "C" void portDISP_ISR();

class Lcdif {
public:
    static void interfaceInit();
    static void setIndicate(int indicateBit, int batteryBit);
    static void readBackVRAM(uint32_t x_start, uint32_t y_start, uint32_t x_end, uint32_t y_end, uint8_t *buf);
    static void flushAreaBuf(uint32_t x_start, uint32_t y_start, uint32_t x_end, uint32_t y_end, uint8_t *buf);
    static void deviceInit();
    static void clean();
    static void setContrast(uint8_t contrast);

private:
    static inline uint64_t LCDIFFreq = 0;
    static inline volatile bool opaFinish = false;
    static inline uint8_t lineBuffer[256 + 4] __attribute__((aligned(4))) = {};  // SCREEN_WIDTH (256) + 4
    static inline int save_bat = 0;
    static inline int save_ind_bit = 0;

    [[gnu::always_inline]] static void DMAChainsInit();
    [[gnu::always_inline]] static void SetTiming();

    friend void ::portDISP_ISR();
};
