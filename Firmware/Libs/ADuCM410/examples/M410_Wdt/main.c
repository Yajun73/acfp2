/*!
 *****************************************************************************
 * @file:
 * @brief:
 *-----------------------------------------------------------------------------
 *
Copyright (c) 2013-2018 Analog Devices, Inc. All Rights Reserved.

This software is proprietary to Analog Devices, Inc. and its licensors.
By using this software you agree to the terms of the associated
Analog Devices Software License Agreement.
 ******************************************************************************/

#include "ADuCM410.h"
#include "WdtLib.h"
#include "common.h"
#include "DioLib.h"
#include "ClkLib.h"

extern uint32_t currentVal;
extern volatile uint32_t wdtIntFlag;
extern volatile uint32_t wdtIntCnt;

// Function Definitions
void delay(uint32_t t);
void WdtTestInterrupt(void);
void WdtTestReset(void);
void WdtTestWindow(void);

uint32_t currentVal = 0;
volatile uint32_t wdtIntFlag = 0;
volatile uint32_t wdtIntCnt = 0;

void WdtTestInterrupt()
{
    gWdtSetup.load = 32768; //time out in 1 second
    gWdtSetup.intEn = 1;
    WdtSetup(&gWdtSetup);
    DEBUG_MESSAGE("WDTCON:0x%x",pADI_WDT->CON);
    DEBUG_MESSAGE("WDTLD:0x%x",(uint16_t)((pADI_WDT->LD)&0xFFFF));
    DEBUG_MESSAGE("MINLD:0x%x",pADI_WDT->MINLD);
    NVIC_EnableIRQ(WDT_IRQn);
    WdtGo(true);
}

void WdtTestReset()
{
    gWdtSetup.load = 32768; //time out in 1 second
    gWdtSetup.intEn = 0;
    WdtSetup(&gWdtSetup);
    WdtGo(true);
}

void WdtTestWindow()
{
    gWdtSetup.load = 32768; //time out in 1 second
    gWdtSetup.windowMinLoad = 10000;
    gWdtSetup.windowEn = 1;
    gWdtSetup.intEn = 1;
    WdtSetup(&gWdtSetup);
    NVIC_EnableIRQ(WDT_IRQn);
    WdtGo(true);
}


int main (void)
{

    wdtIntFlag = 0;
    wdtIntCnt = 0; 
    currentVal = 0;
    WdtGo(false);
    ClkSetup(&gClkSetup);
    SystemInit();
    INIT();
    SafetyWait();

    DEBUG_MESSAGE("Test Started");

    WdtTestInterrupt();
    //WdtTestReset();
    //WdtTestWindow();

    while(1)
    {
       WdtRefresh();
       DEBUG_PIN1_SET();
       delay(3922);
       DEBUG_PIN1_CLR();
//       if(wdtIntFlag)
//       {
//          wdtIntFlag = 0;
//          DEBUG_MESSAGE("Current value: 0x%x, IntCnt: %d",currentVal,wdtIntCnt);   
//       }
//
//       i1 = NVIC_GetEnableIRQ(WDT_IRQn);
//       i2 = NVIC_GetPendingIRQ(WDT_IRQn);            
//       i3 = NVIC_GetActive(WDT_IRQn);    
//       DEBUG_MESSAGE("IntFlag: %d",wdtIntFlag);    
//       DEBUG_MESSAGE("NVIC_GetEnableIRQ:0x%x",i1);
//       DEBUG_MESSAGE("NVIC_GetPendingIRQ:0x%x",i2);
//       DEBUG_MESSAGE("NVIC_GetActive:0x%x",i3);
//       delay(500000);
    }
}

void delay(uint32_t t)
{
   uint32_t i;
   for(i=0;i<t;i++);
}

void WDog_Tmr_Int_Handler(void)
{
   wdtIntFlag = 1;
   wdtIntCnt++;
   currentVal = pADI_WDT->VALS;
   DEBUG_MESSAGE("WdtInt");
   
}

//void HardFault_Handler(void)
//{
//   DEBUG_MESSAGE("hardfault");
//   while(1)
//   {
//   
//   }
//}




