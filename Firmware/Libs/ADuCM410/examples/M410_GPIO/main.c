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

// Function declaration
void delay(uint32_t t);
void testPwr(void);

void testPwr()
{
   DioOenPin(pADI_GPIO0,PIN0,1);
   DioSetPin(pADI_GPIO0,PIN0);
   DioOenPin(pADI_GPIO0,PIN1,1);
   DioSetPin(pADI_GPIO0,PIN1);
//   DioPwrCfgPin(pADI_GPIO0,PIN0,GPIO_PWR_1VX);
//   DioPwrCfgPin(pADI_GPIO0,PIN0,GPIO_PWR_3V3);
//   DioPwrCfgPin(pADI_GPIO0,PIN1,GPIO_PWR_3V3);
//   DioPwrCfgPin(pADI_GPIO0,PIN0,GPIO_PWR_1VX);

}

int main (void)
{
    WdtGo(false);
   ClkSetup(&gClkSetup);
    SystemInit();
   
   //pADI_CACHE->KEY = 0xF123F456;
   //pADI_CACHE->SETUP &= ~BITM_CC_SETUP_CCEN;
   //pADI_CACHE->KEY = 0;

    INIT();
    SafetyWait();
    
    testPwr();
    
    DioOenPin(LED_PORT, LED_PIN, 1);
    DioSetPin(LED_PORT, LED_PIN);
    
    LED_ON();
    delay(500000);
    LED_OFF();
    delay(500000);
    LED_ON();
    delay(500000);
    LED_OFF();
    delay(500000);



    while(1)
    {
        for(uint32_t i=0;i<10;i++)
            delay(500000);
        LED_TOGGLE();
        //WdtRefresh();
    }

}

void delay(uint32_t t)
{
   uint32_t i;
   for(i=0;i<t;i++);
}

void WDog_Tmr_Int_Handler()
{
    DEBUG_MESSAGE("Wdt interrupt");
}




