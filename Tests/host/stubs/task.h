#pragma once

#include <stdint.h>

void vTaskDelay(uint32_t ticks);

#define taskENTER_CRITICAL() ((void)0)
#define taskEXIT_CRITICAL()  ((void)0)
