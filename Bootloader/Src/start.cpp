/**
 * @file Bootloader/Src/start.cpp
 * @brief Bootloader startup and initialization
 */


#include <stdio.h>

#include "reg_model.hpp"

#include "SystemConfig.h"

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include "tusb.h"
#include "usbd.h"

#include "FTL_up.hpp"
#include "stmp_clkctrl.hpp"
#include "stmp_board.hpp"
#include "stmp_lradc.hpp"
#include "stmp_power.hpp"
#include "stmp_gpio.hpp"
#include "display_up.hpp"
#include "stmp_lcdif.hpp"
#include "keyboard_up.h"
#include "llapi.h"
#include "llapi_code.h"
#include "mtd_up.hpp"
#include "stmp_rtc.hpp"
#include "vmMgr.h"

#include "debug.h"

#ifndef CONFIG_ENABLE_USB_CHARGING
#define CONFIG_ENABLE_USB_CHARGING 0
#endif

#include "stmp37xxNandConf.h"
#include "stmp_NandControlBlock.h"

#include "reg_model.hpp"

#include "logo.h"
#include "boot/core/boot_manager.h"
#include "boot/services/services.h"

// C entry points referenced by boot_manager.c, FreeRTOS, vectors.c, and drivers.
extern "C" {
void _startup();
void vApplicationIdleHook(void);
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName);
void vApplicationMallocFailedHook(void);
void vApplicationGetTimerTaskMemory(StaticTask_t **ppxTimerTaskTCBBuffer,
                                    StackType_t **ppxTimerTaskStackBuffer,
                                    uint32_t *pulTimerTaskStackSize);
void waitIRQ(int r);
void VM_Unconscious(TaskHandle_t task, const char *res, uint32_t address);
void parseCDCCommand(char *cmd);
int capt_ON_Key(int ck, int cp);
}

TaskHandle_t pDispTask = NULL;
TaskHandle_t pStatusPrintTask = NULL;
TaskHandle_t pSysTask = NULL;
TaskHandle_t pLLAPITask = NULL;
TaskHandle_t pKevSvcTask = NULL;
TaskHandle_t pUSBLOGTask = NULL;
TaskHandle_t pLLIRQTask = NULL;
TaskHandle_t pLLIOTask = NULL;
TaskHandle_t pBattmon = NULL;
TaskHandle_t pMainThread = NULL;

extern uint32_t g_mtd_write_cnt;
extern uint32_t g_mtd_read_cnt;
extern uint32_t g_mtd_erase_cnt;
extern uint32_t g_mtd_ecc_cnt;
extern uint32_t g_mtd_ecc_fatal_cnt;

uint32_t CurMount = 0;
uint32_t g_FTL_status = 10;
bool g_sysfault_auto_reboot = true;
uint32_t g_MSC_Configuration = MSC_CONF_OSLOADER_EDB;

enum : UBaseType_t {
    // Guest VM task and periodic background services share priority 2 so
    // time-slicing still runs battery/log updates while ExistOS.sys is active.
    PRIORITY_SYSTEM = 2,
    PRIORITY_BACKGROUND = 2,
    // Virtual IRQ delivery sits between System and LLAPI.
    PRIORITY_LLIRQ = 3,
    // Tasks that may dereference guest VM addresses MUST stay strictly below
    // PRIORITY_VM so Data/Prefetch Aborts immediately preempt into vVMMgrSvc.
    PRIORITY_LLAPI = 4,
    PRIORITY_DISPLAY_RUN = 4,
    // Input/hotkey monitoring stays responsive above LLAPI/System.
    PRIORITY_INPUT = 5,
    // VM page-fault server and USB stack stay above all VM-touching tasks and
    // below the storage drivers they call.
    PRIORITY_VM = 6,
    PRIORITY_USB = 6,
    PRIORITY_FTL = 7,
    PRIORITY_MTD = 8,
    // Boot splash runs on physical RAM only before handing off to ExistOS.sys.
    PRIORITY_DISPLAY_BOOT = configMAX_PRIORITIES - 1
};

extern uint32_t volatile g_latest_key_status;
volatile uint32_t g_vm_status = VM_STATUS_SUSPEND;
bool vm_needto_reset = false;

/// char pcWriteBuffer[4096 + 1024];
uint32_t HCLK_Freq;

extern uint32_t g_page_vram_fault_cnt;
extern uint32_t g_page_vrom_fault_cnt;
extern uint32_t g_page_vrom_soft_fault_cnt;

uint32_t g_core_temp, g_batt_volt;
uint32_t g_core_cur_freq_mhz = 1;

uint32_t check_frequency() {
    volatile uint32_t s0;
    volatile uint32_t s1;
    s0 = *((volatile uint32_t *)0x8001C020);
    vTaskDelay(pdMS_TO_TICKS(1000));
    s1 = *((volatile uint32_t *)0x8001C020);
    return (s1 - s0) / 1;
}

