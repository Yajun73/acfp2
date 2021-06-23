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

Description: Configures the ADC to mesaure Current sink/source from TIA
            Sends ADC Codes and current value to the UART
            UART Baud = 115200-8-N-1
 ******************************************************************************/

#include "ADuCM410.h"
#include "WdtLib.h"
#include "common.h"
#include "DioLib.h"
#include "AdcLib.h"
#include "DacLib.h"
#include "ClkLib.h"
#include "DacLib.h"

#ifdef REDIRECT_OUTPUT_TO_UART
   #define ADC_DATA_LENGTH 2
#else
   #define ADC_DATA_LENGTH 4
#endif

//Varaibles declaration
extern volatile uint32_t conversionDone;
extern volatile uint32_t dataCnt;
extern uint32_t AdcData[ADC_DATA_LENGTH];
extern const uint32_t rtiaInOhm[];
extern uint32_t RTIA;
extern volatile     float volt;
extern volatile     float	current;



// Function declaration
void SafetyWait(void);
void delay(uint32_t t);
void AdcTIA_BiDir_Test(void);
void BiDirSetupTest(void);
void AdcTIA_BiDir_Test(void);

volatile uint32_t conversionDone = 0;
volatile uint32_t dataCnt = 0;
uint32_t AdcData[ADC_DATA_LENGTH];
uint32_t RTIA = 250;
volatile     float volt,current;

// This function configures the ADC to take 2x samples of the TIA channel 
// Converts ADC code to a voltage and calculates a current based on RTIA value.
// Can handle Bi-directional current flow.
// result is sent to the UART
void AdcTIA_BiDir_Test()
{
   int16_t iADCDAT_BiPol = 0;
   
    AdcSetup(&gAdcSetup);
    conversionDone = 0;
    AdcPinInt(CHAN_PGA0);//select internal ADC channel
    BiDirSetupTest();
    RTIA = 250;
  //  RTIA = 10000;
    NVIC_EnableIRQ(ADC_IRQn);//enable interrupt
    AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);//ADC continous conversion
    while(conversionDone==0);   //wait for conversion finish

    for(uint32_t i=0;i<ADC_DATA_LENGTH;i++)
    {
		if(AdcData[i]&BITM_ADC_ADCDAT_N__RDY)
		{
		    AdcData[i] = AdcData[i]>>BITP_ADC_ADCDAT_N__DAT;
          iADCDAT_BiPol = (int16_t)AdcData[i];
          if (AdcData[i] < 32768)                // if Sourcing current
          {
            volt = -(iADCDAT_BiPol/32768.0f*2500);
            current = (volt*1000)/RTIA;
          }
          else
          {
            iADCDAT_BiPol = (65535 - iADCDAT_BiPol) ;
            volt = iADCDAT_BiPol/32768.0f*2500;
            current = (volt*1000)/RTIA;
          }
                   
          DEBUG_MESSAGE("%d, %d,%f,%f",AdcData[i], iADCDAT_BiPol,(double)volt,(double)current);

		}
	 	else
		{
			DEBUG_MESSAGE("ERROR: interrupt without data ready");
		}

    } 
  
}

// Function to Configure TIA + AC PGA mode
void BiDirSetupTest(void)
{
  pADI_VDAC->DACDAT8 = 0x08000000;             // Set DAC8 to Mid-scale (1.25V)
  pADI_PGA->PGABIASCON = 0x3F;                 // Switch off all common mode buffer settings
  if (RTIA == 10000)                           // Check for 10K RTIA
     pADI_PGA->PGA0CON = 0x440E;               // TIA mode Enabled, AC Coupling mode to PGA enabled, RTIA = 10Kohms, Increase Isink, Disable Back-gate switch
  else
    pADI_PGA->PGA0CON = 0x400E;                // TIA mode Enabled, AC Coupling mode to PGA enabled, RTIA = 250ohms, Increase Isink
}

int main (void)
{
    conversionDone = 0;
    dataCnt = 0;
    WdtGo(false);

    ClkSetup(&gClkSetup);

    SystemInit();
    INIT();
    SafetyWait();
    
   
		PgaSetup(&gPgaSetup);
		DACSetup(&gDACSetup); 
      
    while(1)
    {
        delay(100000000);
        //WdtRefresh();
        AdcTIA_BiDir_Test();
    }
}

void delay(uint32_t t)
{
   uint32_t i;
   for(i=0;i<t;i++);
}

//interrupt handler
void ADC_Int_Handler()
{
 	uint32_t data,sta;
	sta = pADI_ADC->ADCIRQSTAT;	//must read to clear status
   if(sta&BITM_ADC_ADCIRQSTAT_CNVIRQSTAT)	//conversion triggered interrupt
   {
       data = REG_ADC_PGA0_DAT16;	//interrupt is only cleared by reading data register
     	if(!conversionDone)
       	{
            AdcData[dataCnt++] = data;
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






