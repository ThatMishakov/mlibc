/* Copyright (c) 2024, Mikhail Kovalev
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 *    list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef _PMOS_IPC_H
#define _PMOS_IPC_H

#include <stdint.h>
#include <termios.h>
#include <sys/resource.h>

#if defined(__cplusplus)
extern "C" {
#endif

typedef struct IPC_Generic_Msg {
    uint32_t type;
} IPC_Generic_Msg;

#define IPC_Generic_Result_NUM 0x03
typedef struct IPC_Generic_Result {
    uint32_t type;
    int32_t result;
} IPC_Generic_Result;

#define IPC_MIN_SIZE         (sizeof(IPC_Generic_Msg))
#define IPC_RIGHT_SIZE(type) (sizeof(type))
#define IPC_TYPE(ptr)        (((IPC_Generic_Msg *)ptr)->type)

// Requests an interrupt right for the given parameters
#define IPC_Request_Int_NUM 0x01
typedef struct IPC_Request_Int {
    uint32_t type;
    uint32_t flags;
    uint32_t intno;
    uint32_t int_flags;
#define INTERRUPT_FLAG_LEVEL_TRIGGERED 0x1
#define INTERRUPT_FLAG_ACTIVE_LOW      0x2
} IPC_Request_Int;
#define IPC_Request_Int_FLAG_EXT_INTS 0x01

#define IPC_Request_Int_Reply_NUM 0x02
typedef struct IPC_Request_Int_Reply {
    uint32_t type;
    uint16_t flags;
    int16_t status;

    // The first right should be the interrupt source right...
} IPC_Request_Int_Reply;




#define IPC_Request_Serial_NUM 0x06
typedef struct IPC_Request_Serial {
    uint32_t type;
    uint32_t flags;
    uint64_t serial_id;
} IPC_Request_Serial;

#define IPC_Serial_Reply_NUM 0x07
// TODO: Document this
// See devicesd/include/serial.h for details
typedef struct IPC_Serial_Reply {
    uint32_t type;
    uint32_t flags;
    // 0 on success, -errno on failure
    int32_t result;

    uint64_t base_address;
    uint8_t access_type;
    uint8_t access_width;
    uint8_t interface_type;
    uint8_t pc_int_number;
    uint32_t baud_rate;
    uint8_t parity;
    uint8_t stop_bits;
    uint8_t flow_control;
    uint8_t terminal_type;
    uint32_t gsi_number;
    uint8_t interrupt_type;
    uint8_t reserved[7];
} IPC_Serial_Reply;

#define IPC_Request_PCI_Devices_NUM 0x08

// Descriptor for PCI device
// 0xffff means wildcard, otherwise the values are compared
struct IPC_PCIDevice {
    uint16_t vendor_id;
    uint16_t device_id;
    uint8_t class_code;
    uint8_t subclass;
    uint8_t prog_if;
    uint8_t reserved;
};

typedef struct IPC_Request_PCI_Devices {
    uint32_t type; // IPC_Request_PCI_Devices_NUM
    uint32_t flags;
    uint64_t reply_port;
    struct IPC_PCIDevice devices[];
} IPC_Request_PCI_Devices;

#define IPC_Request_PCI_Devices_Reply_NUM 0x09

struct IPC_PCIDeviceLocation {
    uint16_t group;
    uint8_t bus;
    uint8_t device;
    uint8_t function;
    uint8_t reserved;
};

typedef struct IPC_Request_PCI_Devices_Reply {
    uint32_t type; // IPC_Request_PCI_Devices_Reply_NUM
    uint32_t flags;
    int64_t result_num_of_devices; // Negative value on error, number of devices otherwise
    struct IPC_PCIDeviceLocation devices[];
} IPC_Request_PCI_Devices_Reply;

#define IPC_Request_PCI_Device_GSI_NUM 0x0C
typedef struct IPC_Request_PCI_Device_GSI {
    uint32_t type; // IPC_Request_PCI_Device_GSI_NUM
    uint16_t flags;

    // 0 for INTA, 1 for INTB, 2 for INTC, 3 for INTDº
    uint16_t pin;
} IPC_Request_PCI_Device_GSI;

#define IPC_Request_PCI_Device_GSI_Reply_NUM 0x0D
typedef struct IPC_Request_PCI_Device_GSI_Reply {
    uint32_t type; // IPC_Request_PCI_Device_GSI_Reply_NUM
    uint32_t flags;
    int32_t result; // Negative value on error, 0 on success
    uint32_t gsi;
} IPC_Request_PCI_Device_GSI_Reply;

#define IPC_PCI_Read_NUM 0x0F
typedef struct IPC_PCI_Read {
    uint32_t type;
    uint16_t offset;
    // {1, 2, 4} bytes
    uint16_t access_width;
} IPC_PCI_Read;

#define IPC_PCI_Write_NUM 0x10
typedef struct IPC_PCI_Write {
    uint32_t type;
    uint16_t offset;
    // {1, 2, 4} bytes
    uint16_t access_width;
    uint32_t data;
} IPC_PCI_Write;

#define IPC_PCI_Read_Result_NUM 0x11
typedef struct IPC_PCI_Read_Result {
    uint32_t type;
    // 0 on success, -errno error otherwise
    int32_t result;
    // If reading less than 32 bits, zero-extended
    uint32_t data;
} IPC_PCI_Read_Result;

#define IPC_PCI_Write_Result_NUM 0x12
typedef struct IPC_PCI_Write_Result {
    uint32_t type;
    int32_t result;
} IPC_PCI_Write_Result;

// Replies with IPC_Request_Int_Reply
// To get several interrupts, send several IPC_Request_ACPI_Interrupt messages with different index, until there is -ENOENT in the reply
#define IPC_Request_Interrupt_NUM 0x13
typedef struct IPC_Request_Interrupt {
    uint32_t type;
    uint16_t flags;
    uint16_t index;
} IPC_Request_Interrupt;

// Bitmask for the IPC_Request_Resource
enum {
    IPC_DEVICE_RESOURCE_UNKNOWN = 0,
    IPC_DEVICE_RESOURCE_IO_PORT = 1,
    IPC_DEVICE_RESOURCE_MMIO    = 2,
    IPC_DEVICE_RESOURCE_IRQ     = 4,
    IPC_DEVICE_RESOURCE_ANY     = 0xFFFFFFFF,
};

#define IPC_Request_Resource_NUM 0x14
typedef struct IPC_Request_Resource {
    uint32_t type;
    uint16_t flags;
    #define LOOKUP_TYPE_DEFAULT 0
    #define LOOKUP_TYPE_PCI_BAR 1
    uint16_t lookup_type;
    uint32_t resource_type;
    uint32_t resource_index;
    char resource_name[0]; 
} IPC_Request_Resource;

#define IPC_Get_Device_Type_NUM 0x015
typedef struct IPC_Get_Device_Type {
    uint32_t type;
    uint32_t flags;
} IPC_Get_Device_Type;

enum {
    IPC_DEVICE_TYPE_UNKNOWN = 0,
    IPC_DEVICE_TYPE_PCI = 1,
    IPC_DEVICE_TYPE_ACPI = 2,
    IPC_DEVICE_TYPE_VIRTIO = 3,
};

#define IPC_Get_Device_Type_Reply_NUM 0x016
typedef struct IPC_Get_Device_Type_Reply {
    uint32_t type;
    uint32_t device_type;
} IPC_Get_Device_Type_Reply;

#define IPC_Request_Resource_Reply_NUM 0x15
typedef struct IPC_Request_Resource_Reply {
    uint32_t type;
    uint32_t flags;
    int32_t result;
    uint32_t resource_type;
    uint64_t resource_start;
    uint64_t resource_length;
} IPC_Request_Resource_Reply;

#define IPC_PCI_Get_Capability_NUM 0x17
typedef struct IPC_PCI_Get_Capability {
    uint32_t type;
    uint16_t flags;
    uint16_t cap_id;
    uint32_t index;
} IPC_PCI_Get_Capability;

#define IPC_PCI_Get_Capability_Reply_NUM 0x18
typedef struct IPC_PCI_Get_Capability_Reply {
    uint32_t type;
    uint16_t flags;
    uint16_t offset;
    int32_t result;
} IPC_PCI_Get_Capability_Reply;

#define IPC_Kernel_Interrupt_NUM 0x20
typedef struct IPC_Kernel_Interrupt {
    uint32_t type;
} IPC_Kernel_Interrupt;

typedef uint64_t pmos_port_t;

#define IPC_Named_Right_Notification_NUM 0x21
typedef struct IPC_Named_Right_Notification {
    uint32_t type;
    int32_t result;
    char port_name[0];
} IPC_Named_Right_Notification;
#define NAMED_RIGHT_NOTIFICATION_STR_LEN(len) ((len) - sizeof(IPC_Named_Right_Notification));

#define IPC_Kernel_Request_Page_NUM 0x23
/// Page request for Memory Object
typedef struct IPC_Kernel_Request_Page {
    uint32_t type;
    uint32_t flags;
    uint64_t mem_object_id;
    uint64_t page_offset;
} IPC_Kernel_Request_Page;

#define IPC_Kernel_Group_Destroyed_NUM 0x24
/// Notification of port group destruction
typedef struct IPC_Kernel_Group_Destroyed {
    /// @brief  Message type (must be IPC_Kernel_Group_Destroyed_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// ID of the port group that had been destroyed
    uint64_t task_group_id;
} IPC_Kernel_Group_Destroyed;

/// Notification of task being removed from a group
#define Event_Group_Task_Removed_NUM 0x01
/// Notification of task being added to a group
#define Event_Group_Task_Added_NUM 0x02

#define IPC_Kernel_Group_Task_Changed_NUM 0x25
/// Notification of task group change of tasks
typedef struct IPC_Kernel_Group_Task_Changed {
    /// @brief  Message type (must be IPC_Kernel_Group_Task_Changed_NUM)
    uint32_t type;

    /// Flags
    uint16_t flags;

    /// Event type
    uint16_t event_type;

    /// ID of the task group that had been changed
    uint64_t task_group_id;

    /// ID of the task that has changed
    uint64_t task_id;
} IPC_Kernel_Group_Task_Changed;

#define IPC_Kernel_Receive_Right_Destroyed_NUM 0x26
/// Notification of receive right deletion
typedef struct IPC_Kernel_Receive_Right_Destroyed {
    /// @brief  Message type (must be IPC_Kernel_Receive_Right_Destroyed_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// The ID can be known from the right it is sent with
} IPC_Kernel_Receive_Right_Destroyed;

#define IPC_Kernel_Right_Destroyed_NUM 0x27
/// Notification of right deletion
typedef struct IPC_Kernel_Right_Destroyed {
    /// @brief  Message type (must be IPC_Kernel_Right_Destroyed_NUM)
    uint32_t type;

    /// Flags
    uint16_t flags;

    /// Right type
    uint16_t right_type;
} IPC_Kernel_Right_Destroyed;

#define IPC_Timer_Expired_NUM 0x28
/// Message sent when the timer (deadline) expires.
typedef struct IPC_Timer_Expired {
    /// @brief  Message type (must be IPC_Timer_Expired_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// Deadline in nanoseconds since the system boot
    uint64_t deadline;
} IPC_Timer_Expired;

#define IPC_Kernel_Process_Exited_NUM 0x29
/// Message sent to the process right watcher when the process exits. If
/// the right is destroyed, the normal IPC_Kernel_Right_Destroyed will be
/// sent instead.
typedef struct IPC_Kernel_Process_Exited {
    /// @brief  Message type (must be IPC_Kernel_Process_Exited_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// ID of the process that exited
    uint64_t process_id;

    /// Exit code of the process
    int32_t exit_code;

    uint32_t reserved;
} IPC_Kernel_Process_Exited;

#define IPC_Faccessat_NUM 0x30
typedef struct IPC_Faccessat {
    /// Message type (must be IPC_Faccessat_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// Access mode to check
    uint32_t mode;

    /// Path (without NULL terminator)
    char path[0];
} IPC_Faccessat;

#define IPC_Faccessat_Reply_NUM 0x31
typedef struct IPC_Faccessat_Reply {
    /// Message type (must be IPC_Faccessat_Reply_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// Result code (0 on success, -errno otherwise)
    int32_t result_code;
} IPC_Faccessat_Reply;

#define IPC_Readdir_NUM 0x32
typedef struct IPC_Readdir {
    /// Message type (must be IPC_Readdir_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;
} IPC_Readdir;

#define IPC_Readdir_Reply_NUM 0x33
typedef struct IPC_Readdir_Reply {
    /// Message type (must be IPC_Readdir_Reply_NUM)
    uint32_t type;

    /// Result code (0 on success, -errno otherwise)
    int16_t result_code;

    /// File type
    uint16_t file_type;

    /// Inode
    uint64_t inode;

    /// Offset of the next entry
    uint64_t next_offset;

    /// Name (without NULL terminator)
    char name[0];
} IPC_Readdir_Reply;

#define IPC_Chdir_NUM 0x34
typedef struct IPC_Chdir {
    /// Message type (must be IPC_Chdir_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// Path (without NULL terminator)
    char path[0];
} IPC_Chdir;

#define IPC_Chdir_Reply_NUM 0x35
typedef struct IPC_Chdir_Reply {
    /// Message type (must be IPC_Chdir_Reply_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// Result code (0 on success, -errno otherwise)
    int32_t result_code;
} IPC_Chdir_Reply;

#define IPC_Uname_NUM 0x36
typedef struct IPC_Uname {
    /// Message type (must be IPC_Uname_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;
} IPC_Uname;

#define IPC_Uname_Reply_NUM 0x37
typedef struct IPC_Uname_Reply {
    /// Message type (must be IPC_Uname_Reply_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// Result code (0 on success, -errno otherwise)
    int32_t result_code;

    /// Utsname structure
    //struct utsname utsname;
    char sysname[65];
    char nodename[65];
    char release[65];
    char version[65];
    char machine[65];
    char domainname[65];
} IPC_Get_Utsname_Reply;

#define IPC_Write_Plain_NUM 0x40
typedef struct IPC_Write_Plain {
    uint32_t type;
    char data[0];
} IPC_Write_Plain;

/// Registers a task with the VFS daemon in case it is not already
#define IPC_FLAG_REGISTER_IF_NOT_FOUND 0x01

#define IPC_Write_NUM 0x41
typedef struct IPC_Write {
    /// Message type (must be IPC_Write_NUM)
    uint32_t type;

    /// Flags changing the behaviour
    uint32_t flags;

#define IPC_FLAG_IO_OP_FIXED_OFFSET 0x01
#define IPC_FLAG_IO_OP_APPEND 0x02
#define IPC_FLAG_IO_OP_NONBLOCK 0x04

    /// Offset where the data should be written
    uint64_t offset;

    /// Data to be written
    char data[0];
} IPC_Write;

#define IPC_Read_NUM 0x42
typedef struct IPC_Read {
    /// Message type (must be IPC_Read_NUM)
    uint32_t type;

    /// Flags changing the behaviour
    uint32_t flags;

    /// Beginning of the file to be read
    uint64_t start_offset;

    /// Maximum size to be read
    uint64_t max_size;
} IPC_Read;

#define IPC_Seek_NUM 0x43
typedef struct IPC_Seek {
    /// Message type (must be IPC_Seek_NUM)
    uint32_t type;

    /// Flags changing the behaviour
    uint16_t flags;

    /// Whence to seek from
    uint16_t whence;

    /// Offset to seek to
    int64_t offset;
} IPC_Seek;

#define IPC_Get_Object_NUM 0x44
typedef struct IPC_Get_Object {
    /// Message type (must be IPC_Get_Object_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;
} IPC_Get_Object;

#define IPC_Poll_NUM 0x45
typedef struct IPC_Poll {
    /// Message type (must be IPC_Poll_NUM)
    uint32_t type;

#define IPC_POLL_FLAG_NONBLOCK 0x01
    /// Flags
    uint16_t flags;

    /// Events to poll for
    uint16_t events;
} IPC_Poll;


#define IPC_Ioctl_NUM 0x46
typedef struct IPC_Ioctl {
    /// Message type (must be IPC_Ioctl_NUM)
    uint32_t type;

    /// Flags changing the behaviour
    uint32_t flags;

    /// Ioctl request code
    uint64_t request;

    /// Data for the ioctl request (depending on the request)
    uint8_t data[0];
} IPC_Ioctl;

#define IPC_Getcwd_NUM 0x47
typedef struct IPC_Getcwd {
    /// Message type (must be IPC_Getcwd_NUM)
    uint32_t type;

    /// Flags changing the behaviour
    uint32_t flags;
} IPC_Getcwd;

#define IPC_Getcwd_Reply_NUM 0x48
typedef struct IPC_Getcwd_Reply {
    /// Message type (must be IPC_Getcwd_Reply_NUM)
    uint32_t type;

    /// Flags
    uint16_t flags;

    /// Result code (0 on success, -errno otherwise)
    int16_t result_code;

    /// Current working directory path
    char cwd[];
} IPC_Getcwd_Reply;

#define IPC_Read_Reply_NUM 0x50
typedef struct IPC_Read_Reply {
    /// Message type (must be IPC_Read_Reply_NUM)
    uint32_t type;

    /// Flags changing the behaviour
    uint16_t flags;

    /// Result of the operation
    int16_t result_code;

    /// Data that was read. The size can be deduced from the size of the message.
    unsigned char data[];
} IPC_Read_Reply;

#define IPC_Write_Reply_NUM 0x51
typedef struct IPC_Write_Reply {
    /// Message type (must be IPC_Write_Reply_NUM)
    uint32_t type;

    uint16_t flags;

    int16_t result_code;

    uint64_t bytes_written;
} IPC_Write_Reply;

#define IPC_Seek_Reply_NUM 0x52
typedef struct IPC_Seek_Reply {
    /// Message type (must be IPC_Seek_Reply_NUM)
    uint32_t type;

    uint16_t flags;

    int16_t result_code;

    uint64_t new_offset;
} IPC_Seek_Reply;

#define IPC_Get_Object_Reply_NUM 0x53
typedef struct IPC_Get_Object_Reply {
    /// Message type (must be IPC_Get_Object_Reply_NUM)
    uint32_t type;

    uint16_t flags;

    int16_t result_code;

    /// Memory object is passed as the first right
} IPC_Get_Object_Reply;

#define IPC_Poll_Reply_NUM 0x55
typedef struct IPC_Poll_Reply {
    /// Message type (must be IPC_Poll_Reply_NUM)
    uint32_t type;

    uint16_t flags;

    int16_t result_code;

    /// Events that occurred
    uint16_t events;
} IPC_Poll_Reply;

#define IPC_Ioctl_Reply_NUM 0x54
typedef struct IPC_Ioctl_Reply {
    /// Message type (must be IPC_Ioctl_Reply_NUM)
    uint32_t type;

    uint32_t flags;

    int64_t result_code;

    /// Output data (depends on the ioctl request)
    uint8_t data[0];
} IPC_Ioctl_Reply;

#define IPC_Stat_NUM 0x56
/// Message sent by the user process to VFS daemon get file stats
typedef struct IPC_Stat {
    /// Message type (must be IPC_Stat_NUMº)
    uint32_t type;

    /// Flags changing the behavior of the open operation
    uint32_t flags;

    /// Path of the file
    char path[];
} IPC_Stat;

#define IPC_Stat_Reply_NUM 0x57
/// Reply to the IPC_Stat message from the vfs daemon
typedef struct IPC_Stat_Reply {
    /// Message type (must be IPC_Stat_Reply_NUM)
    uint32_t type;

    /// Flags
    uint16_t flags;

    /// Result code (0 on success, -errno otherwise)
    int16_t result;

    /// Device ID
    uint64_t st_dev;

    /// File serial number
    uint64_t st_ino;

    /// Mode of the file
    uint64_t st_mode;

    /// Number of hard links to the file
    uint64_t st_nlink;

    /// User ID of the file
    uint32_t st_uid;

    /// Group ID of the file
    uint32_t st_gid;

    /// Device ID
    uint64_t st_rdev;

    /// File size
    uint64_t st_size;

    /// Time of last access
    uint64_t st_atim_tv_nsec;

    /// Time of last modification
    uint64_t st_mtim_tv_nsec;

    /// Time of last status change
    uint64_t st_ctim_tv_nsec;

    /// Block size
    uint64_t st_blksize;

    /// Number of blocks allocated
    uint64_t st_blocks;
} IPC_Stat_Reply;

#define IPC_Open_NUM 0x58
/// Message sent by the user process to VFS daemon to open a file
typedef struct IPC_Open {
    /// Message type (must be IPC_Open_NUM)
    uint32_t type;

    /// Flags changing the behavior of the open operation
    uint32_t flags;

    /// Path of the file to be opened (flexible array member)
    char path[];
} IPC_Open;

#define IPC_Open_Reply_NUM 0x59
typedef struct IPC_Open_Reply {
    /// Message type (must be IPC_Open_Reply_NUM)
    uint32_t type;

    /// Result code indicating the outcome of the open operation
    int32_t result_code;

    /// Flags associated with the file system
    uint32_t fs_flags;
} IPC_Open_Reply;

#define IPC_Execve_NUM 0x5a
typedef struct IPC_Execve {
    /// Message type (must be IPC_Execve_NUM)
    uint32_t type;

    /// Flags changing the behavior of the execve operation
    uint32_t flags;

    /// NULL-terminated path (including the terminating NULL character)
    uint64_t path_length;
    /// NULL-separated argv at data + path_length
    uint64_t args_length;
    /// NULL-separated envp at data + path_length + args_length
    uint64_t envs_length;

    char data[0];
} IPC_Execve;

#define IPC_Execve_Reply_NUM 0x5b
// If execve is successful, the reply is not sent, and the process is replaced by the new program.
typedef struct IPC_Execve_Reply {
    /// Message type (must be IPC_Execve_Reply_NUM)
    uint32_t type;

    /// Result code (error) indicating the outcome of the execve operation
    int32_t result_code;
} IPC_Execve_Reply;

#define IPC_Close_NUM 0x5c
/// Message sent by the user process to VFS daemon to close a file
typedef struct IPC_Close {
    /// Message type (must be IPC_Create_Consumer_Reply_NUM)
    uint32_t type;

    /// Flags changing the behaviour
    uint32_t flags;

    /// ID of the file system consumer
    uint64_t fs_consumer_id;

    /// ID of the file system
    uint64_t filesystem_id;

    /// ID of the file
    uint64_t file_id;
} IPC_Close;

#define IPC_Waitpid_NUM 0x5f
typedef struct IPC_Waitpid {
    /// Message type (must be IPC_Waitpid_NUM)
    uint32_t type;

    /// Flags changing the behavior of the waitpid operation
    uint32_t flags;

    /// Process ID to wait for
    pid_t pid;
} IPC_Waitpid;

#define IPC_Waitpid_Reply_NUM 0x60
typedef struct IPC_Waitpid_Reply {
    /// Message type (must be IPC_Waitpid_Reply_NUM)
    uint32_t type;

    /// Result code indicating the outcome of the waitpid operation
    int32_t result_code;

    /// Process ID of the terminated child process
    pid_t child_pid;

    /// Exit status of the terminated child process
    int status;

    /// Resource usage information of the terminated child process
    struct rusage rusage;
} IPC_Waitpid_Reply;

#define IPC_ACPI_Request_RSDT_NUM 0x60
typedef struct IPC_ACPI_Request_RSDT {
    uint32_t type;
    uint32_t flags;
} IPC_ACPI_Request_RSDT;

#define IPC_ACPI_RSDT_Reply_NUM 0x61
typedef struct IPC_ACPI_RSDT_Reply {
    uint32_t type;
    int32_t result;
    uint64_t descriptor;
} IPC_ACPI_RSDT_Reply;

#define IPC_FDT_Request_NUM 0x62
typedef struct IPC_FDT_Request {
    uint32_t type;
    uint32_t flags;
} IPC_FDT_Request;

#define IPC_FDT_Reply_NUM 0x63
typedef struct IPC_FDT_Reply {
    uint32_t type;
    int32_t result;
    uint64_t fdt_mem_object_id;
    uint32_t object_offset;
    uint32_t object_size;
} IPC_FDT_Reply;

// Structure used for registering a new PS/2 port by its driver
// command right 0, configuration port 1
#define IPC_PS2_Reg_Port_NUM 0x80
typedef struct IPC_PS2_Reg_Port {
    // Message type (must be equal to IPC_PS2_Reg_Port_NUM)
    uint32_t type;

    // Configuration flags
    uint32_t flags;
} IPC_PS2_Reg_Port;

// Structure that can be sent by both driver and PS2d for internal configuration
#define IPC_PS2_Config_NUM 0x81
typedef struct IPC_PS2_Config {
    // Message type (must be equal to IPC_PS2_Config_NUM)
    uint32_t type;

    // Configuration flags
    uint32_t flags;

    // Request type
    uint64_t request_type;

    // Result
    int64_t result;
} IPC_PS2_Config;
#define IPC_PS2_Config_Reg_Port \
    1 // Indicates the chanel where ps/2 driver should send the data and requests or 0 on failure

// Structure used for communicating new data received by PS/2 drivers to PS2d
#define IPC_PS2_Notify_Data_NUM 0x82
typedef struct IPC_PS2_Notify_Data {
    // Message type (must be equal to IPC_PS2_Notify_Data_NUM)
    uint32_t type;

    // Configuration flags
    uint32_t flags;

    // Data received by the port; size of the array should be determined by the message size
    char data[];
} IPC_PS2_Notify_Data;

// Structure used by PS2d to send data to devices
#define IPC_PS2_Send_Data_NUM 0x83
typedef struct IPC_PS2_Send_Data {
    // Message type (must be equal to IPC_PS2_Send_Data_NUM)
    uint32_t type;

    // Configuration flags
    uint32_t flags;

    // Data to be sent to the port; size of the array should be determined by the message size
    char data[];
} IPC_PS2_Send_Data;

// Structure to signal the status of the registered port
#define IPC_PS2_Reg_Port_Reply_NUM 0x84
typedef struct IPC_PS2_Reg_Port_Reply {
    // Message type (must be equal to IPC_Reg_port_Reply_NUM)
    uint32_t type;

    // Optional flags
    uint16_t flags;

    // Result (0 - success, negative - error)
    int16_t result;
} IPC_PS2_Reg_Port_Reply;

#define IPC_Mutex_Unlock_NUM 0xA0
typedef struct IPC_Mutex_Unlock {
    /// Message type (must be IPC_Mutex_Unlock_NUM)
    uint32_t type;

    /// Flags changing the behaviour
    uint32_t flags;
} IPC_Mutex_Unlock;

#define IPC_FS_Open_NUM 0xC0
typedef struct IPC_FS_Open {
    /// Message type (must be IPC_FS_Open_NUM)
    uint32_t type;

    /// Flags changing the behaviour
    uint32_t flags;

    /// ID of the file
    uint64_t inode;
} IPC_FS_Open;

#define IPC_Mount_FS_NUM 0xC2
/// Message sent by a user process to VFS daemon to mount a filesystem
typedef struct IPC_Mount_FS {
    /// Message type (must be IPC_Mount_FS_NUM)
    uint32_t num;

    /// Flags indicating the behavior of the mount operation
    uint32_t flags;

    /// Root file descriptor
    uint64_t root_fd;

    /// Path where the filesystem should be mounted (flexible array member)
    char mount_path[];
} IPC_Mount_FS;

#define IPC_UNMOUNT_FS_NUM 0xC3
/// Message sent by a user process to VFS daemon to unmount a filesystem
typedef struct IPC_Unmount_FS {
    /// Message type (must be IPC_UNMOUNT_FS_NUM)
    uint32_t num;

    /// Flags indicating the behavior of the unmount operation
    uint32_t flags;

    /// Port where the reply will be sent
    pmos_port_t reply_port;

    /// ID of the filesystem
    uint64_t filesystem_id;

    /// ID of the mountpoint to be unmounted
    uint64_t mountpoint_id;
} IPC_Unmount_FS;

#define IPC_FS_Resolve_Path_NUM 0xC4
typedef struct IPC_FS_Resolve_Path {
    /// Message type (must be IPC_FS_Resolve_Path_NUM)
    uint32_t type;

    /// Flags changing the behaviour
    uint32_t flags;

    /// ID of the file in the filesystem
    uint64_t inode;

    /// Name of the file node
    char path_name[];
} IPC_FS_Resolve_Path;

#define IPC_FS_Close_NUM 0xC6
/// Message sent by a VFS daemon to a filesystem driver to close a file
typedef struct IPC_FS_Close {
    /// Message type (must be IPC_FS_Close_NUM)
    uint32_t type;

    /// Flags changing the behaviour
    uint32_t flags;

    /// ID of the filesystem
    uint64_t filesystem_id;

    /// ID of the file
    uint64_t file_id;
} IPC_FS_Close;

#define IPC_FS_Stat_Dynamic_NUM 0xC7
/// Message sent by the VFS daemon to a filesystem driver to get file stats
/// that can change dynamically
typedef struct IPC_FS_Stat_Dynamic {
    /// Message type (must be IPC_FS_Stat_Dynamic_NUM)
    uint32_t type;

    /// Flags changing the behaviour
    uint32_t flags;

    /// Inode
    uint64_t inode;
} IPC_FS_Stat_Dynamic;

#define IPC_FS_Readlink_NUM 0xC8
/// Message sent by the VFS daemon to a filesystem driver to read the target of a symbolic link
typedef struct IPC_FS_Readlink {
    /// Message type (must be IPC_FS_Readlink_NUM)
    uint32_t type;

    /// Flags changing the behaviour
    uint32_t flags;

    /// Inode of the symbolic link
    uint64_t inode;
} IPC_FS_Readlink;

#define IPC_FS_Open_Reply_NUM 0xD0
typedef struct IPC_FS_Open_Reply {
    /// Message type (must be IPC_FS_OPEN_REPLY_NUM)
    uint32_t type;

    /// Result code indicating the outcome of the open operation
    int32_t result_code;

    /// Flags associated with the file system
    uint32_t fs_flags;
} IPC_FS_Open_Reply;

#define IPC_Mount_FS_Reply_NUM 0xD2
typedef struct IPC_Mount_FS_Reply {
    /// Message type (must be IPC_MOUNT_FS_REPLY_NUM)
    uint32_t type;

    /// Result code indicating the outcome of the mount operation
    int32_t result_code;
} IPC_Mount_FS_Reply;

#define IPC_UNMOUNT_FS_REPLY_NUM 0xD3
typedef struct IPC_Unmount_FS_Reply {
    /// Message type (must be IPC_UNMOUNT_FS_REPLY_NUM)
    uint32_t type;

    /// Result code indicating the outcome of the unmount operation
    int32_t result_code;
} IPC_Unmount_FS_Reply;

#define IPC_FS_Resolve_Path_Reply_NUM 0xD4
typedef struct IPC_FS_Resolve_Path_Reply {
    /// Message type (must be IPC_FS_Resolve_Path_Reply_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// Result code indicating the outcome of the operation
    int32_t result_code;

    /// File type
    uint32_t file_type;

    #define IPC_FILE_TYPE_BLOCK 006
    #define IPC_FILE_TYPE_CHAR 002
    #define IPC_FILE_TYPE_FIFO 001
    #define IPC_FILE_TYPE_REGULAR 010
    #define IPC_FILE_TYPE_DIRECTORY 004
    #define IPC_FILE_TYPE_LINK 012
    #define IPC_FILE_TYPE_SOCKET 014

    /// ID of the file node
    uint64_t file_id;

    /// Mode of the file node
    uint64_t st_mode;

    /// User ID of the file node
    uint32_t st_uid;

    /// Group ID of the file node
    uint32_t st_gid;

    /// Device ID
    uint64_t st_rdev;

    /// Block size
    uint64_t st_blksize;
} IPC_FS_Resolve_Path_Reply;

#define IPC_FS_PROPERTY_TYPE 0x01
#define IPC_FS_PROPERTY_UUID 0x02
#define IPC_FS_PROPERTY_LABEL 0x03
typedef struct IPC_FS_Property {
    /// ID of the property, e.g. UUID, label, etc.
    uint32_t property_id;
    /// Flags associated with the property
    uint32_t property_flags;
    /// Length of this structure including the header and data
    uint32_t property_length;
    /// Length of the data in bytes
    uint32_t data_length; 
    /// Data (the size is property_length - sizeof(IPC_FS_Property))
    uint8_t data[];
} IPC_FS_Property;

#define IPC_FS_Probe_Result_NUM 0xD7
typedef struct IPC_FS_Probe_Result {
    /// Message type (must be IPC_FS_Probe_Result_NUM)
    uint32_t type;

    /// Flags
    uint16_t flags;

    /// Result code indicating the outcome of the probe operation (negative value on error, 0 on success)
    int16_t result_code;

    /// FS properties (array of IPC_FS_Property structures, the total size can be deduced from the message size and property_length fields)
    uint8_t properties[];
} IPC_FS_Probe_Result;

#define IPC_FS_Mount_Request_Result_NUM 0xD8
typedef struct IPC_FS_Mount_Request_Result {
    /// Message type (must be IPC_FS_Mount_Request_Result_NUM)
    uint32_t type;

    /// Flags
    uint16_t flags;

    /// Result code
    int16_t result_code;
} IPC_FS_Mount_Request_Result;

#define IPC_FS_Stat_Dynamic_Reply_NUM 0xD9
typedef struct IPC_FS_Stat_Dynamic_Reply {
    /// Message type (must be IPC_FS_Stat_Dynamic_Reply_NUM)
    uint32_t type;

    /// Flags
    uint16_t flags;

    /// Result code indicating the outcome of the operation
    int16_t result_code;

    /// File size
    uint64_t st_size;

    /// Number of hard links to the file
    uint64_t st_nlink;

    uint64_t st_atim_tv_nsec;
    uint64_t st_mtim_tv_nsec;
    uint64_t st_ctim_tv_nsec;
    uint64_t st_btim_tv_nsec;

    /// Number of blocks allocated
    uint64_t st_blocks;
} IPC_FS_Stat_Dynamic_Reply;

#define IPC_FS_Readlink_Reply_NUM 0xDA
typedef struct IPC_FS_Readlink_Reply {
    /// Message type (must be IPC_FS_Readlink_Reply_NUM)
    uint32_t type;

    /// Result code indicating the outcome of the operation
    int32_t result_code;

    /// Link target path
    char path[0];
} IPC_FS_Readlink_Reply;

#define IPC_Pipe_Open_NUM 0xE0
typedef struct IPC_Pipe_Open {
    /// Message type (must be IPC_Pipe_Open_NUM)
    uint32_t type;

    /// Flags changing the behaviour
    uint32_t flags;
} IPC_Pipe_Open;

#define IPC_Pipe_Open_Reply_NUM 0xE1
typedef struct IPC_Pipe_Open_Reply {
    /// Message type (must be IPC_Pipe_Open_Reply_NUM)
    uint32_t type;

    /// Flags (excluding O_ACCMODE, must be set by the receiver accordingly to the end)
    uint32_t flags;

    /// Result code indicating the outcome of the open operation
    int32_t result_code;

    // On success, right 0 is read right, right 1 is write right
} IPC_Pipe_Open_Reply;

#define IPC_Openpt_NUM 0xE2
// This replies with IPC_Open_Reply
typedef struct IPC_Openpt {
    /// Message type (must be IPC_Openpt_NUM)
    uint32_t type;

    /// Flags (as passed by the posix_openpt() call)
    uint32_t flags;
} IPC_Openpt;

#define IPC_Ttyname_NUM 0xE5
typedef struct IPC_Ttyname {
    /// Message type (must be IPC_Ttyname_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;
} IPC_Ttyname;

#define IPC_Ttyname_Reply_NUM 0xE6
typedef struct IPC_Ttyname_Reply {
    /// Message type (must be IPC_Ttyname_Reply_NUM)
    uint32_t type;

    /// Result code indicating the outcome of the operation
    int16_t result_code;

    /// Flags
    uint16_t flags;

    /// TTY name
    char tty_name[0];
} IPC_Ttyname_Reply;

#define IPC_Disk_Register_NUM 0xF0
// Disks are identified by task group ID and disk ID pair
typedef struct IPC_Disk_Register {
    /// Message type (must be IPC_Disk_Register_NUM)
    uint32_t type;

    /// Flags changing the behaviour
    uint32_t flags;

    /// Port where the reply will be sent
    pmos_port_t reply_port;

    /// Port associated with the disk
    pmos_port_t disk_port;

    /// ID of the disk
    uint64_t disk_id;

    /// Task group ID of the disk
    uint64_t task_group_id;

    /// Sector count of the disk
    uint64_t sector_count;

    /// Logical sector size of the disk in bytes
    uint32_t logical_sector_size;

    /// Physical sector size of the disk in bytes
    uint32_t physical_sector_size;
} IPC_Disk_Register;

#define IPC_Disk_Open_NUM 0xF1
typedef struct IPC_Disk_Open {
    /// Message type (must be IPC_Disk_Open_NUM)
    uint32_t type;

    /// Flags changing the behaviour
    uint32_t flags;
#define IPC_DISK_OPEN_FLAG_CLOSE 0x01

    /// Port where the reply will be sent
    pmos_port_t reply_port;

    /// ID of the disk
    uint64_t disk_id;

    /// Task group ID of the disk
    uint64_t task_group_id;

    /// ID of the disk consumer
    uint64_t disk_consumer_id;
} IPC_Disk_Open;

#define IPC_Disk_Read_NUM   0xF2
typedef struct IPC_Disk_Read {
    /// Message type (must be IPC_Disk_Read_NUM)
    uint32_t type;

    /// Flags changing the behaviour
    uint32_t flags;

    /// Starting sector
    uint64_t start_sector;

    /// Number of sectors to read
    uint64_t sector_count;
} IPC_Disk_Read;

#define IPC_Disk_Create_Right_NUM 0xF3
typedef struct IPC_Disk_Create_Right {
    /// Message type (must be IPC_Disk_Create_Right_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// Starting sector
    uint64_t start_sector;

    /// Number of sectors to allow with the right
    uint64_t sector_count;
} IPC_Disk_Create_Right;

#define IPC_Disk_Write_NUM  0xF4
#define IPC_Disk_Notify_NUM 0xF5

#define IPC_Disk_Describe_NUM 0xF6
typedef struct IPC_Disk_Describe {
    /// Message type (must be IPC_Disk_Describe_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;
} IPC_Disk_Describe;

#define IPC_Disk_Register_Reply_NUM 0xF8
typedef struct IPC_Disk_Register_Reply {
    /// Message type (must be IPC_Disk_Register_Reply_NUM)
    uint32_t type;

    /// Flags
    uint16_t flags;

    /// Result code indicating the outcome of the registration
    int16_t result_code;

    /// ID of the disk (copied from the request)
    uint64_t disk_id;

    /// Port associated with the disk
    pmos_port_t disk_port;

    /// Task group ID for the port
    uint64_t task_group_id;
} IPC_Disk_Register_Reply;

#define IPC_Disk_Open_Reply_NUM 0xF9
typedef struct IPC_Disk_Open_Reply {
    /// Message type (must be IPC_Disk_Open_Reply_NUM)
    uint32_t type;

    /// Flags
    uint16_t flags;

    /// Result code indicating the outcome of the open operation
    int16_t result_code;

    /// ID of the disk
    uint64_t disk_id;

    /// Port associated with the disk
    pmos_port_t disk_port;

    /// Task group ID of the disk
    uint64_t task_group_id;

    /// ID of the disk consumer
    uint64_t disk_consumer_id;
} IPC_Disk_Open_Reply;

#define IPC_Disk_Read_Reply_NUM 0xFA
typedef struct IPC_Disk_Read_Reply {
    /// Message type (must be IPC_Disk_Read_Reply_NUM)
    uint32_t type;

    /// Flags
    uint16_t flags;

    /// Result code indicating the outcome of the read operation
    int16_t result_code;
} IPC_Disk_Read_Reply;

#define IPC_Disk_Describe_Reply_NUM 0xFE
typedef struct IPC_Disk_Describe_Reply {
    /// Message type (must be IPC_Disk_Describe_Reply_NUM)
    uint32_t type;

    /// Flags
    uint16_t flags;

    /// Result code indicating the outcome of the describe operation
    int16_t result_code;

    /// Sector count of the disk
    uint64_t sector_count;

    /// Logical sector size of the disk in bytes
    uint32_t logical_sector_size;

    /// Physical sector size of the disk in bytes
    uint32_t physical_sector_size;
} IPC_Disk_Describe_Reply;

#define IPC_Disk_Create_Right_Reply_NUM 0xF3
typedef struct IPC_Disk_Create_Right_Reply {
    /// Message type (must be IPC_Disk_Create_Right_Reply_NUM)
    uint32_t type;

    /// Flags
    uint16_t flags;

    /// Result code of creating the right...
    int16_t result_code;
} IPC_Disk_Create_Right_Reply;

#define IPC_Thread_Finished_NUM 0x100
/// @brief Message sent by the thread to the one calling pthread_join() when notifing that it has
/// finished.
typedef struct IPC_Thread_Finished {
    /// Message type (must be IPC_Thread_Finished_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// ID of the thread that has finished
    uint64_t thread_id;
} IPC_Thread_Finished;

#define IPC_Framebuffer_Request_NUM 0x120
/// @brief Request of the framebuffer to the bootstrap server or devices driver
typedef struct IPC_Framebuffer_Request {
    /// Message type (must be IPC_Framebuffer_Request_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;
} IPC_Framebuffer_Request;

#define IPC_Framebuffer_Reply_NUM 0x121
/// @brief Reply with the framebuffer address
typedef struct IPC_Framebuffer_Reply {
    /// Message type (must be IPC_Framebuffer_Reply_NUM)
    uint32_t type;

    /// Flags
    uint16_t flags;

    /// Result code
    int64_t result_code;

    // Framebuffer data
    uint64_t framebuffer_addr;
    uint32_t framebuffer_width;
    uint32_t framebuffer_height;
    uint32_t framebuffer_pitch;
    uint32_t framebuffer_bpp;
    uint16_t framebuffer_memory_model;
    uint8_t framebuffer_red_mask_size;
    uint8_t framebuffer_red_mask_shift;
    uint8_t framebuffer_green_mask_size;
    uint8_t framebuffer_green_mask_shift;
    uint8_t framebuffer_blue_mask_size;
    uint8_t framebuffer_blue_mask_shift;
} IPC_Framebuffer_Reply;

#define IPC_Register_Log_Output_NUM 0x140
typedef struct IPC_Register_Log_Output {
    /// Message type (must be IPC_Register_Log_Output_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// ID of the task that wants to register the log output
    uint64_t task_id;
} IPC_Register_Log_Output;

#define IPC_Log_Output_Reply_NUM 0x141
typedef struct IPC_Log_Output_Reply {
    /// Message type (must be IPC_Log_Output_Reply_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// Result code
    int64_t result_code;
} IPC_Log_Output_Reply;

#define IPC_Exit_NUM 0x160
typedef struct IPC_Exit {
    /// Message type (must be IPC_Exit_NUM)
    uint32_t type;

    /// Exit type
    uint32_t exit_type;
#define IPC_EXIT_TYPE_NORMAL   0
#define IPC_EXIT_TYPE_PTHREAD  1
#define IPC_EXIT_TYPE_ABNORMAL 2

    /// Exit code
    void *exit_code;
} IPC_Exit;

#define IPC_Request_Fork_NUM 0x161
typedef struct IPC_Request_Fork {
    /// Message type (must be IPC_Request_Fork_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// Port for the reply
    pmos_port_t reply_port;

    // The task that sends the message requests the fork
} IPC_Request_Fork;

#define IPC_Request_Fork_Reply_NUM 0x162
typedef struct IPC_Request_Fork_Reply {
    /// Message type (must be IPC_Request_Fork_Reply_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// Result code (0 for child, positive for parent, -errno for error)
    int64_t result;
} IPC_Request_Fork_Reply;

#define IPC_Refresh_Signals_NUM 0x170
typedef struct IPC_Refresh_Signals {
    /// Message type (must be IPC_Updated_Signals_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;
} IPC_Refresh_Signals;

#define IPC_Register_Process_NUM 0x180
typedef struct IPC_Register_Process {
    /// Message type (must be IPC_Register_Process_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;
} IPC_Register_Process;

#define IPC_Register_Process_Reply_NUM 0x181
typedef struct IPC_Register_Process_Reply {
    /// Message type (must be IPC_Register_Process_Reply_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;
#define REGISTER_PROCESS_REPLY_FLAG_EXISITING 0x01

    /// Result code
    int32_t result;

    /// PID
    int32_t pid;
} IPC_Register_Process_Reply;

#define IPC_Get_ID_NUM 0x182
typedef struct IPC_Get_ID {
    /// Message type (must be IPC_Get_ID_NUM)
    uint32_t type;

    /// Flags
    uint16_t flags;

    #define IPC_GET_ID_TYPE_PID 0x01
    #define IPC_GET_ID_TYPE_PPID 0x02
    #define IPC_GET_ID_TYPE_RUID 0x03
    #define IPC_GET_ID_TYPE_EUID 0x04
    #define IPC_GET_ID_TYPE_SUID 0x05
    #define IPC_GET_ID_TYPE_RGID 0x06
    #define IPC_GET_ID_TYPE_EGID 0x07
    #define IPC_GET_ID_TYPE_SGID 0x08

    /// ID to request
    uint16_t id_type;
} IPC_Get_ID;

#define IPC_Get_ID_Reply_NUM 0x183
typedef struct IPC_Get_ID_Reply {
    /// Message type (must be IPC_Get_ID_Reply_NUM)
    uint32_t type;

    /// Flags
    uint16_t flags;

    /// Result code
    int16_t result;

    /// ID value
    uint32_t id;
} IPC_Get_ID_Reply;

#define IPC_Get_ID_For_NUM 0x184
// Replies with IPC_Get_ID_Reply
typedef struct IPC_Get_ID_For {
    /// Message type (must be IPC_Get_ID_For_NUM)
    uint32_t type;

    /// Flags
    uint16_t flags;

    #define IPC_GET_ID_FOR_TYPE_PGID 0x01

    /// ID to request
    uint16_t id_type;

    /// PID of the process to get the ID for
    int32_t pid;
} IPC_Get_ID_For;

#define IPC_Kill_NUM 0x185
typedef struct IPC_Kill {
    /// Message type (must be IPC_Kill_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// PID of the process to send the signal to
    int32_t pid;

    /// Signal number to send
    int32_t signal;
} IPC_Kill;

#define IPC_Kill_Reply_NUM 0x186
typedef struct IPC_Kill_Reply {
    /// Message type (must be IPC_Kill_Reply_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// Result code (-errno)
    int32_t result;
} IPC_Kill_Reply;

#define IPC_Request_Right_Reply_NUM 0x18a
typedef struct IPC_Request_Right_Reply {
    /// Message type (must be IPC_Get_Right_Reply_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// Result (-errno)
    int64_t result;
} IPC_Request_Right_Reply;

// Replies with IPC_Setid_Reply
#define IPC_Setsid_NUM 0x18b
typedef struct IPC_Setsid {
    /// Message type (must be IPC_Setsid_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;
} IPC_Setsid;

// Replies with IPC_Setid_Reply
#define IPC_Setpgid_NUM 0x18c
typedef struct IPC_Setpgid {
    /// Message type (must be IPC_Setpgid_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// PID of the process to set the PGID for
    int32_t pid;

    /// PGID to set for the process
    int32_t pgid;
} IPC_Setpgid;

#define IPC_Setid_Reply_NUM 0x190
typedef struct IPC_Setid_Reply {
    /// Message type (must be IPC_Setsid_Reply_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// Result if negative, sid if positive (the new session leader)
    int32_t result_id;
} IPC_Setid_Reply;

struct IPC_Object_Property {
    // Also aligned to 8 I guess...
    uint16_t length;
    uint8_t type;
    uint8_t data_start;
    #define PROPERTY_TYPE_STRING 0x01
    #define PROPERTY_TYPE_INTEGER 0x02
    #define PROPERTY_TYPE_LIST 0x03
    char name[];
    // Null-terminated char array or uint64_t, after null-terminated name string
};

struct IPC_Bus_Object {
    // Aligned to 8 bytes?
    uint32_t size;
    uint16_t name_length;
    uint16_t properties_offset;

    /// Name, with '.' separator
    /// for example, pmos.disks.pci_11_22_33_44_ahci_port0
    char name[];
};
#define IPC_BUS_NEXT_OBJECT(ipc_object_ptr) (IPC_Bus_Object *)((char *)ipc_object_ptr + ipc_object_ptr->size)

#define IPC_BUS_Publish_Object_NUM 0x1a0
typedef struct IPC_BUS_Publish_Object {
    /// Message type (must be IPC_BUS_Publish_Object_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    struct IPC_Bus_Object object;
} IPC_BUS_Publish_Object;

#define IPC_BUS_Request_Object_NUM 0x1a1
typedef struct IPC_BUS_Request_Object {
    /// Message type (must be IPC_BUS_Request_Object_NUM)
    uint32_t type;

    /// TODO: Eager vs lazy flag?

    /// Flags
    uint32_t flags;

    /// Starting sequence for the objects to be sent (0 is the first number...)
    uint64_t start_sequence_number;

    /// Serialized filter data, aligned to 8 bytes.
    uint8_t data[];
} IPC_BUS_Request_Object;

#define IPC_BUS_Publish_Object_Reply_NUM 0x1b0
typedef struct IPC_BUS_Publish_Object_Reply {
    /// Message type (must be IPC_BUS_Publish_Object_Reply)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// Result (negative -> error)
    int32_t result;

    /// Reserved (for alignment)
    uint32_t reserved;

    /// New sequence number (starting with 1, shared globally)
    uint64_t sequence_number;
} IPC_BUS_Publish_Object_Reply;

#define IPC_BUS_Request_Object_Reply_NUM 0x1b1
typedef struct IPC_BUS_Request_Object_Reply {
    /// Message type (must be IPC_BUS_Request_Object_Reply_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// Result (negative -> error)
    int32_t result;

    /// Reserved (for alignment)
    uint32_t reserved;

    /// Sequence number of the next potential object with the same filter (so at least the object id + 1)
    uint64_t next_sequence_number;

    /// ID of the object (saves from deserializing it if that's not needed as well...)
    uint64_t object_id;

    /// Object data (for more objects, the same request should be sent again with the next_sequence_number)
    ///struct IPC_Bus_Object object;
    uint8_t object_data[];
} IPC_BUS_Request_Object_Reply;

#define IPC_Name_Right_NUM 0x1c0
typedef struct IPC_Name_Right {
    /// Message type (IPC_Name_Right_NUM)
    uint32_t type;

    // Flags
    uint32_t flags;

    /// Port name. The length is deduced from the message size
    char name[0];
} IPC_Name_Right;

#define IPC_Get_Named_Right_NUM 0x1c1
typedef struct IPC_Get_Named_Right {
    /// Message type (IPC_Name_Right_NUM)
    uint32_t type;

    // Flags
    uint32_t flags;
    
    /// Port name. The length is deduced from the message size
    char name[0];
} IPC_Get_Named_Right;


#define IPC_Name_Right_Reply_NUM 0x1d0
typedef struct IPC_Name_Right_Reply {
    /// Message type (IPC_Name_Right_Reply_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// Result
    int32_t result;
} IPC_Name_Right_Reply;

#define IPC_Start_Service_NUM 0x1e0
typedef struct IPC_Start_Service {
    /// Message type (IPC_Start_Service_NUM)
    uint32_t type;

    /// Flags
    uint32_t flags;

    /// cmdline string (gets parsed into arguments)
    char cmdline[0];
} IPC_Start_Service;

#define IPC_Start_Service_Result_NUM 0x1f0
typedef struct IPC_Start_Service_Result {
    /// Message type (IPC_Start_Service_Result_NUM)
    uint32_t type;

    /// Result (0 on success, -errno on error)
    int32_t result;

    /// ID of the instance
    uint64_t instance_id;
} IPC_Start_Service_Result;

#if defined(__cplusplus)
} /* extern "C" */
#endif

#endif
