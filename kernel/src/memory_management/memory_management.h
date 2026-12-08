#pragma once

#include "../../limine-protocol/include/limine.h"
#include <cstddef>
#include <cstdint>

#define MAXIMUM_MEMORY_ALLOCATION 1024

namespace mem_management {

    typedef struct memory_block {
        uint64_t block_begin;
        uint64_t size_of_block;
    } memory_block;

    static void *physical_to_virtual(uint64_t physical_address);
    uint64_t virtual_to_physical(void *virtual_address);
    void *map_mmio(uint64_t physical_address, uint64_t size);

    uint64_t get_end_of_memory_block (memory_block *memory_block);
    bool is_memory_entry_useable (int index);
    int get_size_of_memory_entry (int index);

    bool is_block_a_in_block_b (memory_block *memory_block_a, memory_block *memory_block_b);
    bool is_overlap_between_memory_blocks (memory_block *memory_block_a, memory_block *memory_block_b);

    void copy_memory_block (memory_block source, memory_block *destination);

    extern limine_memmap_response memory_map;
    extern volatile limine_memmap_request memory_map_request;
    extern volatile limine_hhdm_request hhdm_request;

    void read_memory_map_request();

    void *find_memory_for_memory_management_unit ();

    class memory_management {
        friend memory_management *create_memory_management_unit();
        private:
            memory_block memory_block_information[MAXIMUM_MEMORY_ALLOCATION];

            int number_of_allocations = 0;

            bool is_max_allocation_reached ();
            limine_memmap_entry *get_memmap_entry (uint64_t mem_entry_index);

            memory_block *get_collision_block (memory_block *memory_block);

            uint64_t search_memory_entry_for_useable_memory_block (uint64_t i, uint64_t requested_size);
            uint64_t get_free_spot_in_memory_entry (limine_memmap_entry *entry, uint64_t size);

            uint64_t search_memory_entries_for_useable_memory_block(unsigned int size);
            void mark_block_as_allocated (uint64_t block_begin, uint64_t size);

            memory_block *get_memory_block_from_pointer  (void *destination);
            void free_memory_block (memory_block *memory_block_to_free);

        public:
            memory_management (void *position_of_memory_management);

            void *malloc (uint64_t requested_block_size);
            void free (void *destination, uint64_t size);
    };


    extern memory_management *memory_management_unit;

    void generate_memory_management_unit (void *memory_position);

    void *find_spot_for_memory_management ();

    void *malloc (uint64_t requested_block_size);

    template<typename T>
    void free (T *destination, int number_of_instances);

}
