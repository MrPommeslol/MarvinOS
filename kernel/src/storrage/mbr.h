#pragma once
#include <cstdint>
#include "block_device.h"

// Ein Eintrag der MBR-Partitionstabelle (16 Byte, ab Byte 446 in Sektor 0) davor Boot Sektur für uns irrelevant
struct __attribute__((packed)) mbr_entry {
    uint8_t  status;        // 0x80 = bootfähig
    uint8_t  chs_first[3];  // veraltet, ignorieren
    uint8_t  type;          // 0x0B / 0x0C = FAT32
    uint8_t  chs_last[3];   // veraltet, ignorieren
    uint32_t lba_first;     // erster Sektor der Partition
    uint32_t sector_count;  // Größe in Sektoren
};

// Liefert den Startsektor der ersten FAT32-Partition auf 'disk', oder -1.
int64_t mbr_find_fat32(block_device *disk);