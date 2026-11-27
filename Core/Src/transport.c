/**
  ******************************************************************************
  * @file    transport.c
  * @author  Shaman Karunaratne
  * @brief   Generic transport dispatcher implementation.
  ******************************************************************************
  */

#include "transport.h"
#include "uart_transport.h"
#include "usb_transport.h"

static volatile ActiveTransport_t active_transport = TRANSPORT_NONE;

void Transport_Init(void)
{
    active_transport = TRANSPORT_NONE;
    UART_Transport_Init();
    USB_Transport_Init();
}

void Transport_SetActive(ActiveTransport_t transport)
{
    active_transport = transport;
}

ActiveTransport_t Transport_GetActive(void)
{
    return active_transport;
}

HAL_StatusTypeDef Transport_Receive(uint8_t *buf, uint16_t len, uint32_t timeout)
{
    switch (active_transport)
    {
        case TRANSPORT_UART:
            return UART_Receive(buf, len, timeout);
        case TRANSPORT_USB:
            return VCP_Receive(buf, len, timeout);
        default:
            /* Transport_SetActive() was never called -- this indicates a
             * bug in the caller (e.g. Phase 3's dual-listen loop was
             * skipped). Fail loudly rather than silently picking one. */
            return HAL_ERROR;
    }
}

HAL_StatusTypeDef Transport_Transmit(uint8_t *buf, uint16_t len, uint32_t timeout)
{
    switch (active_transport)
    {
        case TRANSPORT_UART:
            return UART_Transmit(buf, len, timeout);
        case TRANSPORT_USB:
            return VCP_Transmit(buf, len, timeout);
        default:
            return HAL_ERROR;
    }
}
