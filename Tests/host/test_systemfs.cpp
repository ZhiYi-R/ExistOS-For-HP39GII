#include <cassert>
#include <cstdint>
#include <cstring>

#include "ff.h"
#include "sys_llapi.h"
#include "SystemFs.h"

static int mount_calls;
static int sync_calls;
static FATFS *mounted_filesystem;
static FRESULT mount_result;
static const TCHAR *last_mount_path;
static BYTE last_mount_immediate;

FRESULT f_mount(FATFS *filesystem, const TCHAR *path, BYTE immediate) {
    ++mount_calls;
    mounted_filesystem = filesystem;
    last_mount_path = path;
    last_mount_immediate = immediate;
    return mount_result;
}

int32_t ll_flash_sync(void) {
    ++sync_calls;
    return 0;
}

int main() {
    assert(!SystemFSIsMounted());
    assert(GetFsObj() != nullptr);

    // Failed mount leaves filesystem unmounted
    mount_result = FR_DISK_ERR;
    SystemFSInit();
    assert(mount_calls == 1);
    assert(!SystemFSIsMounted());
    assert(mounted_filesystem == GetFsObj());
    assert(std::strcmp(last_mount_path, FS_FLASH_PATH) == 0);
    assert(last_mount_immediate == 1);

    // DeInit when unmounted is a no-op
    SystemFSDeInit();
    assert(mount_calls == 1);
    assert(sync_calls == 0);

    // Successful mount sets mounted flag; second init is idempotent
    mount_result = FR_OK;
    SystemFSInit();
    assert(mount_calls == 2);
    assert(SystemFSIsMounted());
    assert(mounted_filesystem == GetFsObj());

    SystemFSInit();
    assert(mount_calls == 2);
    assert(SystemFSIsMounted());

    // DeInit unmounts and flushes flash cache
    SystemFSDeInit();
    assert(mount_calls == 3);
    assert(mounted_filesystem == nullptr);
    assert(last_mount_immediate == 0);
    assert(sync_calls == 1);
    assert(!SystemFSIsMounted());

    // Manual mount flag update (used by UI format path) is respected by DeInit
    SystemFSSetMounted(true);
    assert(SystemFSIsMounted());
    SystemFSDeInit();
    assert(!SystemFSIsMounted());
    assert(sync_calls == 2);
}