float mem_cr = 0;
uint32_t g_mem_comp_rate[16];
uint32_t g_mem_comp_rate_ptr = 0;
void printTaskList() {
    /*
    vTaskList((char *)&pcWriteBuffer);
    printf("=================OS Loader TASK==================\r\n");
    printf("Task Name         Task Status   Priority   Stack   ID\n");
    printf("%s\n", pcWriteBuffer);
    printf("Task Name                Running Count           CPU %%\n");
    vTaskGetRunTimeStats((char *)&pcWriteBuffer);
    printf("%s\n", pcWriteBuffer);
    printf("Status:  X-Running  R-Ready  B-Block  S-Suspend  D-Delete\n");
    */
    printf("Free PhyMem:   %d Bytes\n", (unsigned int)xPortGetFreeHeapSize());

    printf("=================OS Loader Info==================\r\n");
    printf("VRAM PageFault:   %lu \n", g_page_vram_fault_cnt);
    printf("VROM PageFault:   %lu \n", g_page_vrom_fault_cnt);
    printf("VROM SoftFault:   %lu \n", g_page_vrom_soft_fault_cnt);
    printf("HCLK Freq:%lu MHz\n", HCLK_Freq / 1000000);
    printf("CPU Freq:%lu MHz\n", g_core_cur_freq_mhz);
    printf("Flash IO_Writes:%lu\n", g_mtd_write_cnt);
    printf("Flash IO_Reads:%lu\n", g_mtd_read_cnt);
    printf("Flash IO_Erases:%lu\n", g_mtd_erase_cnt);
    printf("Flash ECC Count:%lu\n", g_mtd_ecc_cnt);
    printf("Flash ECC FATAL:%lu\n", g_mtd_ecc_fatal_cnt);
    printf("Batt Charge:%d\n", reg::POWER_STS::B().CHRGSTS);
    printf("PWD_BATTCHRG:%d\n", reg::POWER_CHARGE::B().PWD_BATTCHRG);
    printf("RTC:%lu\n", rtc_get_seconds());

    for (int i = 0; i < 16; i++) {
        mem_cr += g_mem_comp_rate[i];
    }
    mem_cr /= 16.0f;
    mem_cr /= 100.0f;
    printf("Memory Compression Rate:%d.%02d\n", (int)mem_cr, (int)(mem_cr * 100.0f));
    printf("=============================================\r\n\n");

    // #include "cdmp.h"
    // cdmp_dump_layout();
}

void vTask1(void *pvParameters) {
    // printf("Start vTask1\n");
    int c = 0;
    for (;;) {
        HCLK_Freq = check_frequency();
        g_core_cur_freq_mhz = (HCLK_Freq / 1000000) * (*((uint32_t *)0x80040030) & 0x1F);
        c++;
        if (c == 30) {
            printTaskList();
            c = 0;
        }
    }
}

static void getKey(uint32_t *key, uint32_t *press) {
    {
        *key = g_latest_key_status & 0xFFFF;
        *press = g_latest_key_status >> 16;
    }
}

static uint32_t waitAnyKey() {
    uint32_t key = 0;
    uint32_t lkey = 0;

    key = g_latest_key_status & 0xFFFF;
    lkey = key;
    do {
        vTaskDelay(pdMS_TO_TICKS(30));
        key = g_latest_key_status & 0xFFFF;
    } while (key == lkey);
    return key;
}

