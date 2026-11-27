# BioTab Bootloader

**Author:** Shaman Karunaratne

Custom bootloader for the STM32H750B. It lives in internal flash and runs the application from external QSPI at `0x90000000`.

When the application asks for an update, it resets into this bootloader. The bootloader then takes a new firmware image over **USB-C** or **BLE (USART3)** and writes it to external flash.

## How an update starts

The application and the bootloader share `Core/Inc/update_trigger.h` and `Core/Src/update_trigger.c`. Keep both copies identical.

1. The application calls `UpdateTrigger_Request()`.
2. That writes `UPDATE_TRIGGER_MAGIC` (`0xB00760AD`) into the RTC backup register `RTC->BKP0R` and calls `NVIC_SystemReset()`. The backup register survives a warm reset. Ordinary RAM does not.
3. After reset, the bootloader calls `UpdateTrigger_CheckAndClear()`. A matching magic value means the application requested update mode. The flag is cleared in the same call, so a stale value cannot trap the board in the bootloader.
4. The status LED stays on (the normal 1-second blink is skipped) and the bootloader listens for the host sync byte `0xAA` for **10 seconds**.
5. On a normal power-up, with no request from the application, it listens for **5 seconds**, then jumps to the application if Bank 1 is valid.

If an update was interrupted, or Bank 1 is invalid while Bank 2 still holds a verified image, the listen window does not time out. The bootloader stays in update mode until the host finishes or a new image is received.

## Upload paths

Both links use the same packet protocol. The first interface that delivers `0xAA` owns the session. The other is ignored until the next reset.

| Path | Interface | What the host sees |
| :--- | :--- | :--- |
| **USB-C** | USB OTG FS, CDC virtual COM port | Product string `BioTab Bootloader` (VID `0x0483`, PID `0x5740`) |
| **BLE** | USART3, 3,686,400 baud, 8N1 | UART to the BLE module. TX = PB10, RX = PB11 |

After `0xAA`, the bootloader answers on the winning link:

```text
Bootloader Online
 Version 1.0.0
```

The host then sends the image: header, 256-byte data chunks, footer. Each packet is checked with CRC-32. The full image is checked with SHA-256 before it replaces the running application. On success the bootloader resets and boots the new firmware from Bank 1.

Before jumping to the application on a normal boot, the bootloader stops and de-initializes USB so the host sees a clean disconnect. USART3 is de-initialized as well.

## Firmware flow

Incoming data is written to Bank 2 (download area, offset `0x04000000`). After SHA-256 matches the header, Bank 2 is copied into Bank 1 and Bank 1 is marked valid. The application always executes from `0x90000000`. Bank 2 is never executed in place.

Progress is stored in a ping-pong config at the end of the external flash. A power loss mid-update can resume from the last checkpoint. The independent watchdog runs only during an update. If it resets the MCU, the bootloader clears the in-progress flag and falls back to a valid application when one exists.

## Application side

From the application, request an update with:

```c
#include "update_trigger.h"

UpdateTrigger_Request();   /* writes the magic, resets, does not return */
```

The host (USB-C serial tool, or the BLE module on USART3) must send `0xAA` within the 10-second window after that reset.

Link the application for external QSPI at `0x90000000`. Leave the last 8 KB of the external flash for the bootloader config (`0x97FFE000` and `0x97FFF000`).

## Where the logic lives

| File | Role |
| :--- | :--- |
| `Core/Src/main.c` | Boot decision, listen window, jump to the application |
| `Core/Src/update_trigger.c` | Auto-reset handshake with the application |
| `Core/Inc/firmware_protocol.h` | Packet layout, opcodes, error codes |
| `Core/Src/firmware_protocol.c` | ACK, NACK, CRC |
| `Core/Src/transport.c` | Chooses USB or USART3 for the session |
| `Core/Src/usb_transport.c` | USB-C CDC path |
| `Core/Src/uart_transport.c` | BLE / USART3 path |
| `Core/Src/qspi.c` | External flash erase, write, memory-mapped mode |
