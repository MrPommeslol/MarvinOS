#include "block_device.h"
#include "../ahci_device_handler/ahci_handler.h"
#include "../memory_management/memory_management.h"
#include "../memory.hpp"

#define SECTOR_SIZE   512
#define MAX_PER_CALL  8 //8 * 512 = 4 KiB = eine Seite

static uint8_t *bounce = nullptr;   //Zwischenpuffer

static bool ensure_bounce() {
    if (bounce) return true;
    void *raw = mem_management::malloc(8192);
    if (!raw) return false;
    uintptr_t a = ((uintptr_t)raw + 4095) & ~(uintptr_t)4095;
    bounce = (uint8_t *)a;
    return true;
}

bool block_read(block_device *dev, uint64_t lba, uint32_t count, void *dest) {
    if (!ensure_bounce()) return false;
    uint8_t *out = (uint8_t *)dest;
    while (count > 0) {
        uint32_t n = count > MAX_PER_CALL ? MAX_PER_CALL : count;
        if (!dev->handler->ahci_read(dev->port, dev->lba_offset + lba, n, bounce))
            return false;
        memcpy(out, bounce, n * SECTOR_SIZE);
        out += n * SECTOR_SIZE; lba += n; count -= n;
    }
    return true;
}

bool block_write(block_device *dev, uint64_t lba, uint32_t count, const void *src) {
    if (!ensure_bounce()) return false;
    const uint8_t *in = (const uint8_t *)src;
    while (count > 0) {
        uint32_t n = count > MAX_PER_CALL ? MAX_PER_CALL : count;
        memcpy(bounce, in, n * SECTOR_SIZE);
        if (!dev->handler->ahci_write(dev->port, dev->lba_offset + lba, n, bounce))
            return false;
        in += n * SECTOR_SIZE; lba += n; count -= n;
    }
    return true;
}