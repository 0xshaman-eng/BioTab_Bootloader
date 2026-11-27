/**
  ******************************************************************************
  * @file    transport.h
  * @author  Shaman Karunaratne
  * @brief   Generic transport dispatcher. This is the ONLY file in the
  *          project that is allowed to know both UART and USB exist --
  *          uart_transport.c and usb_transport.c each only know about their
  *          own hardware. Firmware_Update_Protocol() and firmware_protocol.c
  *          call Transport_Receive()/Transport_Transmit() exclusively; they
  *          never call UART_ or VCP_ functions directly.
  ******************************************************************************
  *
  * Adding a future transport (e.g. OTA) means: write ota_transport.h/.c with
  * matching OTA_Receive()/OTA_Transmit() functions, add one enum value here,
  * and add one branch in transport.c. Nothing else in the project changes.
  ******************************************************************************
  */

#ifndef TRANSPORT_H
#define TRANSPORT_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32h7xx_hal.h"
#include <stdint.h>

typedef enum
{
    TRANSPORT_NONE = 0,  /* no transport chosen yet */
    TRANSPORT_UART,
    TRANSPORT_USB,
} ActiveTransport_t;

/**
  * @brief  One-time setup for all transports. Call once at boot, after
  *         MX_USB_DEVICE_Init(). Internally calls UART_Transport_Init()
  *         and USB_Transport_Init().
  */
void Transport_Init(void);

/**
  * @brief  Records which transport won the STARTUP race (or is being
  *         resumed on). Every later Transport_Receive/Transmit call
  *         dispatches based on this.
  */
void Transport_SetActive(ActiveTransport_t transport);

/**
  * @brief  Returns the currently active transport (TRANSPORT_NONE if not
  *         yet decided).
  */
ActiveTransport_t Transport_GetActive(void);

/**
  * @brief  Blocking receive with timeout, dispatched to whichever
  *         transport is currently active. Same contract as
  *         HAL_UART_Receive()/VCP_Receive(): HAL_OK if len bytes were
  *         received, HAL_TIMEOUT otherwise.
  * @retval HAL_ERROR if called before Transport_SetActive() has ever been
  *         called (programming error -- should never happen once Phase 3
  *         is wired up).
  */
HAL_StatusTypeDef Transport_Receive(uint8_t *buf, uint16_t len, uint32_t timeout);

/**
  * @brief  Blocking transmit with timeout, dispatched to whichever
  *         transport is currently active.
  */
HAL_StatusTypeDef Transport_Transmit(uint8_t *buf, uint16_t len, uint32_t timeout);

#ifdef __cplusplus
}
#endif

#endif /* TRANSPORT_H */