extern bool g_vm_inited;
uint32_t *bootAddr;
uint32_t *atagsAddr;
bool isInterrupted = false;
void System(void *par) {
    bootAddr = (uint32_t *)VM_ROM_BASE;

    // vTaskDelay(pdMS_TO_TICKS(5000));
    INFO("Booting...\n");
    // Display::clean();

    // Display::fillBox(32, 32, 224, 64, 128);
    Display::flushArea(103, 32, 152, 56, (uint8_t *)&logo, false);
    // Display::putStr(64, 42, "System Booting...", 255, 128, 16);

    for (int i = 90; i <= 120; ++i)
        Display::fillBox(i - 2, 84, i, 92, 72);

    // Display::putStr(64, 16 * 2, "System Booting...", 255, 32, 16);
    // Display::putStr(64, 16 * 3, "Waiting for Flash GC...", 255, 32, 16);

    vTaskDelay(pdMS_TO_TICKS(100));
    uint32_t k;
    uint32_t kp;
    getKey(&k, &kp);
    if ((k == KEY_F2) && kp) {
        Clk::slowEnable(false);
        tud_disconnect();

        Display::fillBox(32, 32, 224, 64, 128);
        Display::putStr(80, 42, "USB MSC Mode", 255, 128, 16);
        Display::putStr(42, 8, "Press [Views] to exit", 128, 255, 16);

        vTaskDelay(pdMS_TO_TICKS(200));
        g_MSC_Configuration = MSC_CONF_SYS_DATA;
        vTaskDelay(pdMS_TO_TICKS(10));
        tud_connect();

        while (1) {
            vTaskDelay(pdMS_TO_TICKS(200));
            getKey(&k, &kp);
            if ((k == KEY_VIEWS) && kp) {
                Ftl::sync();

                tud_disconnect();

                Display::fillBox(42, 8, 210, 24, 255);
                Display::fillBox(32, 32, 224, 64, 255);
                Display::flushArea(103, 32, 152, 56, (uint8_t *)&logo, false);
                // Display::putStr(64, 42, "System Booting...", 255, 128, 16);

                g_MSC_Configuration = MSC_CONF_OSLOADER_EDB;
                vTaskDelay(pdMS_TO_TICKS(10));
                tud_connect();
                break;
            }
        }
    }

    for (int i = 120; i <= 150; ++i)
        Display::fillBox(i - 2, 84, i, 92, 72);

    if (((*bootAddr != 0xEF5AE0EF) || (*(bootAddr + 1) != 0xFECDAFDE)) || (isInterrupted = Keyboard::isKeyDown(KEY_F3))) {
        Clk::slowEnable(false);
        // Display::clean();
        // Display::putStr(0, 16 * 0, "========[Exist OS Loader]======", 0, 255, 16);
        // Display::putStr(0, 16 * 1, "Could not find the System!", 0, 255, 16);

        Display::fillBox(32, 32, 224, 64, 128);
        Display::fillBox(48, 80, 208, 96, 255);
        Display::putStr(54, 42, (char *)((int)isInterrupted ? " Boot  Interrupted  " : "No System Installed "), 255, 128, 16);

        // Display::fillBox(0, 0, 255, 126, 255);

        // Display::fillBox(103, 16, 153, 66, 32);

        // Display::fillBox(128, 16, 153, 41, 128);

        for (int i = 16; i >= 0; --i) {
            Display::fillBox(115, 76, 141, 128, 255);
            Display::fillBox(123, 112 + i, 132, 128 + i, 128);
            Display::fillBox(120, 76 + i, 136, 80 + i, 192);
            Display::fillBox(115, 80 + i, 141, 112 + i, 0);
            vTaskDelay(pdMS_TO_TICKS(4 * (16 - i)));
        }

        g_vm_status = VM_STATUS_SUSPEND;
        vTaskSuspend(NULL);
    }

    for (int i = 150; i <= 180; ++i)
        Display::fillBox(i - 2, 84, i, 92, 72);

    Clk::setCPUDivider(CPU_DIVIDE_NORMAL);
    bootAddr += 4;
    atagsAddr = (uint32_t *)(VM_ROM_BASE + (4234 - 1984) * 2048);
    // 1984 is the System page in options of Updater
    //atagsAddr = (uint32_t *)(VM_ROM_BASE + 3000 * 2048);

    g_vm_status = VM_STATUS_RUNNING;

    for (int i = 180; i <= 202; ++i)
        Display::fillBox(i - 2, 84, i, 92, 72);

    vTaskPrioritySet(pDispTask, PRIORITY_DISPLAY_RUN);

    __asm volatile("mrs r1,cpsr_all");
    __asm volatile("bic r1,r1,#0x1f");
    __asm volatile("orr r1,r1,#0x10");
    __asm volatile("msr cpsr_all,r1");

    __asm volatile("mov r13,#0x02000000");
    __asm volatile("add r13,#0x00040000"); // VM_RAM_BASE + 256KB - 4
    __asm volatile("sub r13,#0x00000040"); // VM_RAM_BASE + 256KB - 0x40

    __asm volatile("mov r0,#0");

    __asm volatile("mov r1,#0x02300000"); // machine type id
    __asm volatile("add r1,#0x00023000");

    __asm volatile("ldr r2,=atagsAddr"); // atags/dtb pointer
    __asm volatile("ldr r2,[r2]");

    __asm volatile("ldr r4,=bootAddr");
    __asm volatile("ldr r4,[r4]");
    __asm volatile("mov pc,r4");

    while (1)
        ;
}

bool VMsavedIrq;
void VMSuspend() {
    if (g_vm_status == VM_STATUS_SUSPEND) {
        return;
    }
    if (pSysTask && pLLAPITask && pLLIRQTask) {

        vTaskSuspend(pLLIRQTask);
        vTaskSuspend(pLLAPITask);
        vTaskSuspend(pSysTask);
        VMsavedIrq = LLIRQ_enable(false);
        LLIRQ_ClearIRQs();

        g_vm_status = VM_STATUS_SUSPEND;
        // vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void VMResume() {
    if (g_vm_status == VM_STATUS_RUNNING) {
        return;
    }
    if (pSysTask && pLLAPITask && pLLIRQTask) {
        LLIRQ_ClearIRQs();
        LLIRQ_enable(VMsavedIrq);
        vTaskResume(pLLIRQTask);
        vTaskResume(pLLAPITask);
        vTaskResume(pSysTask);

        g_vm_status = VM_STATUS_RUNNING;
    }
}

void VM_Unconscious(TaskHandle_t task, const char *res, uint32_t address) {
    char buf[32];

    // if ((task == pSysTask) && g_sysfault_auto_reboot)
    {

        vTaskSuspend(pLLIRQTask);
        vTaskSuspend(pLLAPITask);
        LLIRQ_enable(false);

        uint32_t *pRegFrame = NULL;
        if (task != NULL) {
            pRegFrame = (uint32_t *)(((uint32_t *)task)[1]);
            pRegFrame -= 16;
        }

        Display::clean();
        Display::fillBox(4, 4, 252, 20, 0);
        Display::putStr(16, 5, "System Panic! ", 255, 0, 16);
        Display::fillBox(8, 24, 248, 120, 208);

        if (res != NULL && res[0]) {
            snprintf(buf, sizeof(buf), "%s ", res);
            Display::putStr(240 - 8 * strlen(buf), 5, buf, 208, 0, 16);
        }

        Display::putStr(24, 16 * 2 - 8, "[ON+F5] > Maintenance Menu", 96, 208, 16);
        /*
                for(i = 0; i < 4; i++){
                    memset(buf, 0, sizeof(buf));
                    sprintf(buf, "%08lx %08lx ", pRegFrame[12 + i], pRegFrame[i]);
                    Display::putStr(56, 16 * (i + 2), buf, 0, 208, 16);
                }
                memset(buf, 0, sizeof(buf));
                sprintf(buf, "%08lx %08lx ", pRegFrame[-1], address);
                Display::putStr(56, 96, buf, 0, 208, 16);
        */

        if (pRegFrame != NULL) {
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "R12:%08lx  R0:%08lx ", pRegFrame[12], pRegFrame[0]);
            Display::putStr(24, 16 * 3 - 8, buf, 0, 208, 16);

            memset(buf, 0, sizeof(buf));
            sprintf(buf, "R13:%08lx  R1:%08lx ", pRegFrame[13], pRegFrame[1]);
            Display::putStr(24, 16 * 4 - 8, buf, 0, 208, 16);

            memset(buf, 0, sizeof(buf));
            sprintf(buf, "R14:%08lx  R2:%08lx ", pRegFrame[14], pRegFrame[2]);
            Display::putStr(24, 16 * 5 - 8, buf, 0, 208, 16);

            memset(buf, 0, sizeof(buf));
            sprintf(buf, "R15:%08lx  R3:%08lx ", pRegFrame[15], pRegFrame[3]);
            Display::putStr(24, 16 * 6 - 8, buf, 0, 208, 16);

            memset(buf, 0, sizeof(buf));
            sprintf(buf, "CPSR:%08lx FAR:%08lx ", pRegFrame[-1], address);
            Display::putStr(24, 16 * 7 - 8, buf, 0, 208, 16);
        } else {
            memset(buf, 0, sizeof(buf));
            sprintf(buf, "FAR:%08lx ", address);
            Display::putStr(24, 16 * 3 - 8, buf, 0, 208, 16);
        }

        g_vm_status = VM_STATUS_UNCONSCIOUS;

        // portBoardReset();
    }
}

