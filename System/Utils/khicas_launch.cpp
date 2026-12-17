/**
 * @file System/Utils/khicas_launch.cpp
 * @brief KhiCAS launcher: runs a full KhiCAS session from System/Core/main.cpp.
 */

#include <stdlib.h>

#include "ff.h"
#include "Apps/user/khicas/kcasporing_gl.h"

#include "../External/KhiCAS/khicas/iostream_sub.h"
#include "giac.h"
#include "gen.h"

#include "sys_llapi.h"

#include "SystemFs.h"
#include "SysConf.h"

uint32_t getCurStackAdr();
extern "C" void khicasStopHelpers();

volatile bool interrupted = false;
volatile bool ctrl_c = false;

namespace giac {

unsigned int rtc_get_tick_ms()
{
    return ll_get_time_ms();
}

stdostream cout;

}

// Defined in System/Apps/user/khicas/khicas_repl.cpp.
int khicas_repl(int isAppli, unsigned short OptionNum);

extern bool khicasRunning;

void khicasLaunch()
{
    khicasRunning = true;

    if (vGL_Initialize() != 0)
    {
        khicasRunning = false;
        return;
    }

    FRESULT fr = f_mkdir("/xcas");
    if (fr != FR_OK)
    {
        if (fr != FR_EXIST) {
            std::cout << "Failed to create dir /xcas, " << fr << std::endl;
        }
    }
    printf("KhiCAS STACK ADDR:%08x\n", getCurStackAdr());

    khicas_repl(0, 0);

    // Stop helper tasks before releasing framebuffers in vGL_Release().
    khicasStopHelpers();

    vGL_Release();
}
