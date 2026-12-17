/**
 * @file Bootloader/drivers/stmp_rtc.cpp
 * @brief STMP3770 RTC driver implementation.
 */

#include "stmp_rtc.hpp"

#include "reg_model.hpp"


inline uint32_t Rtc::getSeconds()
{
    return reg::RTC_SECONDS::B().COUNT;
}

inline void Rtc::setSeconds(uint32_t s)
{
    while (reg::RTC_STAT::B().NEW_REGS);
    reg::RTC_SECONDS::wr(s);
    while (reg::RTC_STAT::B().NEW_REGS);
}

void Rtc::init()
{
    while (reg::RTC_STAT::B().NEW_REGS);

    reg::RTC_PERSISTENT0::B().XTAL32KHZ_PWRUP = 1;

    while (reg::RTC_STAT::B().NEW_REGS);

    reg::RTC_PERSISTENT0::B().CLOCKSOURCE = 1;

    while (reg::RTC_STAT::B().NEW_REGS);

    reg::RTC_PERSISTENT0::B().AUTO_RESTART = 0;

    while (reg::RTC_STAT::B().NEW_REGS);

    reg::RTC_PERSISTENT0::B().DISABLE_PSWITCH = 1;

    while (reg::RTC_STAT::B().NEW_REGS);
}

// C entry points referenced from vectors.c and start.cpp.
extern "C" uint32_t rtc_get_seconds()
{
    return Rtc::getSeconds();
}

extern "C" void rtc_set_seconds(uint32_t s)
{
    Rtc::setSeconds(s);
}