unsigned char blockChksum(char *block, unsigned int blockSize) {
    unsigned char sum = 0x5A;
    for (unsigned int i = 0; i < blockSize; i++) {
        sum += block[i];
    }
    return sum;
}

#define CDC_BINMODE_BUFSIZE 32768
bool transBinMode = false;
char *binBuf = NULL;
uint32_t cdcBlockCnt;
// Defined extern "C" in msc_disk.cpp / stmp37xxNandConf.cpp; declare them with C
// linkage here so this C++ caller resolves the unmangled symbols.
extern "C" void MscSetCmd(const char *cmd);
extern "C" void mkSTMPNandStructure(uint32_t OLStartBlock, uint32_t OLPages);
void parseCDCCommand(char *cmd) {
    if (strcmp(cmd, "PING") == 0) {
        Clk::slowEnable(false);

        vTaskSuspend(pMainThread);
        vTaskSuspend(pUSBLOGTask);
        vTaskSuspend(pDispTask);
        vTaskSuspend(pStatusPrintTask);
        vTaskSuspend(pKevSvcTask);
        vTaskSuspend(pBattmon);

        printf("CDC PING\n");
        MscSetCmd("PONG\n");

        VMSuspend();
        return;
    }

    if (strcmp(cmd, "RESETDBUF") == 0) {

        if (binBuf == NULL) {
            binBuf = (char *)VMMGR_GetCacheAddress();
        }
        printf("REC DATA BUF.\n");
        memset(binBuf, 0xFF, CDC_BINMODE_BUFSIZE);
        MscSetCmd("READY\n");

        return;
    }

    if (strcmp(cmd, "BUFCHK") == 0) {
        uint8_t chk = 0;
        if (binBuf == NULL) {
            binBuf = (char *)VMMGR_GetCacheAddress();
        }
        char res[16];

        chk = blockChksum(binBuf, CDC_BINMODE_BUFSIZE);
        // printf("CHKSUM:%02x\n", chk);
        sprintf(res, "CHKSUM:%02x\n", chk);
        MscSetCmd(res);

        return;
    }

    if (memcmp(cmd, "ERASEB", 6) == 0) {
        uint32_t erase_blk = 30;
        sscanf(cmd, "ERASEB:%lu", &erase_blk);
        printf("ERASEB:%lu\n", erase_blk);

        Mtd::erasePhyBlock(erase_blk);

        MscSetCmd("EROK\n");

        return;
    }

    if (memcmp(cmd, "PROGP", 5) == 0) {
        uint32_t prog_page = 1111;
        uint32_t wrMeta = 0;
        uint8_t mtbuff[32];
        sscanf(cmd, "PROGP:%lu,%lu", &prog_page, &wrMeta);
        printf("PROGP:%lu,%lu\n", prog_page, wrMeta);

        if (wrMeta) {
            // mtbuff = pvPortMalloc(19);
            memset(mtbuff, 0xFF, sizeof(mtbuff));
            mtbuff[1] = 0x00;
            mtbuff[2] = 0x53; // S
            mtbuff[3] = 0x54; // T
            mtbuff[4] = 0x4D; // M
            mtbuff[5] = 0x50; // P
        }

        for (int i = 0; i < CDC_BINMODE_BUFSIZE / 2048; i++) {
            if (wrMeta) {
                Mtd::writePhyPageWithMeta(prog_page + i, 6, (uint8_t *)&binBuf[i * 2048], mtbuff);
            } else {
                Mtd::writePhyPage(prog_page + i, (uint8_t *)&binBuf[i * 2048]);
            }
        }

        if (wrMeta) {
            // vPortFree(mtbuff);
        }

        MscSetCmd("PGOK\n");
        return;
    }

    if (memcmp(cmd, "MKNCB", 5) == 0) {
        uint32_t stblock = 0;
        uint32_t pages = 0;
        if (sscanf(cmd, "MKNCB:%lu,%lu", &stblock, &pages) != 2) {
            MscSetCmd("MKERR\n");
            return;
        }
        printf("MKNCB:%lu,%lu\n", stblock, pages);
        mkSTMPNandStructure(stblock, pages);
        MscSetCmd("MKOK\n");

        return;
    }

    if (strcmp(cmd, "REBOOT") == 0) {
        portBoardReset();
        return;
    }

    if (strcmp(cmd, "ERASEALL") == 0) {
        Mtd::eraseAllBlock();
        return;
    }

    if (strcmp(cmd, "MSCDATA") == 0) {
        tud_disconnect();
        Display::clean();
        Display::putStr(0, 0, "USB MSC Mode.", 0, 255, 16);
        vTaskDelay(pdMS_TO_TICKS(200));
        g_MSC_Configuration = MSC_CONF_SYS_DATA;
        vTaskDelay(pdMS_TO_TICKS(10));
        tud_connect();
        return;
    }
}

