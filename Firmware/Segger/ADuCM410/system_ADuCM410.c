/*!
 *****************************************************************************
 * @file:   SpiLib.c
 * @brief:  source file of SPI interface library
 *-----------------------------------------------------------------------------
 *
Copyright (c) 2013-2018 Analog Devices, Inc. All Rights Reserved.

This software is proprietary to Analog Devices, Inc. and its licensors.
By using this software you agree to the terms of the associated
Analog Devices Software License Agreement.
 ******************************************************************************/

#include "system_ADuCM410.h"

/* define the clock multiplexer input frequencies */
#define __HFOSC    16000000
#define __SPLL     160000000 // 80000000
uint32_t SystemCoreClock = __SPLL; // __HFOSC

void SystemInit() {
  // all setting are not retain, if user change them
  pADI_ALLON->RSTKEY = 0x2009;
  pADI_ALLON->RSTKEY = 0x0426;
  pADI_ALLON->RSTCFG = 0xF;
  pADI_CACHE->KEY = 0xF123F456;
  pADI_CACHE->SETUP |= BITM_CC_SETUP_CCEN; // enable cache

#if (__FPU_PRESENT == 1u) && (__FPU_USED == 1u)
  /* the FPU is disabled by default so enable FPU (NEON and VFP)
   * set the System Control Block, Coprocessor Access Control Register bits:
   * CP10 = grant CP10 coprocessor privileges and user mode access (full
   access)
   * CP11 = grant CP11 coprocessor privileged and user mode access (full
   access)
   * (CP10 and CP11 MUST be the same or "BEHAVIOR IS UNPREDICTABLE")
   */
  SCB->CPACR |= ((3UL << 10 * 2) |
                 (3UL << 11 * 2)); /* set CP10 and CP11 for Full Access */
#endif

  /* Flush instruction and data pipelines to insure assertion of new
  settings.
   */
  __ISB();
  __DSB();
}