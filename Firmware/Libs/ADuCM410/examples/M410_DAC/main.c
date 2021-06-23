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
#include "DacLib.h"
#include "common.h"
#include "DioLib.h"
#include "ClkLib.h"

#define TEST_OUT ((float)1.2)
typedef enum _DAC_Channel
{
    E_DAC0 = 0,
    E_DAC1,
    E_DAC2,
    E_DAC3,
    E_DAC4,
    E_DAC5,
    E_DAC6,
    E_DAC7,
    E_DAC8,
    E_DAC9,
    E_DAC10,
    E_DAC11,
    E_DAC_MAX,
}DAC_Channel;
	
//Variables declaration
extern uint32_t g_DacSyncState;

//function prototype
void delay(uint32_t t);
void DACTestInit(void);
uint32_t DACRegisterCalc(float Vout, uint32_t uiFullScale);


uint32_t g_DacSyncState; // 12-bit mask for recording each DAC channel sync state.


uint32_t DACRegisterCalc(float Vout, uint32_t uiFullScale)
{
    uint32_t maxData = 0xFFF; 
    float fulScale = (float)((uiFullScale == ENUM_DAC_DACCON_N__FSLVL_OUT2P5) ? (2.5) : (3.3));

    if(Vout > fulScale)
    {
        DEBUG_MESSAGE("Out of range");
        return maxData;
    }

    return (uint32_t)(Vout * maxData / (fulScale));
}

void DACTestInit(void)
{
	 uint32_t dacCode;
	 DioCfgPin(pADI_GPIO4,PIN0,1);
	 DioCfgPin(pADI_GPIO4,PIN1,1);
	 DioCfgPin(pADI_GPIO4,PIN2,1);
	 DioCfgPin(pADI_GPIO4,PIN4,1);
	 DioCfgPin(pADI_GPIO5,PIN0,2);
	 DioCfgPin(pADI_GPIO5,PIN1,2);
	 DioCfgPin(pADI_GPIO5,PIN2,2);
	 DioCfgPin(pADI_GPIO5,PIN3,2);

   DACSetup(&gDACSetup); 

	 dacCode = DACRegisterCalc(2.0,ENUM_DAC_DACCON_N__FSLVL_OUT2P5);	//ouput 2V at DAC2
   DacWr(pADI_DAC2,dacCode);
}

int main (void)
{   
    g_DacSyncState = 0;    
    WdtGo(false);

    ClkSetup(&gClkSetup);
    SystemInit();
    INIT();
    SafetyWait();

    DACTestInit();    

    // delay for a while
    delay(400);

    
    while(1)
    {

    }

}

void delay(uint32_t t)
{
	uint32_t i;
	for(i=0; i<t; i++);
}