uint32_t g_CDC_TransTo = 100;
// Invoked when cdc when line state changed e.g connected/disconnected
void tud_cdc_line_state_cb(uint8_t itf, bool dtr, bool rts) {
    (void)itf;
    (void)rts;
    cdc_line_coding_t c;

    // connected
    if (dtr) {
        // print initial message when connected
        // tud_cdc_write_str("\r\nTinyUSB CDC MSC device example\r\n");
        printf("CDC RESET\n");
        // tud_cdc_write_flush();
    }
    tud_cdc_get_line_coding(&c);

    switch (c.bit_rate) {
    case 14400:

        printf("CDC LOADER PATH\n");
        g_CDC_TransTo = CDC_PATH_LOADER;
        // if(tud_cdc_write_available())
        {
            tud_cdc_write_str("USB CDC-ACM OPEN.\n");
            // tud_cdc_write_flush();
        }
        break;
    case 9600:
        printf("CDC SYS PATH\n");
        g_CDC_TransTo = CDC_PATH_SYS;
        break;
    case 38400:
        printf("CDC SCRCAP PATH\n");
        g_CDC_TransTo = CDC_PATH_SCRCAP;
        break;
    default:
        break;
    }

    tud_cdc_read_flush();
    transBinMode = rts;
    if (transBinMode) {
        cdcBlockCnt = 0;
        printf("CDC BIN MODE\n");
    } else {
        printf("CDC TEXT MODE\n");
    }
}

char cdc_path_loader_buffer[64];
// Invoked when CDC interface received data from host
void tud_cdc_rx_cb(uint8_t itf) {
    (void)itf;
    int32_t nRead = 0;

    if (g_CDC_TransTo == CDC_PATH_SYS) {
        nRead = tud_cdc_available();
        if (nRead) {
            LLIO_NotifySerialRxAvailable();
        }
    }

    if (g_CDC_TransTo == CDC_PATH_LOADER) {
        nRead = tud_cdc_available();
        if (nRead < (int32_t)sizeof(cdc_path_loader_buffer)) {
            tud_cdc_read(cdc_path_loader_buffer, sizeof(cdc_path_loader_buffer));
            cdc_path_loader_buffer[nRead] = 0;
            printf("cmd:%s\n", cdc_path_loader_buffer);

            if (strcmp(cdc_path_loader_buffer, "getstatus") == 0) {
                printTaskList();
                goto fin;
            }

            if (strcmp(cdc_path_loader_buffer, "poweroff") == 0) {
                Power::powerOff();
                goto fin;
            }

            if (strcmp(cdc_path_loader_buffer, "clearall") == 0) {
                Ftl::clearAllSector();
                printf("clear all sector.\n");
                goto fin;
            }
        }

    fin:
        tud_cdc_read_flush();
    }
}

static bool eraseDataMenu = false;
static bool transScr = false;
static int contrast_adj = 0;

