#include "ahci_handler.h"
#include "../kprintf.h"
#include "ahci_device_manager.h"
#include "../memory_management/memory_management.h"
#include "../memory.hpp"
#include <cstdint>

// Finding first free AHCI command slot
int ahci_find_empty_command_slot(volatile ahci_port *port)
{
    uint32_t all_command_slots = (port->command_issue | port->SATA_active);
    for (int i = 0; i < MAX_PORTS_PER_AHCI_DEVICE; i++) {
        bool is_command_slot_empty = (all_command_slots & (1 << i)) == 0;
        if (is_command_slot_empty) return i;
    }
    return -1;
}

void ahci_handler::ahci_port_configure(volatile ahci_port *port, int port_no) {
    tprintf("configuring port %i: \n", port_no);

    port->command_and_status &= ~0x0001; // ST (Start)
    port->command_and_status &= ~0x0010; // FRE (FIS Receive)

    tprintf(" -> waiting for idle...\n");
    while (port->command_and_status & 0x4000 || port->command_and_status & 0x8000); // Wait to Idle

    // Clearing Buffer for port
    memset((void *)&command_list[port_no], 0, sizeof(ahci_command_header));
    memset((void *)&command_table[port_no], 0, sizeof(ahci_command_table));
    memset((void *)(buffer + (port_no * BUFFER_SIZE)), 0, BUFFER_SIZE);

    // Physical adress to Hardware
    uint64_t command_list_base_physical = mem_management::virtual_to_physical(&command_list[port_no]);
    port->command_list_base_address          = (uint32_t)command_list_base_physical;
    port->command_list_base_address_upper    = (uint32_t)(command_list_base_physical >> 32);

    uint64_t FIS_base_physical_address = mem_management::virtual_to_physical(buffer + (port_no * 256));
    port->FIS_base_address           = (uint32_t)FIS_base_physical_address;
    port->FIS_base_address_upper     = (uint32_t)(FIS_base_physical_address >> 32);

    uint64_t command_table_descriptor_base_physical_address = mem_management::virtual_to_physical(&command_table [port_no]);
    command_list[port_no].command_table_descriptor_base_address          = (uint32_t)command_table_descriptor_base_physical_address;
    command_list[port_no].command_table_descriptor_base_address_upper    = (uint32_t)(command_table_descriptor_base_physical_address >> 32);
    command_list[port_no].command_fis_length = 5;
    command_list[port_no].physical_region_descriptor_table_length = 1;

    tprintf(" -> waiting for AHCI device to finish reading data...\n");
    while (port->command_and_status & 0x8000);

    port->command_and_status |= 0x0010; // FRE start
    port->command_and_status |= 0x0001; // ST start

    tprintf("port configured!\n");
}

void ahci_handler::ahci_init(pci_device_address address) {
    pci_device_address command_address = extend_pci_device_address(address, 0x04);
    uint32_t pci_command = read_pci_information(command_address) & 0xFFFF;
    write_pci_information(command_address, pci_command | 0x0006);

    uint32_t abar_register = read_pci_information(extend_pci_device_address(address, 0x24));
    if ((abar_register & 0x7) != 0 || (abar_register & 0xFFFFFFF0) == 0) {
        tprintf("AHCI ERROR: invalid memory BAR5: 0x%x\n", abar_register);
        return;
    }

    uint64_t abar_physical_address = abar_register & 0xFFFFFFF0;
    auto *hba = static_cast<volatile ahci_mem *>(
        mem_management::map_mmio(abar_physical_address, 0x1100)
    );
    if (!hba) {
        tprintf("AHCI ERROR: could not map BAR5 at 0x%x\n", static_cast<uint32_t>(abar_physical_address));
        return;
    }
    hba->global_host_control |= 1u << 31;
    tprintf("AHCI Version: %x.%x\n", hba->version >> 16, hba->version & 0xFFFF);

    // Scanning all 32 ports for hard drive
    uint32_t implemented_ports = hba->port_implemented;
    tprintf("AHCI implemented ports: 0x%x\n", implemented_ports);
    for (int i = 0; i < 32; i++) {
        bool is_port_i_implemented = implemented_ports & (1u << i);

        if (is_port_i_implemented) {
            volatile ahci_port *port = &hba->ports[i];
            uint8_t det = port->SATA_status & 0x0F;

            if (det == 3){
                if (port->signature == SATA_SIGNATURE) {
                    tprintf("SATA-Festplatte an Port %d gefunden!\n", i);
                    ahci_port_configure(port, i);
                    tprintf("Port %d erfolgreich konfiguriert!\n", i);

                    // Register the drive globally for the FAT32 driver
                    ports[number_of_ahci_ports] = port;
                    number_of_ahci_ports++;
                }
            }
        }
    }
}


