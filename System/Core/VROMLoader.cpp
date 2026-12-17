/**
 * @file System/Core/VROMLoader.cpp
 * @brief Virtual ROM file-backed memory loader
 */

#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"

#include "VROMLoader.h"

static VROMMapInfo_t *vmmap_list;

extern bool g_system_in_emulator;

void VROMLoader_Initialize() {
    printf("Running in Emulator:%d\n", (int)g_system_in_emulator);

}

static inline int VROMMapCheck(uint32_t memAddress, uint32_t mapSize) {
    VROMMapInfo_t *map = vmmap_list;
    if (map == NULL) {
        return 0;
    }

    while (map) {
        uint32_t req_end = memAddress + mapSize;
        uint32_t map_end = map->map_vm_addr + map->map_size;
        if ((memAddress < map_end) && (req_end > map->map_vm_addr)) {
            return 1;
        }else{
            map = map->next;
        }
    }

    return 0;
}

int VROMLoaderCreateFileMap(FIL *f, uint32_t inFileStart, uint32_t memAddress, uint32_t mapSize) {
    if (VROMMapCheck(memAddress, mapSize)) {
        return -1;
    }
    VROMMapInfo_t *map = NULL;
    if (vmmap_list == NULL) {
        vmmap_list = static_cast<VROMMapInfo_t *>(pvPortMalloc(sizeof(VROMMapInfo_t)));
        if (!vmmap_list) {
            return -1;
        }
        map = vmmap_list;
    } else {
        map = vmmap_list;
        while (map->next) {
            map = map->next;
        }
        map->next = static_cast<VROMMapInfo_t *>(pvPortMalloc(sizeof(VROMMapInfo_t)));
        if (!map->next) {
            return -1;
        }
        map = map->next;
    }

    memset(map, 0, sizeof(VROMMapInfo_t));

    map->map_f = f;
    map->map_file_start = inFileStart;
    map->map_vm_addr = memAddress;
    map->map_size = mapSize;
    map->next = NULL;

    if(g_system_in_emulator)
    {
        UINT br = 0;
        f_lseek(f, inFileStart);
        f_read(f, (void *)(uintptr_t)memAddress, mapSize, &br);
        f_lseek(f, 0);
    }

    return 0;
}

static VROMMapInfo_t *findMappedMap(uint32_t addr) {
    if (!vmmap_list) {
        return NULL;
    }
    VROMMapInfo_t *map = vmmap_list;

    while (map) {
        if ((addr >= map->map_vm_addr) && (addr < map->map_vm_addr + map->map_size)) {
            return map;
        }
        map = map->next;
    }

    return NULL;
}

int VROMLoaderDeleteMap(uint32_t vaddr) {
    if (!vmmap_list) {
        return 0;
    }
    VROMMapInfo_t *map = vmmap_list;
    VROMMapInfo_t *map_prev = NULL;

    while (map) {
        if ((vaddr >= map->map_vm_addr) && (vaddr < map->map_vm_addr + map->map_size)) {
            if (map == vmmap_list) {
                vmmap_list = map->next;
                vPortFree(map);
                return 0;
            } else {
                map_prev->next = map->next;
                vPortFree(map);
                return 0;
            }
        }
        map_prev = map;
        map = map->next;
    }

    return 0;
}

int VROMIRQLoad(uint32_t vaddr) {
    UINT br = 0;
    VROMMapInfo_t *map = findMappedMap(vaddr);
    if (map && (vaddr + MEM_PAGE_SIZE <= map->map_vm_addr + map->map_size)) {
        f_lseek(map->map_f, vaddr - map->map_vm_addr + map->map_file_start);
        f_read(map->map_f, (uint8_t *)(uintptr_t)vaddr, MEM_PAGE_SIZE, &br);
        return 0;
    }

    return -1;
}