void __attribute__((target("thumb"))) vMainThread_thumb_entry(void *pvParameters) {

    // vTaskDelay(pdMS_TO_TICKS(100));
    Clk::setHCLKDivider(2);
    Clk::setCPUDivider(2);

    // Lradc::enable(true, 7);
    //  Mtd::eraseAllBlock();
    //  while (g_FTL_status == 10) {
    //     vTaskDelay(pdMS_TO_TICKS(1000));
    // }

    printf("FTL Code:%lu\n", g_FTL_status);

    Lradc::convCh(7, 1);

    // g_CDC_TransTo = CDC_PATH_LOADER;
    //  vTaskDelay(pdMS_TO_TICKS(1000));
    /*
    printf("Batt. voltage:%d mv, adc:%d\n", portGetBatterVoltage_mv(), Lradc::convCh(7, 5));
    printf("VDDIO: %d mV\n", (int)(Lradc::convCh(6, 5) * 0.9));
    printf("VDD5V: %d mV\n", (int)(Lradc::convCh(5, 5) * 0.45 * 4));
    printf("Core Temp: %d ℃\n", (int)((Lradc::convCh(4, 5) - Lradc::convCh(3, 5)) * 1.012 / 4 - 273.15));
*/

    vTaskDelay(pdMS_TO_TICKS(1000));

    reg::POWER_5VCTRL::B().ENABLE_DCDC = 0;

    reg::POWER_CHARGE::B().CHRG_STS_OFF = 0;

    reg::POWER_CHARGE::B().BATTCHRG_I = 1 << 5;
    reg::POWER_CHARGE::B().STOP_ILIMIT = 0;

    reg::POWER_CHARGE::B().PWD_BATTCHRG = 1;
    reg::POWER_VDDDCTRL::B().DISABLE_FET = 1;

    // reg::POWER_VDDACTRL::B().DISABLE_FET = 1;
    // reg::POWER_VDDIOCTRL::B().DISABLE_FET = 1;

    for (;;) {

        vTaskDelay(pdMS_TO_TICKS(100));

        if (contrast_adj) {
            extern uint32_t g_lcd_contrast;
            g_lcd_contrast += contrast_adj;
            Lcdif::setContrast(g_lcd_contrast);
        }

        if (eraseDataMenu) {

            VMSuspend();
            Display::clean();

            uint8_t key;
            uint8_t op;
            op = 0;
            Display::fillBox(4, 4, 252, 20, 0);
            Display::putStr(36, 5, "Device Maintenance Menu ", 255, 0, 16);

            do {
                Display::fillBox(8, 24, 248, 120, 208);
                Display::putStr(36, 44, "[F1]  Clear System Data ", 32, 208, 16);
                Display::putStr(36, 60, "[F2]  Erase All Flash ", 32, 208, 16);
                Display::putStr(36, 76, "[F3]  Exit & Reboot ", 32, 208, 16);
                // Display::flushArea(20, 100, 39, 109, &logo, true);
                //  DisplayCircle(128, 64, 48, 129, true);

                vTaskDelay(pdMS_TO_TICKS(200));
                key = waitAnyKey();

                Display::fillBox(8, 24, 248, 120, 208);
                vTaskDelay(pdMS_TO_TICKS(200));
                if (key == KEY_F1) {
                    Display::putStr(16, 32, "Clear System Data?", 32, 208, 16);
                    // Display::putStr(16, 48, "User data will be erased! ", 128, 208, 16);
                    Display::putStr(16, 104, "[Enter]: YES    [Else]: NO ", 32, 208, 16);

                    // vTaskDelay(pdMS_TO_TICKS(200));
                    key = waitAnyKey();

                    Display::fillBox(8, 24, 248, 120, 208);
                    if (key == KEY_ENTER) {
                        Display::fillBox(32, 32, 224, 64, 128);
                        Display::putStr(48, 42, "Clearing System Data", 255, 128, 16);
                        Display::fillBox(48, 80, 208, 96, 200);
                        Display::fillBox(50, 82, 206, 94, 255);

                        // vTaskDelay(pdMS_TO_TICKS(500));
                        for (int i = FLASH_DATA_BLOCK; i < 1024; i++) {
                            Mtd::erasePhyBlock(i);
                            Display::fillBox(52, 84, 52 + i * 0.15, 92, 16);
                        }
                        op = 1;
                    }

                } else if (key == KEY_F2) {
                    Display::putStr(16, 32, "Erase ALL Flash? ", 32, 208, 16);
                    // Display::putStr(16, 48, "You need to ", 128, 208, 16);
                    // Display::putStr(16, 64, "reinstall firmware! ", 128, 208, 16);
                    Display::putStr(16, 104, "[Enter]: YES    [Else]: NO ", 32, 208, 16);

                    // vTaskDelay(pdMS_TO_TICKS(200));
                    key = waitAnyKey();

                    Display::fillBox(8, 24, 248, 120, 208);
                    if (key == KEY_ENTER) {
                        Display::fillBox(32, 32, 224, 64, 128);
                        Display::putStr(60, 42, "Erasing All Flash", 255, 128, 16);
                        Display::fillBox(48, 80, 208, 96, 200);
                        Display::fillBox(50, 82, 206, 94, 255);

                        // vTaskDelay(pdMS_TO_TICKS(500));
                        for (int i = 0; i < 1024; i++) {
                            Mtd::erasePhyBlock(i);
                            Display::fillBox(52, 84, 52 + i * 0.15, 92, 16);
                        }

                        // Display::fillBox(8, 24, 248, 120, 208);
                        // Display::putStr(30, 48, "ALL FLASH HAS BEEN ERASED ", 32, 208, 16);
                        // vTaskDelay(pdMS_TO_TICKS(1000));
                        op = 2;
                    }

                } else if (key == KEY_F3) {
                    op = 1;
                }
            } while (op == 0);

            Display::fillBox(8, 24, 248, 120, 208);
            if (op == 1) {
                Display::putStr(48, 52, "Device is Rebooting", 32, 208, 16);
                vTaskDelay(pdMS_TO_TICKS(500));
                portBoardReset();
            } else if (op == 2) {
                Display::clean();
                Display::putStr(76, 52, "Flash Cleared ", 0, 255, 16);
                vTaskDelay(pdMS_TO_TICKS(500));
                portBoardReset();
            }
        }

        uint8_t *vramBuf = NULL;
        if (transScr) {
            vTaskDelay(pdMS_TO_TICKS(1000));

            vramBuf = (uint8_t *)pvPortMalloc(256 * 3);
            if (!vramBuf) {
                goto fin;
            }

            for (int y = 0; y < 128; y += 2) {
                bool fin = false;
                Display::readArea(0, y, 255, y + 2, vramBuf, &fin);
                while (!fin) {
                    vTaskDelay(pdMS_TO_TICKS(30));
                }

                tud_cdc_write(vramBuf, 256 * 3);
                tud_cdc_write_flush();
                vTaskDelay(pdMS_TO_TICKS(15));
            }

            vPortFree(vramBuf);

        fin:
            vTaskDelay(pdMS_TO_TICKS(100));
            transScr = false;
        }
    }
}

void __attribute__((target("arm"))) vMainThread(void *pvParameters) {
    vMainThread_thumb_entry(pvParameters);
}

