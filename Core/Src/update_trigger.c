/**
  ******************************************************************************
  * @file    update_trigger.c
  * @author  Shaman Karunaratne
  * @brief   Reset-persistent flag used to request bootloader update mode.
  *          SHARED between bootloader and application - keep both copies same.
  ******************************************************************************
  */

#include "update_trigger.h"
#include "main.h"   /* pulls in stm32h7xx_hal.h */

static bool s_initialised = false;

void UpdateTrigger_Init(void)
{
  if (s_initialised)
  {
    return;
  }

  /* Bus clock for the RTC/backup register block on APB4.
   * On H7 this macro sets RCC_APB4ENR_RTCAPBEN and reads it back to guarantee
   * the write has landed before the next access. */
  __HAL_RCC_RTC_CLK_ENABLE();

  /* Remove backup domain write protection (PWR->CR1 DBP).
   * Reads would work without this, but writes would be silently discarded -
   * which is exactly the failure mode that looks like "the bootloader never
   * sees my flag". */
  HAL_PWR_EnableBkUpAccess();

  s_initialised = true;
}

void UpdateTrigger_Request(void)
{
  UpdateTrigger_Init();

  RTC->BKP0R = UPDATE_TRIGGER_MAGIC;

  /* Read back to force the write out of any buffer before we pull the rug. */
  (void)RTC->BKP0R;

  /* Push out anything still sitting in the write buffer, then reset. */
  __DSB();
  __ISB();

  NVIC_SystemReset();   /* does not return */
}

bool UpdateTrigger_CheckAndClear(void)
{
  uint32_t value;

  UpdateTrigger_Init();

  value = RTC->BKP0R;

  /* Always clear, even on a mismatch. If we only cleared on a match, a
   * corrupted-but-matching value could never be flushed, and if we cleared
   * conditionally the bootloader could re-enter update mode on the next
   * reset without the app ever asking. */
  RTC->BKP0R = 0x00000000u;
  (void)RTC->BKP0R;

  return (value == UPDATE_TRIGGER_MAGIC);
}

bool UpdateTrigger_Peek(void)
{
  UpdateTrigger_Init();
  return (RTC->BKP0R == UPDATE_TRIGGER_MAGIC);
}
