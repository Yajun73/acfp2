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
#include "AdcLib.h"
#include "ClkLib.h"


// Function Definitions
void SafetyWait(void);
void delay(uint32_t t);

extern uint32_t conversionDone;
extern volatile uint32_t dataCnt;
extern volatile uint32_t data;
extern volatile uint32_t sta;
volatile  uint32_t dataCnt;
volatile  uint32_t data;
volatile  uint32_t sta;
uint32_t conversionDone;

#ifdef REDIRECT_OUTPUT_TO_UART
   #define ADC_DATA_LENGTH 8
#else
   #define ADC_DATA_LENGTH 4
#endif
extern uint32_t AdcData[ADC_DATA_LENGTH];
uint32_t AdcData[ADC_DATA_LENGTH];

void AdcPollingTest(void);
void AdcIntTest(void);


int main (void)
{
    WdtGo(false);

    ClkSetup(&gClkSetup);

    SystemInit();
    INIT();
   
    SafetyWait();
    
    DEBUG_MESSAGE("ADC polling test");
    AdcPollingTest();

    DEBUG_MESSAGE("ADC interrupt test");
    AdcIntTest();


    while(1)
    {
        delay(10000);
        //WdtRefresh();
    }

}

void AdcPollingTest(void)
{
    uint32_t intsta;
    
    NVIC_DisableIRQ(ADC_IRQn);//enable interrupt
    gAdcSetup.CnvIntEn = 1;     //to polling IRQSTAT, ADC INT need to be enabled.
    AdcSetup(&gAdcSetup);
    AdcPinInt(CHAN_AVDD_DIV2);//select ADC channel
    AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);//ADC continous conversion
	  
    DEBUG_MESSAGE("ADC raw data, voltage(mV)");
    for(uint32_t i=0;i<ADC_DATA_LENGTH;i++)
    {
        do{
            intsta = pADI_ADC->ADCIRQSTAT;
        }while((intsta & BITM_ADC_ADCIRQSTAT_CNVIRQSTAT)==0);
		AdcData[i] = REG_ADC_AVDD_DIV2_DAT21;
    }
    AdcGo(ENUM_ADC_ADCCON_CONVTYPE_IDLE);   //stop conversion

    for(uint32_t i=0;i<ADC_DATA_LENGTH;i++)
    {
		AdcData[i] = AdcData[i]>>BITP_ADC_ADCDAT_N__DAT;
        DEBUG_MESSAGE("%d,%f",AdcData[i],AdcData[i]/65536.0*2500);
    }


}

void AdcIntTest()
{
	conversionDone = 0;
	dataCnt = 0;
    
    gAdcSetup.CnvIntEn = 1;
    AdcSetup(&gAdcSetup);
    //AdcPinInt(CHAN_AVDD_DIV2);//select ADC channel
    AdcPinSingleExt(SING_END_CHAN_AIN1_REFN);
    NVIC_EnableIRQ(ADC_IRQn);//enable interrupt
    AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);//ADC continous conversion

    while(conversionDone==0);   //wait for conversion finish
	  
    DEBUG_MESSAGE("ADC raw data, voltage(mV)");
    for(uint32_t i=0;i<ADC_DATA_LENGTH;i++)
    {
		AdcData[i] = AdcData[i]>>BITP_ADC_ADCDAT_N__DAT;
			 //DEBUG_MESSAGE("%d",AdcData[i]);
        DEBUG_MESSAGE("%d,%f",AdcData[i],AdcData[i]/65536.0*2500);
    }
}


void delay(uint32_t t)
{
   uint32_t i;
   for(i=0;i<t;i++);
}

//interrupt handler

void ADC_Int_Handler(void)
{
	sta = pADI_ADC->ADCIRQSTAT;	//must read to clear status
    if(sta&BITM_ADC_ADCIRQSTAT_CNVIRQSTAT)	//conversion triggered interrupt
    {
       //data = REG_ADC_AVDD_DIV2_DAT21;	//interrupt is only cleared by reading data register
       data = REG_ADC_REF_AIN1_DAT1;
       	if(!conversionDone)
       	{
            AdcData[dataCnt] = data;
            dataCnt++;
       	}
			if(dataCnt>=ADC_DATA_LENGTH)
        	{
            conversionDone = 1;
            dataCnt = 0;
            AdcGo(ENUM_ADC_ADCCON_CONVTYPE_IDLE);   //stop conversion
        	}
		
    }
    
	
	 DEBUG_PIN0_TOGGLE();
}