int __attribute__((target("thumb"))) capt_ON_Key(int ck, int cp) {

    if (ck == KEY_F3 && cp) {
        Power::powerOff();
    }

    if ((ck == KEY_PLUS)) {
        if (cp) {
            contrast_adj = 1;
        } else {
            contrast_adj = 0;
        }

        return 1;
    }
    if ((ck == KEY_SUBTRACTION)) {
        if (cp) {
            contrast_adj = -1;
        } else {
            contrast_adj = 0;
        }
        return 1;
    }

    if ((ck == KEY_F6) && cp) { // [ON] + [F6]
        // Display::clean();

        // Ftl::sync();
        portBoardReset();
        return 1;
    }

    if ((ck == KEY_F5) && cp) { // [ON] + [F5]
        eraseDataMenu = true;
        return 1;
    }

    if ((ck == KEY_F2) && cp) {
        if (g_CDC_TransTo == CDC_PATH_SCRCAP) {
            // tud_cdc_write_clear();
            // tud_cdc_write_flush();
            if (!transScr) {
                transScr = true;
            }
        }

        return 1;
    }

    return 0;
}
/**
void get_cpu_info() {
    register uint32_t val;
    __asm volatile("mrc p15,0,%0,c0,c0,0"
                   : "=r"(val));
    printf("CPU ID:%08lx\n", val);

    __asm volatile("mrc p15,0,%0,c0,c0,1"
                   : "=r"(val));

    printf("ICache Size[%08lx]:%d KB\n", val, 1 << ((((val >> 0) >> 6) & 0xF) - 1));
    printf("DCache Size[%08lx]:%d KB\n", val, 1 << ((((val >> 12) >> 6) & 0xF) - 1));

    __asm volatile("mrc p15,0,%0,c0,c0,2"
                   : "=r"(val));
    printf("DTCM:%ld, ITCM:%ld\n", (val >> 16) & 1, val & 1);

    __asm volatile("mrc p15,0,%0,c9,c0,1"
                   : "=r"(val));
    printf("Cache LOCK:%08lx\n", val);
}
*/

