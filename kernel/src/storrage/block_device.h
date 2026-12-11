# pragma once
#include <cstdint>

class ahci_handler;

struct block_device
{
    ahci_handler *handler; //welcher Controller
    int port; //welche Platte an diesem Controller
    uint64_t lba_offset; //erster Sektor der Partition
};

bool block_read (block_device *dev, uint64_t lba, uint32_t count, void *dest);
bool block_write(block_device *dev, uint64_t lba, uint32_t count, const void *src);