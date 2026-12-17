/**
 * @file Bootloader/drivers/stmp_power.hpp
 * @brief STMP3770 power and charger driver.
 */
#pragma once

class Power {
public:
    static void init();
    static void chargeEnable(bool enable);
    static void powerOff();
};
