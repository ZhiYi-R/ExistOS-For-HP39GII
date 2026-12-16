/**
 * @file System/Utils/newlib_stub.c
 * @brief Newlib C library stubs
 */




#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/times.h>
#include <sys/types.h>
#include <unistd.h>
#include <malloc.h>

#include "sys_llapi.h"

#include "FreeRTOS.h"
#include "SysConf.h"
#include "task.h"

// Newlib syscall stubs + _sbrk/heap + malloc wrappers — all resolved by C name
// (newlib, the linker's --wrap=malloc/free, FreeRTOS). Keep C linkage under C++.
extern "C" {

#undef errno
extern int errno;

extern char __HEAP_START asm("__HEAP_START");

void __sync_synchronize() {
}

static char *heap = NULL;
extern uint32_t SwapMemorySize;
extern bool MemorySwapEnable;
extern uint32_t OnChipMemorySize;

caddr_t _sbrk(int incr) {
    if (heap == NULL) {
        heap = &__HEAP_START;
    }

    char *prev_heap = heap;
    const uint32_t heap_start = (uint32_t)&__HEAP_START;
    const uint32_t heap_end =
        RAM_BASE + OnChipMemorySize + (MemorySwapEnable ? SwapMemorySize : 0);

    if (incr >= 0) {
        if ((uint32_t)heap > heap_end || (uint32_t)incr > heap_end - (uint32_t)heap) {
            ll_put_str(MemorySwapEnable ? "SWAP HEAP NOMEM !\n" : "EXT HEAP NOMEM !\n");
            errno = ENOMEM;
            return (caddr_t)-1;
        }
        heap += incr;
    } else {
        const uint32_t decrement = (uint32_t)(-(incr + 1)) + 1;
        if ((uint32_t)heap < heap_start || decrement > (uint32_t)heap - heap_start) {
            errno = ENOMEM;
            return (caddr_t)-1;
        }
        heap -= decrement;
    }

    return (caddr_t)prev_heap;
}

size_t getOnChipHeapAllocated() {
    const uint32_t heap_start = (uint32_t)&__HEAP_START;
    const uint32_t onchip_end = RAM_BASE + OnChipMemorySize;
    if ((heap == NULL) || ((uint32_t)heap <= heap_start)) {
        return 0;
    }
    if ((uint32_t)heap >= onchip_end) {
        return onchip_end - heap_start;
    }
    return (uint32_t)heap - heap_start;
}

size_t getSwapMemHeapAllocated() {
    const uint32_t onchip_end = RAM_BASE + OnChipMemorySize;
    if ((heap != NULL) && ((uint32_t)heap > onchip_end)) {
        return (uint32_t)heap - onchip_end;
    }
    return 0;
}

uint32_t getHeapAllocateSize() {
    struct mallinfo info = mallinfo();
    return info.uordblks;
}

/**
size_t xPortGetFreeHeapSize( void )
{
        return HEAP_END - (uint32_t)heap;
}

size_t xPortGetTotalHeapSize( void )
{
        return HEAP_END - (uint32_t)(&__HEAP_START);
}
*/

uint32_t getHeapAddr() {
    return (uint32_t)heap;
}

int _close_r(struct _reent *pReent, int fd) {
    pReent->_errno = ENOTSUP;
    return -1;
}

int _execve_r(struct _reent *pReent, const char *filename, char *const *argv, char *const *envp) {
    pReent->_errno = ENOTSUP;
    return -1;
}

int _fork_r(struct _reent *pReent) {
    pReent->_errno = ENOTSUP;
    return -1;
}

int _getpid_r(struct _reent *pReent) {
    pReent->_errno = ENOTSUP;
    return -1;
}

int _isatty_r(struct _reent *pReent, int file) {
    pReent->_errno = ENOTSUP;
    return -1;
}

int _isatty(int file) {
    return -1;
}

int _kill_r(struct _reent *pReent, int pid, int signal) {
    pReent->_errno = ENOTSUP;
    return -1;
}

_CLOCK_T_ _times_r(struct _reent *pReent, struct tms *tbuf) {
    pReent->_errno = ENOTSUP;
    // ll_putStr("GET TIME\n");
    return -1;
}

int _wait_r(struct _reent *pReent, int *wstat) {
    pReent->_errno = ENOTSUP;
    return -1;
}

int _gettimeofday_r(struct _reent *pReent, struct timeval *__tp, void *__tzp) {
    pReent->_errno = ENOTSUP;

    printf("GET _gettimeofday_r\n");
    return -1;
}

char *getcwd(char *buf, size_t size) {

    return NULL;
}

void abort(void) {
    // Abort called
    printf("abort\n");
    while (1)
        ;
}

void _exit(int i) {
    printf("_exit\n");
    while (1)
        ;
}

void *__wrap_malloc(size_t sz) {
    void *mem;
    vTaskSuspendAll();

    // ll_put_str("malloc\n");

    mem = _malloc_r(_impure_ptr, sz);
    (void)xTaskResumeAll();

    return mem;
}

void __wrap_free(void *m) {
    // ll_put_str("free\n");

    vTaskSuspendAll();

    _free_r(_impure_ptr, m);

    (void)xTaskResumeAll();
}

}  // extern "C"