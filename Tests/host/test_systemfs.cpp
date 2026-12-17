#include <cassert>
#include <cstdlib>
#include <cstring>

#include "SystemFs.h"

static int mount_calls;
static int format_calls;
static bool fail_allocation;
static FATFS *mounted_filesystem;
static FRESULT mount_result;
static FRESULT format_result;
static const TCHAR *last_mount_path;
static BYTE last_mount_immediate;

void *pvPortMalloc(size_t size) {
    return fail_allocation ? nullptr : std::calloc(1, size);
}

void vPortFree(void *pointer) {
    std::free(pointer);
}

FRESULT f_mount(FATFS *filesystem, const TCHAR *path, BYTE immediate) {
    ++mount_calls;
    mounted_filesystem = filesystem;
    last_mount_path = path;
    last_mount_immediate = immediate;
    return mount_result;
}

FRESULT f_mkfs(const TCHAR *path, const void *options, void *work, UINT work_size) {
    ++format_calls;
    assert(std::strcmp(path, FS_FLASH_PATH) == 0);
    assert(options == nullptr);
    assert(work != nullptr);
    assert(work_size == FF_MAX_SS);
    return format_result;
}

int main() {
    mount_result = FR_OK;
    assert(SystemFSInit() == FR_OK);
    FATFS *filesystem = mounted_filesystem;
    assert(filesystem != nullptr);
    assert(std::strcmp(last_mount_path, FS_FLASH_PATH) == 0);
    assert(last_mount_immediate == 1);

    assert(SystemFSInit() == FR_OK);
    assert(mounted_filesystem == filesystem);
    assert(mount_calls == 2);

    format_result = FR_DISK_ERR;
    int mounts_before_format = mount_calls;
    assert(SystemFSFormat() == FR_DISK_ERR);
    assert(format_calls == 1);
    assert(mount_calls == mounts_before_format);

    format_result = FR_OK;
    mount_result = FR_OK;
    assert(SystemFSFormat() == FR_OK);
    assert(format_calls == 2);
    assert(mount_calls == mounts_before_format + 1);
    assert(mounted_filesystem == filesystem);

    SystemFSDeInit();
    assert(mounted_filesystem == nullptr);

    fail_allocation = true;
    mounts_before_format = mount_calls;
    assert(SystemFSInit() == FR_NOT_ENOUGH_CORE);
    assert(mount_calls == mounts_before_format);
    assert(SystemFSFormat() == FR_NOT_ENOUGH_CORE);
}
