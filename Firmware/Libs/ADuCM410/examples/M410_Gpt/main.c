/*!
 *****************************************************************************
 * @file: main.c
 * @brief: main file of General purpose timer example project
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
#include "GptLib.h"
#include "DioLib.h"
#include "ClkLib.h"


void delay(uint32_t t);
void timer0Test(void);
void timer1Test(void);
void timer2Test(void);

int main (void)
{
    WdtGo(false);

    ClkSetup(&gClkSetup);

    SystemInit();
    INIT();
    SafetyWait();
   
    
    timer0Test();
    timer1Test();
    timer2Test();
    

    while(1)   
    {

       

    }
  
}

void delay(uint32_t t)
{
   uint32_t i;
   for(i=0;i<t;i++);
}

void timer0Test()
{
   GptSetup(pADI_GPT0,&gGpt0Setup);
   NVIC_EnableIRQ(GPT0_IRQn);
   GptGo(pADI_GPT0);
}

void timer1Test()
{
   GptSetup(pADI_GPT1,&gGpt1Setup);
   NVIC_EnableIRQ(GPT1_IRQn);
   GptGo(pADI_GPT1);
}

void timer2Test()
{
   GptSetup(pADI_GPT2,&gGpt2Setup);
   NVIC_EnableIRQ(GPT2_IRQn);
   GptGo(pADI_GPT2);
}


void GP_Tmr0_Int_Handler()
{
   GptClrInt(pADI_GPT0,BITM_TMR_CLRI_TMOUT);
   DEBUG_PIN0_TOGGLE();
}

void GP_Tmr1_Int_Handler()
{
   GptClrInt(pADI_GPT1,BITM_TMR_CLRI_TMOUT);
   DEBUG_PIN1_TOGGLE();
   
}

void GP_Tmr2_Int_Handler()
{
   GptClrInt(pADI_GPT2,BITM_TMR_CLRI_TMOUT);
   //DEBUG_PIN0_TOGGLE();
   
}





