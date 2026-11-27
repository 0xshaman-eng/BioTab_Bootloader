/**
  ******************************************************************************
  * @file    uart_transport.h
  * @author  Shaman Karunaratne
  * @brief   Interrupt-driven, ring-buffered UART transport on USART3.
  *          Function-signature-compatible with usb_transport.h so the generic
  *          dispatcher (transport.c) treats UART and USB identically.
  ******************************************************************************
  *
  * Receive path is interrupt-driven (USART3 RXNE interrupt fires on every
  * incoming byte, pushing it into a ring buffer). UART_Receive() then reads
  * from that ring buffer with a blocking-with-timeout contract, mirroring
  * usb_transport.c exactly. This makes UART reception robust against being
  * briefly preempted by USB (or any other) interrupts during high-speed
  * bursts -- the byte is captured by the ISR into the buffer even if the
  * main loop is momentarily busy elsewhere.
  *
  * Transmit path stays simple/blocking -- transmit was never the problem.
  ******************************************************************************
  */

#ifndef UART_TRANSPORT_H
#define UART_TRANSPORT_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32h7xx_hal.h"
#include <stdint.h>

/**
  * @brief  One-time UART transport setup. Call once at boot (Transport_Init()
  *         calls this for you). Clears any stale error flags and enables the
  *         USART3 RXNE receive interrupt so bytes start being captured into
  *         the ring buffer.
  */
void UART_Transport_Init(void);

/**
  * @brief  Blocking receive with timeout, reading from the RX ring buffer.
  *         Same contract as VCP_Receive(): HAL_OK if len bytes were received,
  *         HAL_TIMEOUT otherwise.
  */
HAL_StatusTypeDef UART_Receive(uint8_t *buf, uint16_t len, uint32_t timeout);

/**
  * @brief  Blocking transmit with timeout on USART3 (unchanged, uses HAL).
  */
HAL_StatusTypeDef UART_Transmit(uint8_t *buf, uint16_t len, uint32_t timeout);

/**
  * @brief  Number of bytes currently available in the RX ring buffer without
  *         blocking. Used by the dual-listen STARTUP loop for a non-blocking
  *         peek, mirroring VCP_Available().
  */
uint32_t UART_Available(void);

/**
  * @brief  Push one received byte into the ring buffer. MUST be called only
  *         from the USART3 interrupt handler. Not for general use.
  */
void UART_Transport_RxByte(uint8_t byte);

#ifdef __cplusplus
}
#endif

#endif /* UART_TRANSPORT_H */
