/**
 * @file System/Crash/CrashLog.cpp
 * @brief Crash logging subsystem
 */

#include "CrashLog.h"
#include "SystemFs.h"
#include "debug.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>

#include "ff.h"

extern "C" {
uint32_t ll_get_time_ms(void);
TaskHandle_t xTaskGetCurrentTaskHandle(void);
char *pcTaskGetName(TaskHandle_t xTaskToQuery);
}

#define CRASH_LOG_MAX_COUNT 10
#define CRASH_LOG_FILE_PREFIX "crash_"
#define CRASH_LOG_FILE_EXTENSION ".log"
#define CRASH_LOG_DIR "/crash"

static crash_log_t crash_logs[CRASH_LOG_MAX_COUNT];
static int crash_log_count = 0;
static bool crash_log_initialized = false;

static uint32_t get_timestamp(void) {
    // Uses system uptime; switch to RTC if wall-clock timestamps are needed.
    return ll_get_time_ms() / 1000;
}

void crash_log_init(void) {
    if (crash_log_initialized) {
        return;
    }
    
    memset(crash_logs, 0, sizeof(crash_logs));
    crash_log_count = 0;
    
    FRESULT res;
    res = f_mkdir(CRASH_LOG_DIR);
    if (res != FR_OK && res != FR_EXIST) {
        printf("Failed to create crash directory: %d\n", res);
    }
    
    crash_log_initialized = true;
    printf("Crash log system initialized\n");
}

uint32_t crash_log_get_stack_trace(uint8_t* buffer, uint32_t buffer_size) {
    if (!buffer || buffer_size == 0) {
        return 0;
    }
    
    uint32_t sp = 0;
    __asm volatile ("mov %0, sp" : "=r" (sp));
    
    uint32_t stack_size = buffer_size;
    if (stack_size > 256) {
        stack_size = 256;
    }
    
    memcpy(buffer, (void*)sp, stack_size);
    return stack_size;
}

void crash_log_save(crash_type_t type, const char* file, int line, const char* description, 
                   uint32_t pc, uint32_t lr, uint32_t sp, uint32_t psr, const char* task_name) {
    if (!crash_log_initialized) {
        crash_log_init();
    }
    
    if (crash_log_count >= CRASH_LOG_MAX_COUNT) {
        for (int i = 0; i < CRASH_LOG_MAX_COUNT - 1; i++) {
            memcpy(&crash_logs[i], &crash_logs[i + 1], sizeof(crash_log_t));
        }
        crash_log_count--;
    }
    
    crash_log_t* log = &crash_logs[crash_log_count];
    memset(log, 0, sizeof(crash_log_t));
    
    log->timestamp = get_timestamp();
    log->type = type;
    log->pc = pc;
    log->lr = lr;
    log->sp = sp;
    log->psr = psr;
    log->line = line;
    
    if (file) {
        strncpy(log->file, file, sizeof(log->file) - 1);
        log->file[sizeof(log->file) - 1] = '\0';
    }
    
    if (description) {
        strncpy(log->description, description, sizeof(log->description) - 1);
        log->description[sizeof(log->description) - 1] = '\0';
    }
    
    if (task_name) {
        strncpy(log->task_name, task_name, sizeof(log->task_name) - 1);
        log->task_name[sizeof(log->task_name) - 1] = '\0';
    }
    
    log->stack_trace_size = crash_log_get_stack_trace(log->stack_trace, sizeof(log->stack_trace));
    crash_log_create_file(log);
    
    crash_log_count++;
    
    printf("Crash log saved: %s\n", description);
}

