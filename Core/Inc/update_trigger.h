/**
  ******************************************************************************
  * @file    update_trigger.h
  * @author  Shaman Karunaratne
  * @brief   Reset-persistent flag used to request bootloader update mode.
  *
  * SHARED FILE - an identical copy must exist in BOTH the bootloader project
  * and the application project. If you change UPDATE_TRIGGER_MAGIC here, you
  * MUST change it in the other project too, or the handshake silently fails.
  *
  * Mechanism:
  *   The RTC backup register RTC->BKP0R lives in the VBAT/backup domain and is
  *   NOT reset by a warm reset (NVIC_SystemReset). Ordinary SRAM is. So the
  *   application writes a magic value there, resets, and the bootloader reads
  *   it back on the other side of the reset.
  *
  * STM32H7 note:
  *   Backup register access needs only the RTCAPB bus clock
  *   (__HAL_RCC_RTC_CLK_ENABLE, which sets RCC_APB4ENR_RTCAPBEN) plus backup
  *   domain write access (PWR->CR1 DBP, via HAL_PWR_EnableBkUpAccess).
  *   The RTC peripheral itself does NOT need to be enabled in CubeMX, and no
  *   LSE/LSI clock source is required. There is also no
  *   __HAL_RCC_PWR_CLK_ENABLE() on H7 - PWR has no separate clock gate here.
  ******************************************************************************
  */

#ifndef UPDATE_TRIGGER_H
#define UPDATE_TRIGGER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* Magic value written to RTC->BKP0R to request forced update mode.
 * Chosen to be an unlikely power-on garbage pattern. */
#define UPDATE_TRIGGER_MAGIC   0xB00760ADu

/**
  * @brief  Enable access to the backup domain so BKP0R can be read/written.
  * @note   Call once, early in main(), BEFORE any other function in this file.
  *         Safe to call in both the bootloader and the application.
  */
void UpdateTrigger_Init(void);

/**
  * @brief  APPLICATION SIDE. Set the flag and reboot into the bootloader.
  * @note   Does not return.
  */
void UpdateTrigger_Request(void);

/**
  * @brief  BOOTLOADER SIDE. Test the flag and clear it in the same call.
  * @retval true  if the application requested forced update mode
  * @retval false otherwise (normal cold boot, or already consumed)
  * @note   Clearing is unconditional, so a stale flag can never cause the
  *         bootloader to trap itself in update mode across two resets.
  */
bool UpdateTrigger_CheckAndClear(void);

/**
  * @brief  Read the flag WITHOUT clearing it. Diagnostics only.
  */
bool UpdateTrigger_Peek(void);

#ifdef __cplusplus
}
#endif

#endif /* UPDATE_TRIGGER_H */
