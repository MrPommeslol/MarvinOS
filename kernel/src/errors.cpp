#include <stdint.h>
#include "errors.h"
#include "kprintf.h"

static uint64_t random_state = 0;
static uint32_t last_index[ERR_AREA_COUNT];

static uint64_t read_tsc(void)
{
    uint32_t low, high;
    asm volatile("rdtsc" : "=a"(low), "=d"(high));
    return ((uint64_t)high << 32) | low;
}

static uint32_t random_below(uint32_t max)
{
    if (random_state == 0)
    {
        random_state = read_tsc() | 1;
        for (uint32_t i = 0; i < ERR_AREA_COUNT; i++) last_index[i] = 0xFFFFFFFF;
    }

    random_state ^= random_state << 13;
    random_state ^= random_state >> 7;
    random_state ^= random_state << 17;
    return (uint32_t)(random_state % max);
}

static const char *pick_message(ErrorArea area)
{
    const ErrorMessageList &list = error_messages[area];
    if (list.count == 0) return nullptr;

    uint32_t index = random_below(list.count);
    if (list.count > 1 && index == last_index[area]) index = (index + 1) % list.count;  // nicht zweimal hintereinander denselben Spruch
    last_index[area] = index;
    return list.messages[index];
}

void error_print_message(ErrorArea area)
{
    if (area < 0 || area >= ERR_AREA_COUNT) area = ERR_GENERAL;

    const char *message = pick_message(area);
    if (message != nullptr) tprintf("%s\n", message);
}

ErrorArea error_area(fat32_result result, ErrorArea not_found)
{
    switch (result)
    {
        case FAT32_EXISTS:    return ERR_FILE_EXISTS;
        case FAT32_BAD_NAME:  return ERR_BAD_NAME;
        case FAT32_NOT_A_DIR: return ERR_NOT_DIRECTORY;
        case FAT32_IS_A_DIR:  return ERR_IS_DIRECTORY;
        case FAT32_DISK_FULL: return ERR_DISK_FULL;
        case FAT32_IO_ERROR:  return ERR_DISK;
        default:              return not_found;
    }
}
