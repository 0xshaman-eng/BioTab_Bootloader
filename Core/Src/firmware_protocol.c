/**
  ******************************************************************************
  * @file    firmware_protocol.c
  * @author  Shaman Karunaratne
  * @brief   Firmware update protocol implementation
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "firmware_protocol.h"
#include "usart.h"
#include "crc.h"
#include "transport.h"    /* NEW */

/* Private variables ---------------------------------------------------------*/

/* Function Implementations --------------------------------------------------*/

/**
  * @brief  Calculate CRC-32 using STM32 hardware CRC peripheral
  * @param  data: Pointer to data buffer
  * @param  length: Length of data in BYTES (not words - HAL handles byte processing)
  * @retval CRC-32 value
  * 
  * STM32 Hardware CRC Configuration (set in crc.c):
  * - Polynomial: 0x04C11DB7 (standard CRC-32)
  * - Initial value: 0xFFFFFFFF
  * - Input format: BYTES (CRC_INPUTDATA_FORMAT_BYTES)
  * - No input/output inversion
  * 
  * How it works:
  * - Since InputDataFormat = CRC_INPUTDATA_FORMAT_BYTES, HAL_CRC_Accumulate() 
  *   expects 'length' parameter to be NUMBER OF BYTES
  * - HAL internally calls CRC_Handle_8() which processes bytes optimally:
  *   - Packs 4 bytes into 32-bit words for efficiency
  *   - Handles remaining 1, 2, or 3 bytes correctly
  * - Works with ANY byte count: 37, 261, 4, etc.
  * 
  * Note: STM32 hardware CRC result is returned directly without XOR
  *       This matches the transmitter's CRC calculation (0xE91036AB)
  */
uint32_t CRC32_Calculate(const uint8_t *data, uint32_t length)
{
    uint32_t crc;
    
    /* Reset CRC calculation unit to initial value (0xFFFFFFFF) */
    __HAL_CRC_DR_RESET(&hcrc);
    
    /* Calculate CRC using hardware 
     * 'length' is in BYTES (not words) - HAL handles byte-by-byte processing
     * internally based on InputDataFormat configuration */
    crc = HAL_CRC_Accumulate(&hcrc, (uint32_t*)data, length);
    
    /* Return CRC value directly - no XOR needed */
    return crc;
}

/**
  * @brief  Send ACK packet via UART
  * @param  acked_opcode: Opcode being acknowledged
  * @param  seq_number: Sequence number (0 for header/footer)
  * @retval None
  */
void Protocol_SendACK(uint8_t acked_opcode, uint16_t seq_number)
{
    ACKPacket_t ack;
    
    ack.opcode = OPCODE_ACK;
    ack.acked_opcode = acked_opcode;
    ack.seq_number = seq_number;
    
    /* Send ACK packet via USB */
    Transport_Transmit((uint8_t*)&ack, sizeof(ACKPacket_t), HAL_MAX_DELAY);
}

/**
  * @brief  Send NACK packet via UART
  * @param  nacked_opcode: Opcode being negative acknowledged
  * @param  seq_number: Sequence number (0 for header/footer)
  * @param  error_code: Error code (1, 2, or 3)
  * @retval None
  */
void Protocol_SendNACK(uint8_t nacked_opcode, uint16_t seq_number, uint8_t error_code)
{
    NACKPacket_t nack;
    
    nack.opcode = OPCODE_NACK;
    nack.nacked_opcode = nacked_opcode;
    nack.seq_number = seq_number;
    nack.error_code = error_code;
    
    /* Send NACK packet via USB */
    Transport_Transmit((uint8_t*)&nack, sizeof(NACKPacket_t), HAL_MAX_DELAY);
}

/**
  * @brief  Send Debug message via UART
  * @param  message: Null-terminated debug string to send
  * @retval None
  */
void Protocol_SendDebug(const char *message)
{
    uint8_t opcode = OPCODE_DEBUG;
    
    /* Send DEBUG opcode */
    Transport_Transmit(&opcode, 1, HAL_MAX_DELAY);
    
    /* Send debug message string (null-terminated) */
    uint16_t length = 0;
    while(message[length] != '\0' && length < 255)
    {
        length++;
    }
    
    /* Send the debug string INCLUDING null terminator */
    if(length > 0)
    {
        Transport_Transmit((uint8_t*)message, length + 1, HAL_MAX_DELAY);  // +1 for null terminator
    }
}
