/**
  ******************************************************************************
  * @file    uart_transport.c
  * @author  Shaman Karunaratne
  * @brief   Interrupt-driven, ring-buffered UART transport implementation.
  ******************************************************************************
  *
  * Mirrors usb_transport.c's design: a single-producer / single-consumer ring
  * buffer, where the producer is the USART3 RXNE interrupt (via
  * UART_Transport_RxByte) and the consumer is the main loop (via
  * UART_Receive). Safe without locks: exactly one producer, one consumer,
  * 32-bit index reads/writes are atomic on Cortex-M7.
  ******************************************************************************
  */

#include "uart_transport.h"
#include "usart.h"   /* declares huart3 */

/* Sized above the largest single read (265-byte data packet) with headroom,
 * matching the USB ring buffer size for symmetry. */
#define UART_RX_RING_SIZE  2048

static volatile uint8_t  rx_ring[UART_RX_RING_SIZE];
static volatile uint32_t rx_head = 0; /* written only by ISR (producer) */
static volatile uint32_t rx_tail = 0; /* written only by main loop (consumer) */

void UART_Transport_Init(void)
{
    rx_head = 0;
    rx_tail = 0;

    /* Clear any stale error flags left over from before reset (overrun,
     * framing, noise). On H7 these are cleared by writing to ICR. */
    __HAL_UART_CLEAR_OREFLAG(&huart3);
    __HAL_UART_CLEAR_FEFLAG(&huart3);
    __HAL_UART_CLEAR_NEFLAG(&huart3);

    /* Enable the "RX register not empty" interrupt. From now on, every
     * arriving byte triggers USART3_IRQHandler, which calls
     * UART_Transport_RxByte() to stash the byte in the ring buffer. */
    __HAL_UART_ENABLE_IT(&huart3, UART_IT_RXNE);
}

/* Producer: called only from USART3_IRQHandler (interrupt context). */
void UART_Transport_RxByte(uint8_t byte)
{
    uint32_t next = (rx_head + 1u) % UART_RX_RING_SIZE;
    if (next != rx_tail)   /* drop byte if buffer full rather than corrupt */
    {
        rx_ring[rx_head] = byte;
        rx_head = next;
    }
}

static uint32_t rx_available(void)
{
    return (rx_head - rx_tail + UART_RX_RING_SIZE) % UART_RX_RING_SIZE;
}

uint32_t UART_Available(void)
{
    return rx_available();
}

HAL_StatusTypeDef UART_Receive(uint8_t *buf, uint16_t len, uint32_t timeout)
{
    uint32_t start = HAL_GetTick();
    uint16_t received = 0;

    while (received < len)
    {
        if (rx_available() > 0)
        {
            buf[received++] = rx_ring[rx_tail];
            rx_tail = (rx_tail + 1u) % UART_RX_RING_SIZE;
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

HAL_StatusTypeDef UART_Transmit(uint8_t *buf, uint16_t len, uint32_t timeout)
{
    /* Transmit path unchanged -- transmit was never the corruption problem.
     * Straight blocking HAL call. */
    return HAL_UART_Transmit(&huart3, buf, len, timeout);
}
