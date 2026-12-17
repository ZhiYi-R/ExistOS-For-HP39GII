/**
 * @file System/Fs/SystemFs.h
 * @brief Filesystem initialization
 */

#pragma once

#include "ff.h"


#ifdef __cplusplus
extern "C" {
#endif
FRESULT SystemFSInit(void);
FRESULT SystemFSFormat(void);
void SystemFSDeInit(void);
#ifdef __cplusplus
}
#endif

#define FS_FLASH_PATH        "/"
#define FS_LVGL_FLASH_PATH   "A:"

#define FS_SYSTEM_PATH       "System"
#define FS_FONTS_PATH        "fonts"

