#pragma once

#include <stdint.h>

typedef uint8_t BYTE;
typedef uint16_t WORD;
typedef uint32_t UINT;
typedef uint32_t LBA_t;
typedef char TCHAR;

typedef enum {
    FR_OK = 0,
    FR_DISK_ERR = 1,
    FR_NOT_ENOUGH_CORE = 17
} FRESULT;

typedef struct {
    uintptr_t reserved[32];
} FATFS;

typedef struct {
    uintptr_t reserved[32];
} FIL;

#define FF_MAX_SS 2048

FRESULT f_mount(FATFS *filesystem, const TCHAR *path, BYTE immediate);
FRESULT f_mkfs(const TCHAR *path, const void *options, void *work, UINT work_size);
FRESULT f_lseek(FIL *file, uint32_t offset);
FRESULT f_read(FIL *file, void *buffer, UINT bytes_to_read, UINT *bytes_read);
