#include "ahci_device_manager.h"
#include <cstdint>

// THE FOLLOWING CODE IS ORIGINALLY FROM https://wiki.osdev.org/AHCI, BUT WAS ALTERED!
typedef enum
{
	FIS_TYPE_REG_H2D	= 0x27,	// Register FIS - host to device
	FIS_TYPE_REG_D2H	= 0x34,	// Register FIS - device to host
	FIS_TYPE_DMA_ACT	= 0x39,	// DMA activate FIS - device to host
	FIS_TYPE_DMA_SETUP	= 0x41,	// DMA setup FIS - bidirectional
	FIS_TYPE_DATA		= 0x46,	// Data FIS - bidirectional
	FIS_TYPE_BIST		= 0x58,	// BIST activate FIS - bidirectional
	FIS_TYPE_PIO_SETUP	= 0x5F,	// PIO setup FIS - device to host
	FIS_TYPE_DEV_BITS	= 0xA1,	// Set device bits FIS - device to host
} fis_type;

typedef struct _fis_register_host2device
{
	// DWORD 0
	uint8_t  fis_type;	// FIS_TYPE_REG_H2D
	uint8_t  port_multiplier:4;	    // Port multiplier
	uint8_t  reserved_space_0:3;	// Reserved
	uint8_t  command_control:1;		// 1: Command, 0: Control
	uint8_t  command_register;	    // Command register
	uint8_t  feature_register;	    // Feature register, 7:0
	// DWORD 1
	uint8_t  LBA_register_0;		// LBA low register, 7:0
	uint8_t  LBA_register_1;		// LBA mid register, 15:8
	uint8_t  LBA_register_2;		// LBA high register, 23:16
	uint8_t  device_register;		// Device register
	// DWORD 2
	uint8_t  LBA_register_3;		// LBA register, 31:24
	uint8_t  LBA_register_4;		// LBA register, 39:32
	uint8_t  LBA_register_5;		// LBA register, 47:40
	uint8_t  featuere_register;	    // Feature register, 15:8
	// DWORD 3
	uint8_t  countl;		// Count register, 7:0
	uint8_t  counth;		// Count register, 15:8
	uint8_t  isochronous_command_completion;		// Isochronous command completion
	uint8_t  control;	    // Control register
	// DWORD 4
	uint8_t  reserved_space_1[4];	// Reserved
} fis_register_host2device;

typedef struct _fis_register_device2host
{
	// DWORD 0
	uint8_t  fis_type;    // FIS_TYPE_REG_D2H
	uint8_t  port_multiplier:4;     // Port multiplier
	uint8_t  reserved_space_0:2;    // Reserved
	uint8_t  interrupt_bit:1;       // Interrupt bit
	uint8_t  reserved_space_1:1;    // Reserved
	uint8_t  status_register;       // Status register
	uint8_t  error_register;        // Error register
	// DWORD 1
	uint8_t  LBA_register_0;        // LBA low register, 7:0
	uint8_t  LBA_register_1;        // LBA mid register, 15:8
	uint8_t  LBA_register_2;        // LBA high register, 23:16
	uint8_t  device_register;       // Device register
	// DWORD 2
	uint8_t  LBA_register_3;        // LBA register, 31:24
	uint8_t  LBA_register_4;        // LBA register, 39:32
	uint8_t  LBA_register_5;        // LBA register, 47:40
	uint8_t  reserved_space_2;      // Reserved
	// DWORD 3
	uint8_t  countl;                // Count register, 7:0
	uint8_t  counth;                // Count register, 15:8
	uint8_t  reserved_space_3[2];   // Reserved
	// DWORD 4
	uint8_t  reserved_space_4[4];   // Reserved
} fis_register_device2host;

typedef struct _fis_data
{
	// DWORD 0
	uint8_t  fis_type;	            // FIS_TYPE_DATA
	uint8_t  port_multiplier:4;	    // Port multiplier
	uint8_t  reserved_space_0:4;    // Reserved
	uint8_t  reserved_space_1[2];	// Reserved
	// DWORD 1 ~ N
	uint32_t data[1];	            // Payload
} fis_data;

typedef struct _fis_pio_setup
{
	// DWORD 0
	uint8_t  fis_type;	            // FIS_TYPE_PIO_SETUP
	uint8_t  port_multiplier:4;	    // Port multiplier
	uint8_t  reserved_space_0:1;	// Reserved
	uint8_t  data_transfer_direction:1;		// Data transfer direction, 1 - device to host
	uint8_t  interrupt_bit:1;		// Interrupt bit
	uint8_t  reserved_space_1:1;
	uint8_t  status;		        // Status register
	uint8_t  error;		            // Error register
	// DWORD 1
	uint8_t  LBA_register_0;		// LBA low register, 7:0
	uint8_t  LBA_register_1;		// LBA mid register, 15:8
	uint8_t  LBA_register_2;		// LBA high register, 23:16
	uint8_t  device_register;		// Device register
	// DWORD 2
	uint8_t  LBA_register_3;		// LBA register, 31:24
	uint8_t  LBA_register_4;		// LBA register, 39:32
	uint8_t  LBA_register_5;		// LBA register, 47:40
	uint8_t  reserved_space_2;	    // Feature register, 15:8
	// DWORD 3
	uint8_t  countl;		        // Count register, 7:0
	uint8_t  counth;		        // Count register, 15:8
	uint8_t  reserved_space_3;		// Reserved
	uint8_t  e_status;	            // New value of status register
	// DWORD 4
	uint16_t transfer_count;		// Transfer count
	uint8_t  reserved_space_4[2];	// Reserved
} fis_pio_setup;

