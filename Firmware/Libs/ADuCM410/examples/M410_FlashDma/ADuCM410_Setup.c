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

#include "WdtLib.h"
#include "DmaLib.h"
#include "ClkLib.h"

CLK_SETUP_t gClkSetup = 
{
   //--------- configuration ---------
	.pllEn = 1,
   .rootClkMux = ENUM_CLOCK_CLKCON0_CLKMUX_SPLL,
   .analogClkMux = ENUM_CLOCK_CLKCON0_ANACLKMUX_HFOSC,
    

//-----------------Clock Divider -------------   
   .hclkDiv = ENUM_CLOCK_CLKCON1_CDHCLK_DIV1,
   .pclk0Div = ENUM_CLOCK_CLKCON1_CDPCLK0_DIV1,
   .pclk1Div = ENUM_CLOCK_CLKCON1_CDPCLK1_DIV1,
    
   .clockOff = 0x00000000,  //all clock on

   //---------Interrupt------------
   .pllIntEn = 0,    //0 - disalbe interrrupt related to PLL

   //-------TEST CLOCK -------
   .clkOutput = ENUM_CLOCK_CLKCON0_CLKOUT_B1_PCLK,
};

/*
   User can change following cofiguraion according to application
*/
DMA_SETUP_t gDmaSetup =
{             
   .chanEn = FLASH_B,   //enable flash DMA channel
   .chanMask = 0, //no mask
   .useAlt = 0,   //use primary structure
   .priority = 0, //use defualt priority based on channel number
   .byteSwap = 0, //no byte swap
   .srcAddrDec = 0,  //no decreament
   .dstAddrDec = 0,  //no decreament
                //pointer to DMA channel description
   .pDmaChxDesc = NULL, //if NULL, it will be initialized in setup function
};