bool crash_log_create_file(const crash_log_t* log) {
    if (!log || !crash_log_initialized) {
        return false;
    }
    
    char filename[64];
    snprintf(filename, sizeof(filename), "%s/%s%u%s", 
             CRASH_LOG_DIR, CRASH_LOG_FILE_PREFIX, log->timestamp, CRASH_LOG_FILE_EXTENSION);
    
    FIL file;
    FRESULT res = f_open(&file, filename, FA_CREATE_ALWAYS | FA_WRITE);
    if (res != FR_OK) {
        printf("Failed to create crash log file: %s, error: %d\n", filename, res);
        return false;
    }
    
    char buffer[512];
    UINT bytes_written = 0;
    
    snprintf(buffer, sizeof(buffer), 
             "=== ExistOS Crash Log ===\n"
             "Timestamp: %u\n"
             "Type: %d\n"
             "PC: 0x%08X\n"
             "LR: 0x%08X\n"
             "SP: 0x%08X\n"
             "PSR: 0x%08X\n"
             "Task: %s\n"
             "File: %s\n"
             "Line: %d\n"
             "Description: %s\n"
             "Stack Trace Size: %u\n",
             log->timestamp, log->type, log->pc, log->lr, log->sp, log->psr,
             log->task_name, log->file, log->line, log->description, log->stack_trace_size);
    
    f_write(&file, buffer, strlen(buffer), &bytes_written);
    
    if (log->stack_trace_size > 0) {
        f_write(&file, "Stack Trace:\n", 13, &bytes_written);
        
        for (uint32_t i = 0; i < log->stack_trace_size; i += 16) {
            int line_len = snprintf(buffer, sizeof(buffer), "%08X: ", (uint32_t)(log->sp + i));
            if (line_len < 0) {
                line_len = 0;
            }

            for (uint32_t j = 0; j < 16 && (i + j) < log->stack_trace_size; j++) {
                if (line_len >= (int)sizeof(buffer)) {
                    break;
                }
                int n = snprintf(buffer + line_len, sizeof(buffer) - line_len,
                                    "%02X ", log->stack_trace[i + j]);
                if (n < 0) {
                    break;
                }
                line_len += n;
            }

            if (line_len < (int)sizeof(buffer)) {
                int n = snprintf(buffer + line_len, sizeof(buffer) - line_len, "\n");
                if (n > 0) {
                    line_len += n;
                }
            }
            if (line_len > (int)sizeof(buffer)) {
                line_len = sizeof(buffer);
            }
            f_write(&file, buffer, line_len, &bytes_written);
        }
    }
    
    f_close(&file);
    
    printf("Crash log file created: %s\n", filename);
    return true;
}

int crash_log_get_count(void) {
    return crash_log_count;
}

bool crash_log_get(int index, crash_log_t* log) {
    if (!log || index < 0 || index >= crash_log_count) {
        return false;
    }
    
    memcpy(log, &crash_logs[index], sizeof(crash_log_t));
    return true;
}

void crash_log_clear_all(void) {
    crash_log_count = 0;
    memset(crash_logs, 0, sizeof(crash_logs));
    
    DIR dir;
    FILINFO fno;
    FRESULT res;
    
    res = f_opendir(&dir, CRASH_LOG_DIR);
    if (res == FR_OK) {
        for (;;) {
            res = f_readdir(&dir, &fno);
            if (res != FR_OK || fno.fname[0] == '\0') break;
            
            if (strncmp(fno.fname, CRASH_LOG_FILE_PREFIX, strlen(CRASH_LOG_FILE_PREFIX)) == 0) {
                char filepath[64];
                snprintf(filepath, sizeof(filepath), "%s/%s", CRASH_LOG_DIR, fno.fname);
                f_unlink(filepath);
            }
        }
        f_closedir(&dir);
    }
    
    printf("All crash logs cleared\n");
}

void crash_handler(crash_type_t type, const char* file, int line, const char* description, ...) {
    uint32_t pc;
    uint32_t lr;
    uint32_t sp;
    uint32_t psr;
    
    __asm volatile ("mov %0, pc" : "=r" (pc));
    __asm volatile ("mov %0, lr" : "=r" (lr));
    __asm volatile ("mov %0, sp" : "=r" (sp));
    // CPSR is not captured via SWI/user-mode handler here; leave 0.
    psr = 0;
    
    char task_name[16] = "Unknown";
    TaskHandle_t current_task = xTaskGetCurrentTaskHandle();
    if (current_task) {
        char* name = pcTaskGetName(current_task);
        if (name) {
            strncpy(task_name, name, sizeof(task_name) - 1);
            task_name[sizeof(task_name) - 1] = '\0';
        }
    }
    
    char formatted_desc[128];
    if (description) {
        va_list args;
        va_start(args, description);
        vsnprintf(formatted_desc, sizeof(formatted_desc), description, args);
        va_end(args);
    } else {
        formatted_desc[0] = '\0';
    }
    
    crash_log_save(type, file, line, formatted_desc, pc, lr, sp, psr, task_name);
    
    printf("\n\n=== SYSTEM CRASH ===\n");
    printf("Type: %d\n", type);
    printf("Description: %s\n", formatted_desc);
    printf("File: %s:%d\n", file ? file : "Unknown", line);
    printf("Task: %s\n", task_name);
    printf("PC: 0x%08X\n", pc);
    printf("LR: 0x%08X\n", lr);
    printf("SP: 0x%08X\n", sp);
    printf("PSR: 0x%08X\n", psr);
    printf("===================\n\n");
    
    while (1) {
        ;
    }
}