int ahci_handler::ahci_dma_transfer(
    int port_no,
    uint64_t block_address,
    uint32_t number_of_blocks,
    void* buffer,
    bool is_write
) {
    // PREPARE PORT
    volatile ahci_port *port = ports[port_no];
    port->interrupt_status = ALL_POSSIBLE_INTERRUPTS_TO_THIS_PORT;
    int slot = 0;

    //PREPARE HEADER OF PORT
    volatile ahci_command_header *command_header_of_port = &command_list[port_no];
    command_header_of_port->command_fis_length = 5;
    command_header_of_port->write = is_write;

    //PREPARE TABLE ENTRY OF PORT BY CLEARING IT
    volatile ahci_command_table *command_table_entry_of_port = &command_table [port_no];
    uint8_t *byte_ptr = (uint8_t *)command_table_entry_of_port;
    for (size_t k = 0; k < sizeof(ahci_command_table); k++)
    {
        byte_ptr[k] = 0;
    }

    // Split transfer at 4KB page boundaries to prevent physical memory overwrites
    uint32_t bytes_remaining = number_of_blocks * 512;
    uint8_t *curr_buf = (uint8_t *)buffer;
    int prdt_index = 0;
    uint64_t buf_phys = mem_management::virtual_to_physical(buffer);

    while (bytes_remaining > 0)
    {
        if (prdt_index >= 8)
        {
            tprintf("AHCI ERROR: Transfer exceeds max PRDT entries (8)!\n");
            return 0;
        }

        uint64_t phys = mem_management::virtual_to_physical(curr_buf);
        uint32_t offset_in_page = (uint32_t)(phys & 0xFFF);
        uint32_t chunk_size = 4096 - offset_in_page;
        if (chunk_size > bytes_remaining)
        {
            chunk_size = bytes_remaining;
        }

        command_table_entry_of_port->prdt_entry[prdt_index].data_base_address = (uint32_t)phys;
        command_table_entry_of_port->prdt_entry[prdt_index].data_base_address_upper = (uint32_t)(phys >> 32);
        command_table_entry_of_port->prdt_entry[prdt_index].byte_count = chunk_size - 1;
        command_table_entry_of_port->prdt_entry[prdt_index].interrupt_on_completion = (bytes_remaining == chunk_size) ? 1 : 0;

        curr_buf += chunk_size;
        bytes_remaining -= chunk_size;
        prdt_index++;
    }

    command_header_of_port->physical_region_descriptor_byte_count = prdt_index; // Set the actual number of PRDT entries used

    volatile uint8_t *fis = (volatile uint8_t *)command_table_entry_of_port->command_fis;
    fis[0] = AHCI_FIS_TYPE_REG_H2D;
    fis[1] = AHCI_FIS_CMD_FLAG;
    fis[2] = is_write ? AHCI_CMD_WRITE : AHCI_CMD_READ;

    fis[4] = (uint8_t)block_address;
    fis[5] = (uint8_t)(block_address >> 8);
    fis[6] = (uint8_t)(block_address >> 16);
    fis[7] = AHCI_LBA_MODE_FLAG;

    fis[8] = (uint8_t)(block_address >> 24);
    fis[9] = (uint8_t)(block_address >> 32);
    fis[10] = (uint8_t)(block_address >> 40);

    fis[12] = (uint8_t)number_of_blocks;
    fis[13] = (uint8_t)(number_of_blocks >> 8);

    __asm__ volatile("mfence" ::: "memory");

    // Debugging
    uint64_t check_clb = ((uint64_t)port->command_list_base_address_upper << 32) | port->command_list_base_address;
    uint64_t check_ctba = ((uint64_t)command_header_of_port->command_table_descriptor_base_address_upper << 32)
        | command_header_of_port->command_table_descriptor_base_address;

    tprintf("AHCI HARDWARE-DEBUG:\n");
    tprintf("  -> Command List Phys:  0x%x\n", port->command_list_base_address);
    tprintf("  -> Command List Phys:  0x%x\n", port->command_list_base_address_upper);
    tprintf("  -> Command Table Phys: 0x%x\n", check_ctba);
    tprintf("  -> Daten-Puffer Phys:  0x%x\n", buf_phys);

    volatile uint32_t spin = 0;
    while ((port->task_file_data & (AHCI_FIS_CMD_FLAG | AHCI_PORT_FB_OFFSET)))
    {
        spin++;
        if (spin > 1000000)
        {
            tprintf("AHCI ERROR: Harddrive blocked (tfd: 0x%x)\n", port->task_file_data);
            return 0;
        }
    }

    // Send instruction
    port->command_issue = (1 << slot);

    spin = 0;
    while (1)
    {
        uint32_t ci_status = port->command_issue;
        if ((ci_status & (1 << slot)) == 0)
        {
            break;
        }

        if (port->interrupt_status & (1 << 30))
        {
            tprintf("AHCI ABBRUCH: DMA-Fehler!\n");
            return 0;
        }

        spin++;
        if (spin > 2000000)
        {
            tprintf("AHCI TIMEOUT! (ci: 0x%x, tfd: 0x%x)\n", port->command_issue, port->task_file_data);
            return 0;
        }
        __asm__ volatile("pause" ::: "memory");
    }

    return 1;
}

int ahci_handler::ahci_read (int port_no, uint64_t block_address, uint32_t number_of_blocks, uint8_t* destination) {
    return ahci_dma_transfer(port_no, block_address, number_of_blocks, destination, 0);
}

int ahci_handler::ahci_write  (int port_no, uint64_t block_address, uint32_t number_of_blocks, uint8_t* origin) {
    return ahci_dma_transfer(port_no, block_address, number_of_blocks, origin, 1);
}
