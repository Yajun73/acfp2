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

int main (void)
{
    float a,b;
    float fPlus,fMinus,fMul,fDiv;
    WdtGo(false);
    ClkSetup(&gClkSetup);

    SystemInit();
    INIT();
    SafetyWait();
    
    LED_ON();
  
    a = 1.0f;
    b = 0.3f;
    fPlus = (float)(a + b);
    fMinus = (float)(a - b);   
    fMul = (float)(a * b);   
    fDiv = (float)(a / b);
    
    DEBUG_MESSAGE("1 + 0.3 = %f",(double)fPlus);	//DEBUG_MESSAGE use double as input
    DEBUG_MESSAGE("1 - 0.3 = %f",(double)fMinus);
    DEBUG_MESSAGE("1 * 0.3 = %f",(double)fMul);
    DEBUG_MESSAGE("1 / 0.3 = %f",(double)fDiv);
    
    while(1)
    {

    }

}






