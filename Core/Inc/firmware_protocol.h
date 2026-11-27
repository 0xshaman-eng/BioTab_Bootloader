/**
  ******************************************************************************
  * @file    firmware_protocol.h
  * @author  Shaman Karunaratne
  * @brief   Firmware update protocol definitions and function prototypes
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  ******************************************************************************
  */

#ifndef __FIRMWARE_PROTOCOL_H
#define __FIRMWARE_PROTOCOL_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include <stdint.h>

/* Protocol Opcodes ----------------------------------------------------------*/
#define OPCODE_STARTUP      0xAA    // Startup / Sync byte sent by host
#define OPCODE_HEADER       0x01    // Header packet
#define OPCODE_DATA         0x02    // Data packet
#define OPCODE_FOOTER       0x03    // Footer packet
#define OPCODE_ACK          0x0A    // Acknowledgment
#define OPCODE_NACK         0x15    // Negative acknowledgment
#define OPCODE_DEBUG        0x0D    // Debug message (bootloader to host only)

/* Error Codes ---------------------------------------------------------------*/
/* Header Packet Error Codes (0x01 - 0x0F) */
#define ERROR_HEADER_UART_RX        0x01    // UART receive error for header
#define ERROR_HEADER_CRC            0x02    // Header CRC validation failed
#define ERROR_HEADER_ERASE          0x03    // Flash erase error during header processing

/* Data Packet Error Codes (0x10 - 0x1F) */
#define ERROR_DATA_NOT_READY        0x10    // Not in correct state to receive data
#define ERROR_DATA_UART_RX          0x11    // UART receive error for data
#define ERROR_DATA_SEQ_NUM          0x12    // Sequence number mismatch
#define ERROR_DATA_CRC              0x13    // Data packet CRC validation failed
#define ERROR_DATA_LENGTH           0x14    // Invalid data length
#define ERROR_DATA_FLASH_WRITE      0x15    // Flash write error

/* Footer Packet Error Codes (0x20 - 0x2F) */
#define ERROR_FOOTER_NOT_READY      0x20    // Not in correct state to receive footer
#define ERROR_FOOTER_UART_RX        0x21    // UART receive error for footer
#define ERROR_FOOTER_CRC            0x22    // Footer CRC validation failed
#define ERROR_FOOTER_PACKET_COUNT   0x23    // Total packet count mismatch
#define ERROR_FOOTER_MEM_MAPPED     0x24    // Failed to enable memory-mapped mode
#define ERROR_FOOTER_SHA256         0x25    // SHA-256 verification failed
#define ERROR_FOOTER_FLASH_WRITE    0x26    // Flash write error during footer processing
#define ERROR_FOOTER_ERASE          0x27    // Flash erase error during footer processing

/* Packet Sizes --------------------------------------------------------------*/
#define HEADER_PACKET_SIZE  41      // 1 + 4 + 32 + 4 bytes
#define DATA_PACKET_SIZE    265     // 1 + 2 + 2 + 256 + 4 bytes
#define FOOTER_PACKET_SIZE  8       // 1 + 2 + 1 + 4 bytes
#define ACK_PACKET_SIZE     4       // 1 + 1 + 2 bytes
#define NACK_PACKET_SIZE    5       // 1 + 1 + 2 + 1 bytes

#define DATA_CHUNK_SIZE     256     // 256 bytes per data packet

/* State Machine States ------------------------------------------------------*/
typedef enum {
    MASTER_STATE_READY = 0,
    MASTER_STATE_BOOT,
    MASTER_STATE_BOOT_UPDATE,
    MASTER_STATE_ERROR
} MasterState_t;

typedef enum {
    UPDATE_STATE_IDLE = 0,
    UPDATE_STATE_HEADER_RECEIVED,
    UPDATE_STATE_READY,
    UPDATE_STATE_FOOTER_RECEIVED,
    UPDATE_STATE_UPDATE_DONE,
    UPDATE_STATE_BANK1_READY,
    UPDATE_STATE_FIRMWARE_UPDATED,
    UPDATE_STATE_ERROR
} UpdateState_t;

typedef struct {
    UpdateState_t state;
    uint32_t firmware_size;
    uint32_t total_bytes_written;
    uint16_t expected_seq_number;
    uint16_t total_packets_received;
    uint32_t flash_write_address;
    uint8_t received_sha256[32];
    uint8_t rx_packet_buffer[DATA_PACKET_SIZE];
} BootloaderContext_t;

