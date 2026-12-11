#include "memory_management.h"
#include "../../limine-protocol/include/limine.h"
#include <cstdint>
#include "../kprintf.h"
#include "../memory.hpp"

#include <new>

using namespace mem_management;

namespace {

constexpr uint64_t PAGE_SIZE = 0x1000;
constexpr uint64_t PAGE_ADDRESS_MASK = 0x000FFFFFFFFFF000;
constexpr uint64_t PAGE_PRESENT = 1;
constexpr uint64_t PAGE_WRITABLE = 1 << 1;
constexpr uint64_t PAGE_WRITE_THROUGH = 1 << 3;
constexpr uint64_t PAGE_CACHE_DISABLE = 1 << 4;
constexpr uint64_t PAGE_LARGE = 1 << 7;

uint64_t *allocate_page_table() {
    void *allocation = mem_management::malloc(PAGE_SIZE * 2);
    if (!allocation) return nullptr;

    uintptr_t aligned_address =
        (reinterpret_cast<uintptr_t>(allocation) + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
    auto *table = reinterpret_cast<uint64_t *>(aligned_address);
    memset(table, 0, PAGE_SIZE);
    return table;
}

volatile uint64_t *get_or_create_page_table(volatile uint64_t &entry) {
    if (entry & PAGE_PRESENT) {
        if (entry & PAGE_LARGE) return nullptr;
        uint64_t table_address =
            (entry & PAGE_ADDRESS_MASK) + mem_management::hhdm_request.response->offset;
        return reinterpret_cast<volatile uint64_t *>(table_address);
    }

    uint64_t *table = allocate_page_table();
    if (!table) return nullptr;

    uint64_t table_physical_address = mem_management::virtual_to_physical(table);
    entry = (table_physical_address & PAGE_ADDRESS_MASK) | PAGE_PRESENT | PAGE_WRITABLE;
    return table;
}

bool map_mmio_page(uint64_t physical_address) {
    uint64_t hhdm_offset = mem_management::hhdm_request.response->offset;
    uintptr_t virtual_address = static_cast<uintptr_t>(hhdm_offset + physical_address);

    uint64_t cr3;
    __asm__ volatile("mov %%cr3, %0" : "=r"(cr3));
    auto *pml4 = reinterpret_cast<volatile uint64_t *>(
        hhdm_offset + (cr3 & PAGE_ADDRESS_MASK)
    );

    volatile uint64_t *pdpt = get_or_create_page_table(pml4[(virtual_address >> 39) & 0x1FF]);
    if (!pdpt) return false;
    volatile uint64_t *pd = get_or_create_page_table(pdpt[(virtual_address >> 30) & 0x1FF]);
    if (!pd) return false;
    volatile uint64_t *pt = get_or_create_page_table(pd[(virtual_address >> 21) & 0x1FF]);
    if (!pt) return false;

    volatile uint64_t &entry = pt[(virtual_address >> 12) & 0x1FF];
    if ((entry & PAGE_PRESENT) && (entry & PAGE_ADDRESS_MASK) != physical_address) {
        return false;
    }

    entry = (physical_address & PAGE_ADDRESS_MASK) | PAGE_PRESENT | PAGE_WRITABLE
        | PAGE_WRITE_THROUGH | PAGE_CACHE_DISABLE;
    __asm__ volatile("invlpg (%0)" : : "r"(virtual_address) : "memory");
    return true;
}

}

memory_management *mem_management::memory_management_unit = nullptr;
limine_memmap_response mem_management::memory_map;

__attribute__((used, section(".limine_requests")))
volatile limine_memmap_request mem_management::memory_map_request = {
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0,
    .response = nullptr,
};

__attribute__((used, section(".limine_requests")))
volatile limine_hhdm_request mem_management::hhdm_request = {
    .id = LIMINE_HHDM_REQUEST_ID,
    .revision = 0,
    .response = nullptr,
};

static void *mem_management::physical_to_virtual(uint64_t physical_address) {
    return reinterpret_cast<void *>(
        physical_address + mem_management::hhdm_request.response->offset
    );
}


uint64_t mem_management::virtual_to_physical(void *virtual_address) {
    return reinterpret_cast<uint64_t> (virtual_address) - mem_management::hhdm_request.response->offset;
}

void *mem_management::map_mmio(uint64_t physical_address, uint64_t size) {
    if (size == 0 || physical_address + size < physical_address) return nullptr;

    uint64_t page_begin = physical_address & ~(PAGE_SIZE - 1);
    uint64_t page_end = (physical_address + size + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
    if (page_end < physical_address) return nullptr;

    for (uint64_t page = page_begin; page < page_end; page += PAGE_SIZE) {
        if (!map_mmio_page(page)) return nullptr;
    }

    uintptr_t mapped_address = static_cast<uintptr_t>(
        hhdm_request.response->offset + physical_address
    );
    return reinterpret_cast<void *>(mapped_address);
}

uint64_t mem_management::get_end_of_memory_block (memory_block *memory_block) {
    return memory_block->block_begin + memory_block->size_of_block - 1;
}

bool mem_management::is_memory_entry_useable (int index) {
    return mem_management::memory_map.entries[index]->type == LIMINE_MEMMAP_USABLE;
}

int mem_management::get_size_of_memory_entry (int index) {
    return mem_management::memory_map.entries[index]->length;
}

bool mem_management::is_block_a_in_block_b (
    memory_block *memory_block_a,
    memory_block *memory_block_b
) {
    uint64_t end_of_a = mem_management::get_end_of_memory_block(memory_block_a);
    bool does_a_end_after_b_begins = end_of_a >= memory_block_b->block_begin;
    return does_a_end_after_b_begins;
}

bool mem_management::is_overlap_between_memory_blocks (
    memory_block *memory_block_a,
    memory_block *memory_block_b
) {
    bool is_block_a_before_block_b = memory_block_a->block_begin < memory_block_b->block_begin;
    if (is_block_a_before_block_b) {
        return mem_management::is_block_a_in_block_b (memory_block_a, memory_block_b);
    } else {
        return mem_management::is_block_a_in_block_b (memory_block_b, memory_block_a);
    }
}

void mem_management::copy_memory_block (memory_block source, memory_block *destination) {
    destination->block_begin = source.block_begin;
    destination->size_of_block = source.size_of_block;
}

void mem_management::read_memory_map_request () {
    limine_memmap_response *ptr_on_response = memory_map_request.response;
    memory_map = *ptr_on_response;

    if (!ptr_on_response) kprintf("Error: no memory-map was returned by limine");
}

bool memory_management::is_max_allocation_reached () {
    return (MAXIMUM_MEMORY_ALLOCATION <= number_of_allocations);
}

memory_block *memory_management::get_collision_block (memory_block *memory_block) {
    for (int i=0; i < number_of_allocations; i++) {
        bool is_overlap_between_blocks = is_overlap_between_memory_blocks (memory_block_information + i, memory_block);
        if (is_overlap_between_blocks) return &memory_block_information[i];
    }
    return nullptr;
}

limine_memmap_entry *memory_management::get_memmap_entry (uint64_t mem_entry_index) {
    return memory_map.entries[mem_entry_index];
}

uint64_t memory_management::search_memory_entry_for_useable_memory_block (uint64_t mem_entry_index, uint64_t requested_size) {
    limine_memmap_entry *entry = get_memmap_entry(mem_entry_index);
    uint64_t begin_of_entry = entry->base;
    uint64_t end_of_entry   = entry->base + entry->length;

    // This testblock is always pushed at the end of the stored block it collided with
    // Starting with the beginning of the entry
    memory_block testblock = {
        .block_begin = begin_of_entry,
        .size_of_block = requested_size,
    };

    while (testblock.block_begin + requested_size < end_of_entry) {
        memory_block *conflicting_block = get_collision_block(&testblock);
        if (!conflicting_block) return testblock.block_begin;
        uint64_t memory_behind_conflicting_block = get_end_of_memory_block(conflicting_block) + 1;
        testblock.block_begin = memory_behind_conflicting_block;
    }
    return 0;
}

uint64_t memory_management::search_memory_entries_for_useable_memory_block(unsigned int requested_size) {
    for (uint64_t i = 0; i < memory_map.entry_count; i++) {
        bool is_memory_entry_useable_and_big_enough = is_memory_entry_useable(i) && requested_size <= get_size_of_memory_entry(i);

        if (is_memory_entry_useable_and_big_enough) {
            uint64_t found_space = search_memory_entry_for_useable_memory_block(i, requested_size);
            if (found_space) return found_space;
        }
    }
    return 0;
}

void memory_management::mark_block_as_allocated (uint64_t block_begin, uint64_t requested_size) {
    memory_block *memory_block = &memory_block_information[number_of_allocations];
    memory_block->block_begin = block_begin;
    memory_block->size_of_block = requested_size;
    number_of_allocations++;
}

memory_management::memory_management (void *position_of_memory_management) {
    number_of_allocations++;
    memory_block_information[0].block_begin = virtual_to_physical(position_of_memory_management);
    memory_block_information[0].size_of_block = sizeof(mem_management::memory_management);
}

memory_block *memory_management::get_memory_block_from_pointer (void *destination) {
    uint64_t physical_pointer = virtual_to_physical(destination);

    for (int i = 0; i < number_of_allocations; i++) {
        bool is_memory_block_the_destination_block = memory_block_information[i].block_begin == physical_pointer;
        if (is_memory_block_the_destination_block) {
            return &memory_block_information[i];
        }
    }
    return nullptr;
}

void memory_management::free_memory_block (memory_block *memory_block_to_free) {
    int index_of_last_memory_block = number_of_allocations-1;
    memory_block last_memory_block = memory_block_information[index_of_last_memory_block];
    copy_memory_block(last_memory_block, memory_block_to_free);

    number_of_allocations--;
}

void *memory_management::malloc (uint64_t requested_block_size) {
    uint64_t found_block = search_memory_entries_for_useable_memory_block(requested_block_size);
    bool allocation_can_be_done = !is_max_allocation_reached() && found_block;

    if (allocation_can_be_done) {
        mark_block_as_allocated (found_block, requested_block_size);
        return physical_to_virtual(found_block);
    }
    return nullptr;
}

void memory_management::free (void *destination, uint64_t size) {
    memory_block *memory_block_to_free = get_memory_block_from_pointer (destination);
    free_memory_block (memory_block_to_free);
}


void *mem_management::find_memory_for_memory_management_unit () {
    mem_management::read_memory_map_request();

    uint64_t space_needed = sizeof(mem_management::memory_management);

    for (uint64_t i = 0; i < mem_management::memory_map.entry_count; i++) {

        limine_memmap_entry *entry = mem_management::memory_map.entries[i];

        unsigned int space_available = (unsigned int)mem_management::get_size_of_memory_entry(i);
        if (mem_management::is_memory_entry_useable(i) && space_needed <= space_available) {
            return physical_to_virtual(entry->base);
        }
    }

    return nullptr;
}

void mem_management::generate_memory_management_unit (void *memory_position) {
    mem_management::memory_management_unit = ::new (memory_position) memory_management(memory_position);
}

void *mem_management::malloc (uint64_t requested_block_size) {
    return memory_management_unit->malloc(requested_block_size);
}

template<typename T>
void mem_management::free (T *destination, int number_of_instances) {
    uint64_t requested_size = number_of_instances * sizeof(T);
    memory_management_unit->free(destination, requested_size);
}
