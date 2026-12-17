/**
 * @file System/Drivers/SystemFs.cpp
 * @brief Filesystem initialization and formatting
 */

#include "SystemFs.h"

#include "FreeRTOS.h"
#include "task.h"

static FATFS *g_filesystem;

FRESULT SystemFSInit(void) {
    if (g_filesystem == nullptr) {
        g_filesystem = static_cast<FATFS *>(pvPortMalloc(sizeof(FATFS)));
        if (g_filesystem == nullptr) {
            return FR_NOT_ENOUGH_CORE;
        }
    }

    return f_mount(g_filesystem, FS_FLASH_PATH, 1);
}

FRESULT SystemFSFormat(void) {
    BYTE *work = static_cast<BYTE *>(pvPortMalloc(FF_MAX_SS));
    if (work == nullptr) {
        return FR_NOT_ENOUGH_CORE;
    }

    FRESULT result = f_mkfs(FS_FLASH_PATH, nullptr, work, FF_MAX_SS);
    vPortFree(work);
    if (result != FR_OK) {
        return result;
    }

    return SystemFSInit();
}

void SystemFSDeInit(void) {
    if (g_filesystem != nullptr) {
        f_mount(nullptr, FS_FLASH_PATH, 0);
        vPortFree(g_filesystem);
        g_filesystem = nullptr;
    }
}
