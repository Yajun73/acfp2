/*!
 *****************************************************************************
 * @file:   ADuCM410_Setup.c
 * @brief:  setup for ADuCM410
 *-----------------------------------------------------------------------------
 *
Copyright (c) 2013-2018 Analog Devices, Inc. All Rights Reserved.

This software is proprietary to Analog Devices, Inc. and its licensors.
By using this software you agree to the terms of the associated
Analog Devices Software License Agreement.
 ******************************************************************************/

#include "AdcLib.h"
#include "ClkLib.h"

/*
   User can change following cofiguraion according to application
*/
CLK_SETUP_t gClkSetup = 
{
   //--------- configuration ---------
	.pllEn = 1,
   .rootClkMux = ENUM_CLOCK_CLKCON0_CLKMUX_SPLL,
   .analogClkMux = ENUM_CLOCK_CLKCON0_ANACLKMUX_HFOSC,
    

//-----------------Clock Divider -------------   
   .hclkDiv = ENUM_CLOCK_CLKCON1_CDHCLK_DIV1,
   .pclk0Div = ENUM_CLOCK_CLKCON1_CDPCLK0_DIV8,
   .pclk1Div = ENUM_CLOCK_CLKCON1_CDPCLK1_DIV8,
    
   .clockOff = 0x00000000,  //all clock on

   //---------Interrupt------------
   .pllIntEn = 0,    //0 - disalbe interrrupt related to PLL

   //-------TEST CLOCK -------
   .clkOutput = ENUM_CLOCK_CLKCON0_CLKOUT_B1_PCLK,
};

ADC_SETUP_t gAdcSetup = 
{
   .adcPwrDown = 0,  //power up ADC
   .dmaEnForNonSeq = 0, //no DMA for non-sequence mode
   .dmaEnForSeq = 0, //no DMA for sequnce mode
   .pinMode = ENUM_ADC_ADCCON_PINMOD_PIN_EDGE,  //edge trigger if ADC conversion triggered by GPIO
   .timerTrigConv = 0,  //ADC conversion not triggered by timer event 
   .osr = ENUM_ADC_ADCCON_OSR_OSR_NS1, //no oversample
   .cnvFreqHighDiv = 160,   //conversion frequency = ADC clock/16
   .cnvFreqLowDiv = 1600,     //conversion frequency = ADC clock/160
   .bypassPChanPreBuf = 0, //bypass P channel precharge buffer
   .bypassNChanPreBuf = 0, //bypass N channel precharge buffer
//------------ sequnce ---------
   .seqInterval = 255,  //run sequence once
   .seqEn = 1,       //disable sequence
//---------- Interrupt setup -------
   .CnvIntEn = 0, //Enable ADC conversion interrupt
   .seqIntEn = 1, //Enable sequence interrupt
   .refBufPwrDown = 0,  //reference buffer power up
};


