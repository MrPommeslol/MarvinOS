#pragma once

#include "ahci_handler.h"
#include <cstdint>
#include <cstddef>

#define MAX_PCI_DEVICES 16

#define PCI_STANDARD_ADDRESS_MASK 0x80000000u
#define PCI_OUTL_ADDRESS 0xCF8
#define PCI_INL_ADDRESS 0xCFC

#define PCI_ADDRESS_BUS_OFFSET 16
#define PCI_ADDRESS_DEVICE_OFFSET 11
#define PCI_ADDRESS_FUNCTION_OFFSET 8
#define PCI_OFFSET_MASK 0xFC

#define PCI_ID_MASK 0xFFFF
#define PCI_ID_STANDARD_VALUE 0xFFFF

#define PCI_ID_OFFSET 0x00
#define PCI_CLASS_REG_OFFSET 0x08

#define CLASS_REG_CLASS_OFFSET 24
#define CLASS_REG_SUBCLASS_OFFSET 16
#define CLASS_REG_PROG_IF_OFFSET 8

#define MASS_STORAGE 0x01
#define SATA 0x06
#define AHCI 0x01

#define MAX_AHCI_DEVICES 32
#define SECTOR_SIZE 512

typedef struct _pci_device {
    uint8_t bus;
    uint8_t device;
    uint8_t function;
} pci_device_information;

pci_device_address get_pci_device_address (pci_device_information pci_device);
pci_device_address extend_pci_device_address (pci_device_address original_address, uint8_t additional_info);

uint32_t read_pci_information (pci_device_address value);
void write_pci_information (pci_device_address address, uint32_t value);

bool is_device_ahci_device (pci_device_information pci_device);
bool is_device_existent (pci_device_information pci_device);

class ahci_device_manager {
    private:
        int number_of_ahci_storages = 0;
        ahci_handler *managed_ahci_devices[MAX_AHCI_DEVICES];

        void find_all_ahci_devices();
        ahci_handler *create_new_ahci_handler_from_id (pci_device_address address);

    public:
        ahci_device_manager() {
            find_all_ahci_devices();
        }
        int get_number_of_ahci_devices();
        ahci_handler *get_ahci_handler_by_id (int id);
};

// Globaler Zugriff auf den Device-Manager (definiert in main.cpp)
extern ahci_device_manager *g_ahci_manager;