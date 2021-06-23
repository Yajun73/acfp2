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
#include "UrtLib.h"

//Variables decalaration


  
// Function Decalaration
void delay(uint32_t t);

int main (void)
{
    WdtGo(false);
    
    delay(50000);
    
    DioCfgPin(pADI_GPIO2,PIN2,P2_2_CLKOUT);	//gpio MUX for clock out

    ClkSetup(&gClkSetup);
    SystemInit();
    
    ClkMuxCfg(ENUM_CLOCK_CLKCON0_CLKMUX_SPLL);
    
    __ASM("NOP");

    INIT();
    SafetyWait();

    UrtTx(pADI_UART1,0x55);
    //DEBUG_MESSAGE("%d",0x55);

    //output clock to PIN

	
	    

    while(1)
    {
       
    }

}

void delay(uint32_t t)
{
   uint32_t i;
   for(i=0;i<t;i++);
}



