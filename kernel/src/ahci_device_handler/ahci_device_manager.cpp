#include "ahci_device_manager.h"
#include "../io.h"
#include "../kprintf.h"
#include "../memory_management/memory_management.h"
#include <cstdint>
#include <new>


pci_device_address get_pci_device_address (pci_device_information pci) {
    pci_device_address address = PCI_STANDARD_ADDRESS_MASK
        | (pci.bus << PCI_ADDRESS_BUS_OFFSET)
        | (pci.device << PCI_ADDRESS_DEVICE_OFFSET)
        | (pci.function << PCI_ADDRESS_FUNCTION_OFFSET);

    return address;
}

pci_device_address extend_pci_device_address (pci_device_address original_address, uint8_t additional_info) {
    pci_device_address new_address = original_address
        | (additional_info & PCI_OFFSET_MASK);
    return new_address;
}

uint32_t read_pci_information (pci_device_address value) {
    outl(PCI_OUTL_ADDRESS, value);
    return inl(PCI_INL_ADDRESS);
}

void write_pci_information (pci_device_address address, uint32_t value) {
    outl(PCI_OUTL_ADDRESS, address);
    outl(PCI_INL_ADDRESS, value);
}

bool is_class_reg_ahci (uint32_t class_reg) {
    uint8_t class_code   = class_reg >> CLASS_REG_CLASS_OFFSET;
    uint8_t subclass     = class_reg >> CLASS_REG_SUBCLASS_OFFSET;
    uint8_t prog_if      = class_reg >> CLASS_REG_PROG_IF_OFFSET;

    return (
      class_code == MASS_STORAGE &&
      subclass == SATA &&
      prog_if == AHCI
    );
}

bool is_device_ahci_device (pci_device_information pci_device) {
    if (!is_device_existent(pci_device)) return false;

    pci_device_address address = get_pci_device_address(pci_device);
    pci_device_address request = extend_pci_device_address(address, PCI_CLASS_REG_OFFSET);

    uint32_t class_reg = read_pci_information(request);
    return is_class_reg_ahci(class_reg);
}

bool is_device_existent (pci_device_information pci_device) {
    pci_device_address address = get_pci_device_address(pci_device);
    uint32_t id = read_pci_information(address);

    return (id & PCI_ID_MASK) != PCI_ID_STANDARD_VALUE;
}

void ahci_device_manager::find_all_ahci_devices() {
    for (uint16_t bus = 0; bus < 256; bus++) {
        for (uint8_t device = 0; device < 32; device++) {
            pci_device_information device_info = {
                static_cast<uint8_t>(bus),
                device,
                0
            };

            if (!is_device_ahci_device(device_info))
                continue;

            if (number_of_ahci_storages >= MAX_AHCI_DEVICES)
                break;

            tprintf("AHCI-Storage found at Bus %u // DeviceID %u\n", bus, device);
            managed_ahci_devices[number_of_ahci_storages] = create_new_ahci_handler_from_id(get_pci_device_address(device_info));
            number_of_ahci_storages++;
        }
    }
}


ahci_handler *ahci_device_manager::get_ahci_handler_by_id (int id) {
    if (number_of_ahci_storages <= id) return nullptr;
    return managed_ahci_devices[id];
}

ahci_handler *ahci_device_manager::create_new_ahci_handler_from_id (pci_device_address address) {
    ahci_handler *ptr_on_new_handler = static_cast<ahci_handler *>(mem_management::malloc(sizeof(ahci_handler)));
    ::new (ptr_on_new_handler) ahci_handler(address);
    return ptr_on_new_handler;
}

int ahci_device_manager::get_number_of_ahci_devices() {
    return number_of_ahci_storages;
}
