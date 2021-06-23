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
#include "IntLib.h"
#include "PwrLib.h"

extern volatile uint32_t XIRQ2ButtonPressed;

// Function Definitions
void delay(uint32_t t);

volatile uint32_t XIRQ2ButtonPressed = 0;

int main (void)
{
    WdtGo(false);
    
    ClkSetup(&gClkSetup);

    SystemInit();
    INIT();
    SafetyWait();
    
    delay(500000);
    
    //ExInt2 setup
    DioCfgPin(pADI_GPIO2,PIN1,P2_1_GPIO_IRQ2);
    DioIenPin(pADI_GPIO2,PIN1,1);   //enable input
    ExIntSetup(&gExIntSetup);
    NVIC_EnableIRQ(EINT2_IRQn);
    

    while(1)
    {
        
        if(XIRQ2ButtonPressed)   
        {
           XIRQ2ButtonPressed = 0;
           delay(1000);
           if((pADI_GPIO2->IN & 0x0002)==0) //confrim P2.1/irq2 button been pressed
           {
               LED_TOGGLE();
           }
        }
    }

}

void delay(uint32_t t)
{
   uint32_t i;
   for(i=0;i<t;i++);
}

void Ext_Int2_Handler()
{
   XIRQ2ButtonPressed = 1;
   EiClr(EXTINT2);   //clear interrupt
}