#include "sha256.h"

#define NV_CONFIG_MAGIC_WORD 0x5AA5C33C

typedef struct __attribute__((packed)) {
    uint32_t magic_word;
    uint32_t commit_counter;     // Incremented on every write. Solves the Ping-Pong tie-breaker.
    
    // Feature 1: Bank Status
    uint32_t bank1_status;       // 1 = Valid, 0 = Invalid
    uint32_t bank2_status;       // 1 = Valid, 0 = Invalid
    
    // Feature 2: Resume Capability
    uint32_t update_in_progress;  // Flag 
    BootloaderContext_t boot_ctx; // Full context struct (seq num, bytes written, etc)
    
    // Integrity
    uint32_t crc32;               // MUST BE LAST. CRC32 of everything above this field.
} BootloaderNVConfig_t;

/* Packet Structures ---------------------------------------------------------*/

/* Header Packet: [Opcode(1) | FileSize(4) | SHA256(32) | CRC32(4)] */
typedef struct __attribute__((packed)) {
    uint8_t opcode;             // 0x01
    uint32_t file_size;         // Total firmware size in bytes (little-endian)
    uint8_t sha256_hash[32];    // SHA-256 hash of firmware
    uint32_t crc32;             // CRC-32 of opcode + file_size + sha256_hash
} HeaderPacket_t;

/* Data Packet: [Opcode(1) | SeqNum(2) | Length(2) | Data(256) | CRC32(4)] */
typedef struct __attribute__((packed)) {
    uint8_t opcode;             // 0x02
    uint16_t seq_number;        // Sequence number (little-endian)
    uint16_t length;            // Data length (up to 256 bytes, little-endian)
    uint8_t data[256];          // Binary data
    uint32_t crc32;             // CRC-32 of opcode + seq_number + length + data
} DataPacket_t;

/* Footer Packet: [Opcode(1) | TotalPackets(2) | Reserved(1) | CRC32(4)] */
typedef struct __attribute__((packed)) {
    uint8_t opcode;             // 0x03
    uint16_t total_packets;     // Total number of data packets sent (little-endian)
    uint8_t reserved;           // Reserved byte (0x00)
    uint32_t crc32;             // CRC-32 of opcode + total_packets + reserved
} FooterPacket_t;

/* ACK Packet: [Opcode(1) | AckedOpcode(1) | SeqNum(2)] */
typedef struct __attribute__((packed)) {
    uint8_t opcode;             // 0x0A
    uint8_t acked_opcode;       // Opcode being acknowledged
    uint16_t seq_number;        // Sequence number (0 for header/footer)
} ACKPacket_t;

/* NACK Packet: [Opcode(1) | NackedOpcode(1) | SeqNum(2) | ErrorCode(1)] */
typedef struct __attribute__((packed)) {
    uint8_t opcode;             // 0x15
    uint8_t nacked_opcode;      // Opcode being negative acknowledged
    uint16_t seq_number;        // Sequence number (0 for header/footer)
    uint8_t error_code;         // Error code (1, 2, or 3)
} NACKPacket_t;

/* Function Prototypes -------------------------------------------------------*/

/**
  * @brief  Calculate CRC-32 using STM32 hardware CRC peripheral
  * @param  data: Pointer to data buffer
  * @param  length: Length of data in bytes
  * @retval CRC-32 value
  */
uint32_t CRC32_Calculate(const uint8_t *data, uint32_t length);

/**
  * @brief  Send ACK packet via UART
  * @param  acked_opcode: Opcode being acknowledged
  * @param  seq_number: Sequence number (0 for header/footer)
  * @retval None
  */
void Protocol_SendACK(uint8_t acked_opcode, uint16_t seq_number);

/**
  * @brief  Send NACK packet via UART
  * @param  nacked_opcode: Opcode being negative acknowledged
  * @param  seq_number: Sequence number (0 for header/footer)
  * @param  error_code: Error code (1, 2, or 3)
  * @retval None
  */
void Protocol_SendNACK(uint8_t nacked_opcode, uint16_t seq_number, uint8_t error_code);

/**
  * @brief  Send Debug message via UART
  * @param  message: Null-terminated debug string to send
  * @retval None
  */
void Protocol_SendDebug(const char *message);

#ifdef __cplusplus
}
#endif

#endif /* __FIRMWARE_PROTOCOL_H */
