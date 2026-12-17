#pragma once

#include <stddef.h>
#include <stdint.h>

void *pvPortMalloc(size_t size);
void *pvPortRealloc(void *ptr, size_t size);
void vPortFree(void *ptr);
