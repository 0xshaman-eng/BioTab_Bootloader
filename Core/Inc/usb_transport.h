/**
  ******************************************************************************
  * @file    usb_transport.h
  * @author  Shaman Karunaratne
  * @brief   Blocking-style USB CDC transport, drop-in replacement for
  *          HAL_UART_Receive/HAL_UART_Transmit in the firmware update protocol.
  ******************************************************************************
  *
  * Usage:
  *   Replace:  HAL_UART_Receive(&huart3, buf, len, timeout)
  *   With:     VCP_Receive(buf, len, timeout)
  *
  *   Replace:  HAL_UART_Transmit(&huart3, buf, len, timeout)
  *   With:     VCP_Transmit(buf, len, timeout)
  *
  * Both functions preserve the same return semantics as their HAL_UART
  * counterparts (HAL_OK / HAL_TIMEOUT / HAL_ERROR), so no other logic in
  * the protocol state machine needs to change.
  ******************************************************************************
  */

#ifndef USB_TRANSPORT_H
#define USB_TRANSPORT_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32h7xx_hal.h"
#include <stdint.h>

/**
  * @brief  Initialize the transport ring buffer. Call once after
  *         MX_USB_DEVICE_Init().
  */
void USB_Transport_Init(void);

/**
  * @brief  Blocking receive with timeout, mirrors HAL_UART_Receive() signature
  *         minus the huart handle.
  * @param  buf: destination buffer
  * @param  len: number of bytes to receive
  * @param  timeout: timeout in ms (use HAL_MAX_DELAY to block forever)
  * @retval HAL_OK if len bytes were received, HAL_TIMEOUT otherwise
  */
HAL_StatusTypeDef VCP_Receive(uint8_t *buf, uint16_t len, uint32_t timeout);

/**
  * @brief  Blocking transmit with timeout, mirrors HAL_UART_Transmit() signature
  *         minus the huart handle. Retries internally while the USB CDC IN
  *         endpoint reports busy.
  * @param  buf: source buffer
  * @param  len: number of bytes to send
  * @param  timeout: timeout in ms
  * @retval HAL_OK on success, HAL_TIMEOUT / HAL_ERROR otherwise
  */
HAL_StatusTypeDef VCP_Transmit(uint8_t *buf, uint16_t len, uint32_t timeout);

/**
  * @brief  Returns number of bytes currently available to read without blocking.
  *         Useful if you want a non-blocking "peek" for the opcode byte instead
  *         of blocking forever on HAL_MAX_DELAY.
  */
uint32_t VCP_Available(void);

/**
  * @brief  Feed raw bytes into the transport ring buffer.
  *         MUST be called from CDC_Receive_FS() in usbd_cdc_if.c, i.e. runs
  *         in USB OTG interrupt context. Do not call from anywhere else.
  * @param  data: pointer to received bytes (owned by the USB stack, copy out)
  * @param  len:  number of bytes received in this USB packet
  */
void USB_Transport_RxCallback(uint8_t *data, uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* USB_TRANSPORT_H */
