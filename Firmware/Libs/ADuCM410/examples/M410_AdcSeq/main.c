/*!
 *****************************************************************************
 * @file: M410_AdcSeq.c
 * @brief:  example to demonstrate usage of ADC sequence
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

#define ADC_DATA_LENGTH 50

//Variables decalaration
extern volatile uint32_t sequenceDone;
extern volatile uint32_t dmaDone;
extern volatile uint32_t dataCnt;
extern uint32_t AdcData[ADC_DATA_LENGTH];
extern uint32_t AdcSeqChx[];

// Function decalaration
void delay(uint32_t t);
void AdcSeqTest(void);
void AdcSeqDmaTest(void);

volatile uint32_t sequenceDone = 0;
volatile uint32_t dmaDone = 0;
volatile uint32_t dataCnt = 0;
uint32_t AdcData[ADC_DATA_LENGTH];

/*
    follwoing channel will be converted
*/
uint32_t AdcSeqChx[] =
{
    //SEQx_PositiveChan_NegtiveChan
    SEQ0_AIN0_AIN1,
    SEQ4_AIN4_AIN5,
    SEQ14_AIN14_AIN3,
    SEQ13_REFN_AIN13,
    SEQ16_PGA0,
    SEQ21_AVDD_DIV2,
    SEQ23_IOVDD1,
};

void AdcSeqTest()
{
    float volt;
    uint32_t chanCnt=sizeof(AdcSeqChx)/sizeof(uint32_t);
    uint32_t *pData0 =  (uint32_t *)((uint32_t)(&(pADI_ADC->ADCDAT0)));
    uint32_t data;
    AdcSetup(&gAdcSetup);
    AdcSeqChan(AdcSeqChx,chanCnt); //select ADC channel
    NVIC_EnableIRQ(SEQ_IRQn);//enable sequence interrupt
    AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);//ADC continous conversion
    while(sequenceDone==0);   //wait for conversion finish

    DEBUG_MESSAGE("ADC raw data, voltage(mV)");
    for(uint32_t i=0;i<chanCnt;i++)
    {
        data = *(pData0 + (AdcSeqChx[i]>>4)); //read ADC data;
        if(data&BITM_ADC_ADCDAT_N__RDY)
        {
            AdcData[i] = data>>BITP_ADC_ADCDAT_N__DAT;
        }
        else
        {
            DEBUG_MESSAGE("!Sequence finished, but data not ready");
        }
        if((AdcSeqChx[i]&0x000F)<2) //single-ended channel
        {
            volt = AdcData[i]/65536.0f*2500;
        }
        else   // differential channels, code represented by 2s implement
        {
            volt = ((int16_t)AdcData[i])/65536.0f*5000;
        }
        
        DEBUG_MESSAGE("%d,%f",AdcData[i],(double)volt);
    }
}


int main (void)
{
    sequenceDone = 0;
    dataCnt  =0;

    WdtGo(false);

    ClkSetup(&gClkSetup);

    SystemInit();
    INIT();
    SafetyWait();

    AdcSeqTest();

    while(1)
    {
        delay(10000);
        //WdtRefresh();
    }

}

void delay(uint32_t t)
{
   uint32_t i;
   for(i=0;i<t;i++);
}

//interrupt handler
void SEQ_Int_Handler()
{
    uint32_t sta;
    sta = pADI_ADC->ADCSEQS;
    if(!(sta&BITM_ADC_ADCSEQS_SEQSTAT))//sequnce idle
    {
        sequenceDone = 1;
    	AdcGo(ENUM_ADC_ADCCON_CONVTYPE_IDLE);//ADC continous conversion
    }
	 DEBUG_PIN0_TOGGLE();
}

//interrupt handler
void DMA_ADC_Int_Handler()
{
   
}






