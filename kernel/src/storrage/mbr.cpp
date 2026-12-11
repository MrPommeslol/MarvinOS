#include <cstdint>
#include "mbr.h"
#include "block_device.h"

#define MBR_TABLE_OFFSET   446
#define MBR_TYPE_FAT32_CHS 0x0B
#define MBR_TYPE_FAT32_LBA 0x0C

int64_t mbr_find_fat32(block_device *disk) {
    uint8_t sector[512];
    if (!block_read(disk, 0, 1, sector)) return -1;

    //Ohne Signatur 55 AA ist Sektor 0 kein MBR
    if (sector[510] != 0x55 || sector[511] != 0xAA) return -1;

    mbr_entry *entries = (mbr_entry *)(sector + MBR_TABLE_OFFSET);
    for (int i = 0; i < 4; i++) {
        if (entries[i].type == MBR_TYPE_FAT32_CHS || entries[i].type == MBR_TYPE_FAT32_LBA)
            return entries[i].lba_first;
    }
    return -1;
}