void vBatteryMon(void *__n) {

    uint32_t vatt_adc = 0;
    uint32_t batt_voltage = 0;
    uint32_t vdd5v_voltage = 0;
    int coreTemp = 0;
    long t = 0;
    int n = 0;

    uint32_t show_bat_val = 0;

    for (;;) {

        vatt_adc = Lradc::convCh(7, 5);
        batt_voltage = Board::getBatteryVoltage_mv();
        vdd5v_voltage = (int)(Lradc::convCh(5, 5) * 0.45 * 4);
        coreTemp = (int)((Lradc::convCh(4, 5) - Lradc::convCh(3, 5)) * 1.012 / 4 - 273.15);

#if CONFIG_ENABLE_USB_CHARGING
        extern bool g_chargeEnable;
        if (g_chargeEnable) {
            if (batt_voltage >= 1420) {

                reg::POWER_5VCTRL::B().ENABLE_DCDC = 0;
                printf("Disable DCDC\n");

                if (batt_voltage >= 1500) {
                    Power::chargeEnable(false);
                }; //
            }
        }
#endif

        if (t % 3 == 0) {

            g_core_temp = coreTemp;
            g_batt_volt = batt_voltage;
            /*
                        if (portGetBatteryMode() == 0) {
                            printf("Battery = Li-ion\n");
                        } else {
                            printf("Battery = Single AA or AAA\n");
                        }
                        */
            printf("Batt. voltage:%lu mv, adc:%lu\n", batt_voltage, vatt_adc);
            printf("VDDIO: %d mV\n", (int)(Lradc::convCh(6, 5) * 0.9));
            printf("VDD5V: %lu mV\n", vdd5v_voltage);
            // printf("VBG: %d mV\n", (int)(Lradc::convCh(2, 5) * 0.45));
            printf("Core Temp: %d ℃\n", coreTemp);
            printf("Power Speed:%lu\n", Board::getPWRSpeed());
        }
        t++;

        if (vdd5v_voltage > 3500) {
        }
        show_bat_val = batt_voltage;
        if (show_bat_val > 1500) {
            show_bat_val = 1500;
        }
        if (show_bat_val < 800) {
            show_bat_val = 800;
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
        n = 0;
        if (((show_bat_val - 800) * 100 / (1500 - 800)) >= ((100 / 4) * 1))
            n |= (1 << 0);
        if (((show_bat_val - 800) * 100 / (1500 - 800)) >= ((100 / 4) * 2))
            n |= (1 << 1);
        if (((show_bat_val - 800) * 100 / (1500 - 800)) >= ((100 / 4) * 3))
            n |= (1 << 2);
        if (((show_bat_val - 800) * 100 / (1500 - 800)) >= ((100 / 4) * 4))
            n |= (1 << 3);
        Display::setIndicate(-1, n);
    }
}

extern uint32_t log_i;
extern uint32_t log_j;
extern char log_buf[SYS_LOG_BUFSIZE];

void TaskUSBLog(void *_) {

    vTaskDelay(pdMS_TO_TICKS(2000));
    for (;;) {

        int ava = 0;
        if (g_CDC_TransTo == CDC_PATH_LOADER) {
            ava = tud_cdc_write_available();
            if (ava > 0) {
            retest:
                if (log_j < log_i) {
                    if (log_i - log_j <= (uint32_t)ava) {
                        tud_cdc_write(&log_buf[log_j], log_i - log_j);
                        tud_cdc_write_flush();
                        log_j = log_i;
                    } else {
                        tud_cdc_write(&log_buf[log_j], ava);
                        tud_cdc_write_flush();
                        log_j += ava;
                    }

                } else if (log_j > log_i) {
                    if (SYS_LOG_BUFSIZE - log_j <= (uint32_t)ava) {
                        tud_cdc_write(&log_buf[log_j], SYS_LOG_BUFSIZE - log_j);
                        tud_cdc_write_flush();
                        log_j = 0;
                    } else {
                        tud_cdc_write(&log_buf[log_j], ava);
                        tud_cdc_write_flush();
                        log_j += ava;
                    }

                    vTaskDelay(pdMS_TO_TICKS(200));
                    goto retest;
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(200));
    }
}
extern int g_slowdown_enable;
void waitIRQ(int r) {
    (void)r;

    if (Mtd::isBusy()) {
        // Keep HCLK at full speed while GPMI DMA/ECC8 is in flight; gate only the CPU core.
        reg::CLKCTRL_CPU::B().INTERRUPT_WAIT = 1;
        asm volatile("mov r0, #0\n\t"
                     "mcr p15, 0, r0, c7, c0, 4\n\t"
                     "nop"
                     ::: "r0", "memory");
        return;
    }

    Clk::enterSlow();
    if (g_slowdown_enable) {
        reg::CLKCTRL_CPU::B().INTERRUPT_WAIT = 1;

        asm volatile("mov r0, #0\n\t"
                     "mcr p15, 0, r0, c7, c0, 4\n\t"
                     "nop"
                     ::: "r0", "memory");
    }

    Clk::exitSlow();
}

void vApplicationIdleHook(void) {
    waitIRQ(0);
}

extern int bootTimes;
void _startup() {

    printf("OSLoader starting...\nreboot count: %d\n", bootTimes);

    // get_cpu_info();

    boardInit();
    printf("booting .....\n");

    xTaskCreate(vTask1, "Status Print", configMINIMAL_STACK_SIZE, NULL, PRIORITY_BACKGROUND, &pStatusPrintTask);
    xTaskCreate(vMTDSvc, "MTD Svc", configMINIMAL_STACK_SIZE, NULL, PRIORITY_MTD, NULL);
    xTaskCreate(vFTLSvc, "FTL Svc", configMINIMAL_STACK_SIZE, NULL, PRIORITY_FTL, NULL);
    xTaskCreate(vDispSvc, "Display Svc", configMINIMAL_STACK_SIZE, NULL, PRIORITY_DISPLAY_BOOT, &pDispTask);

    xTaskCreate(TaskUSBLog, "USB Log", configMINIMAL_STACK_SIZE, NULL, PRIORITY_BACKGROUND, &pUSBLOGTask);
    xTaskCreate(vTaskTinyUSB, "TinyUSB", configMINIMAL_STACK_SIZE, NULL, PRIORITY_USB, NULL);

    xTaskCreate(vVMMgrSvc, "VM Svc", configMINIMAL_STACK_SIZE, NULL, PRIORITY_VM, NULL);

    xTaskCreate(vKeysSvc, "Keys Svc", configMINIMAL_STACK_SIZE, NULL, PRIORITY_INPUT, &pKevSvcTask);

    xTaskCreate(vLLAPISvc, "LLAPI Svc", configMINIMAL_STACK_SIZE, NULL, PRIORITY_LLAPI, &pLLAPITask);
    xTaskCreate(LLIRQ_task, "LLIRQ Svc", configMINIMAL_STACK_SIZE, NULL, PRIORITY_LLIRQ, &pLLIRQTask);
    // xTaskCreate(LLIO_ScanTask, "LLIO Svc", configMINIMAL_STACK_SIZE, NULL, PRIORITY_BACKGROUND, &pLLIOTask);

    xTaskCreate(System, "System", configMINIMAL_STACK_SIZE, NULL, PRIORITY_SYSTEM, &pSysTask);

    xTaskCreate((TaskFunction_t)vBatteryMon, "Battery Mon", configMINIMAL_STACK_SIZE, NULL, PRIORITY_BACKGROUND, &pBattmon);
    xTaskCreate((TaskFunction_t)vMainThread, "Main Thread", configMINIMAL_STACK_SIZE, NULL, PRIORITY_INPUT, &pMainThread);

    // pSysTask = xTaskCreateStatic( (TaskFunction_t)0x00100000, "System", VM_RAM_SIZE, NULL, 1, VM_RAM_BASE, pvPortMalloc(sizeof(StaticTask_t)));

    // vTaskSuspend(pSysTask);
    // vTaskSuspend(pLLAPITask);

    vTaskStartScheduler();
    printf("booting fail.\n");

    while (1)
        ;
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
    PANIC("StackOverflowHook:%s\n", pcTaskName);
}

void vApplicationGetTimerTaskMemory(StaticTask_t **ppxTimerTaskTCBBuffer,
                                    StackType_t **ppxTimerTaskStackBuffer,
                                    uint32_t *pulTimerTaskStackSize) {
    *ppxTimerTaskTCBBuffer = (StaticTask_t *)pvPortMalloc(sizeof(StaticTask_t));
    *ppxTimerTaskStackBuffer = (StackType_t *)pvPortMalloc(configMINIMAL_STACK_SIZE * sizeof(StackType_t));
    *pulTimerTaskStackSize = configMINIMAL_STACK_SIZE;
}

void vApplicationMallocFailedHook() {
    PANIC("ASSERT: Out of Memory.\n");
}
