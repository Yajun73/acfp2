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

#include "I2cLib.h"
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


I2CM_SETUP_t gI2C0MSetup = 
{
   //Master configuration
   .MasterEn = 1,  //Master enable 
   .competeEn = 1, //compete for ownership 
   .loopBackEn = 0, // loopback disabled
   .rxDmaEn = 0,  //no DMA
   .txDmaEn = 0,  //no DMA
   .autoStretchTime = 0,   //disable master auto stretch
   //-----------------high speed mode -------------
   .sclDelay = 0,
   .sdaDelay = 0,
// -----------Interrupt------------
   .rxIntEn = 1, //receive interrupt enable
   .txIntEn = 1,   //transmit interrupt enable
   .ArbitrLostIntEn = 0,
   .NACKIntEn = 0,
   .StopIntEn = 0,
// ----------- misc------------
   .thdDat = 50,
   .glitchFilter = 2,  //glitch width smaller than 2*UCLK will be ignored
   .txFifoUpdate = UPDATE_TXFIFO_STATUS_AT_BYTESTART,
};