typedef struct _fis_dma_setup
{
	// DWORD 0
	uint8_t  fis_type;	            // FIS_TYPE_DMA_SETUP
	uint8_t  port_multiplier:4;	    // Port multiplier
	uint8_t  reserved_space_0:1;    // Reserved
	uint8_t  data_transfer_direcrion:1; // Data transfer direction, 1 - device to host
	uint8_t  interrupt_bit:1;		// Interrupt bit
	uint8_t  auto_activate:1;       // Auto-activate. Specifies if DMA Activate FIS is needed
    uint8_t  reserved_space_1[2];   // Reserved
	//DWORD 1&2
    uint64_t DMAbufferID;           // DMA Buffer Identifier. Used to Identify DMA buffer in host memory.
                                    // SATA Spec says host specific and not in Spec. Trying AHCI spec might work.
    //DWORD 3
    uint32_t reserved_space_2;      //More reserved
    //DWORD 4
    uint32_t DMAbufOffset;          //Byte offset into buffer. First 2 bits must be 0
    //DWORD 5
    uint32_t TransferCount;         //Number of bytes to transfer. Bit 0 must be 0
    //DWORD 6
    uint32_t reserved_space_3;      //Reserved
} fis_dma_setup;

typedef volatile struct _hba_port
{
	uint32_t command_list_base_address;		    // 0x00, command list base address, 1K-byte aligned
	uint32_t command_list_base_address_uppee;   // 0x04, command list base address upper 32 bits
	uint32_t FIS_base_address;		            // 0x08, FIS base address, 256-byte aligned
	uint32_t FIS_base_address_upper;		    // 0x0C, FIS base address upper 32 bits
	uint32_t interrupt_status;		            // 0x10, interrupt status
	uint32_t interrupt_enable;		            // 0x14, interrupt enable
	uint32_t command_and_status;		        // 0x18, command and status
	uint32_t reserved_space_0;		            // 0x1C, Reserved
	uint32_t task_file_data;		            // 0x20, task file data
	uint32_t signature;		                    // 0x24, signature
	uint32_t SATA_status;		                // 0x28, SATA status (SCR0:SStatus)
	uint32_t SATA_control;		                // 0x2C, SATA control (SCR2:SControl)
	uint32_t SATA_error;		                // 0x30, SATA error (SCR1:SError)
	uint32_t SATA_active;		                // 0x34, SATA active (SCR3:SActive)
	uint32_t command_issue;		                // 0x38, command issue
	uint32_t SATA_notification;		            // 0x3C, SATA notification (SCR4:SNotification)
	uint32_t FIS_based_switch_control;		    // 0x40, FIS-based switch control
	uint32_t reserved_space_1[11];	            // 0x44 ~ 0x6F, Reserved
	uint32_t vendor[4];	                        // 0x70 ~ 0x7F, vendor specific
} hba_port;

typedef volatile struct _hba_mem
{
	// 0x00 - 0x2B, Generic Host Control
	uint32_t host_capability;		                // 0x00, Host capability
	uint32_t global_host_control;		            // 0x04, Global host control
	uint32_t interrupt_status;		                // 0x08, Interrupt status
	uint32_t port_implemented;		                // 0x0C, Port implemented
	uint32_t version;		                        // 0x10, Version
	uint32_t command_completion_coalescing_control;	// 0x14, Command completion coalescing control
	uint32_t command_completion_coalescing_ports;	// 0x18, Command completion coalescing ports
	uint32_t enclosure_management_location;		    // 0x1C, Enclosure management location
	uint32_t enclosure_management_control;		    // 0x20, Enclosure management control
	uint32_t host_capabilities_extended;		    // 0x24, Host capabilities extended
	uint32_t OS_handof_control_and_status;		    // 0x28, BIOS/OS handoff control and status
	uint8_t  reserved_space[0xA0-0x2C];             // 0x2C - 0x9F, Reserved
	uint8_t  vendor[0x100-0xA0];                    // 0xA0 - 0xFF, Vendor specific registers
	hba_port ports[1];                              // 0x100 - 0x10FF, Port control registers
} hba_mem;


class ahci_handler {
    private:

    public:
        ahci_handler(pci_device_address address);
};
