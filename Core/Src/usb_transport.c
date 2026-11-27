/**
  ******************************************************************************
  * @file    usb_transport.c
  * @author  Shaman Karunaratne
  * @brief   Blocking-style USB CDC transport implementation.
  ******************************************************************************
  *
  * Design notes:
  *  - CDC_Receive_FS() runs in USB OTG_FS interrupt context and delivers data
  *    in bursts of up to CDC_DATA_FS_MAX_PACKET_SIZE (64) bytes at a time,
  *    with no relation to your protocol's packet boundaries. We decouple
  *    that from the protocol parser with a simple single-producer /
  *    single-consumer ring buffer:
  *       - Producer (ISR context): USB_Transport_RxCallback()
  *       - Consumer (main loop):   VCP_Receive()
  *    This is safe without locks as long as there is exactly one producer
  *    and one consumer and indices are read/written atomically (true for
  *    32-bit index access on Cortex-M7).
  *
  *  - VCP_Transmit() wraps CDC_Transmit_FS(), retrying while the endpoint
  *    reports USBD_BUSY, up to the given timeout. CDC_Transmit_FS() itself
  *    copies your buffer into the class driver's internal TX buffer before
  *    returning, so it's safe to reuse `buf` immediately after VCP_Transmit
  *    returns HAL_OK.
  ******************************************************************************
  */

#include "usb_transport.h"
#include "usbd_cdc_if.h"
#include <string.h>

/* Sized comfortably above your largest single read (264 bytes for a data
 * packet) with headroom for a couple of queued USB packets while the main
 * loop is busy doing flash writes/erases. Bump this up if you see stalls
 * under heavy throughput. */
#define USB_RX_RING_SIZE  2048

static volatile uint8_t  rx_ring[USB_RX_RING_SIZE];
static volatile uint32_t rx_head = 0; /* written only by USB ISR (producer) */
static volatile uint32_t rx_tail = 0; /* written only by main loop (consumer) */

void USB_Transport_Init(void)
{
    rx_head = 0;
    rx_tail = 0;
}

/* Called from CDC_Receive_FS() in usbd_cdc_if.c -- runs in USB IRQ context */
void USB_Transport_RxCallback(uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++)
    {
        uint32_t next = (rx_head + 1u) % USB_RX_RING_SIZE;
        if (next == rx_tail)
        {
            /* Ring full: we're overrunning because the main loop is stuck
             * (e.g. long flash erase). Drop remaining bytes rather than
             * corrupting the buffer. Increase USB_RX_RING_SIZE or reduce
             * time spent between VCP_Receive() calls if this happens. */
            break;
        }
        rx_ring[rx_head] = data[i];
        rx_head = next;
    }
}

static uint32_t rx_available(void)
{
    return (rx_head - rx_tail + USB_RX_RING_SIZE) % USB_RX_RING_SIZE;
}

uint32_t VCP_Available(void)
{
    return rx_available();
}

HAL_StatusTypeDef VCP_Receive(uint8_t *buf, uint16_t len, uint32_t timeout)
{
    uint32_t start = HAL_GetTick();
    uint16_t received = 0;

    while (received < len)
    {
        if (rx_available() > 0)
        {
            buf[received++] = rx_ring[rx_tail];
            rx_tail = (rx_tail + 1u) % USB_RX_RING_SIZE;
        }
        else
        {
            if ((timeout != HAL_MAX_DELAY) &&
                ((HAL_GetTick() - start) >= timeout))
            {
                return HAL_TIMEOUT;
            }
        }
    }
    return HAL_OK;
}

HAL_StatusTypeDef VCP_Transmit(uint8_t *buf, uint16_t len, uint32_t timeout)
{
    uint32_t start = HAL_GetTick();
    uint8_t  result;

    do
    {
        result = CDC_Transmit_FS(buf, len);

        if (result == USBD_OK)
        {
            return HAL_OK;
        }

        if (result != USBD_BUSY)
        {
            /* USBD_FAIL or device not configured/enumerated yet */
            return HAL_ERROR;
        }

        if ((HAL_GetTick() - start) >= timeout)
        {
            return HAL_TIMEOUT;
        }

    } while (result == USBD_BUSY);

    return HAL_ERROR;
}
