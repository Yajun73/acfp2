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

#include "MdLib.h"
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
   .analogRootClkMux = ENUM_CLOCK_CLKCON0_ANAROOTCLKMUX_OSC16,

//-----------------Clock Divider -------------   
   .hclkDiv = ENUM_CLOCK_CLKCON1_CDHCLK_DIV1,
   .pclk0Div = ENUM_CLOCK_CLKCON1_CDPCLK0_DIV8,
   .pclk1Div = ENUM_CLOCK_CLKCON1_CDPCLK1_DIV8,
   .analogDiv = ENUM_CLOCK_CLKCON1_CDADCCLK_DIV1,
   .clockOff = 0x00000000,  //all clock on

   //---------Interrupt------------
   .pllIntEn = 0,    //0 - disalbe interrrupt related to PLL

   //-------TEST CLOCK -------
   .clkOutput = ENUM_CLOCK_CLKCON0_CLKOUT_B1_PCLK,
};

MDIO_SETUP_t gMdioSetup = 
{
   .mdEn = 1,                                        //MDIO Enable
   .mdDrive = ENUM_MDIO_MDCON_MD_DRV_MD_DRV_PP,        //Enable Open-drain or Push-pull of MDIO Drive
   .mdPhyWidth = ENUM_MDIO_MDCON_MD_PHM_EN_5BIT,    // PHY Address Bit Width = 5bits
   .mdDevAddr = 0x01,                               //device address. Normally 01. 
   .mdPhySel = 0x1F,          //Selects Expected PHYADR Bits. All the 5 bits PHYADR according to correspond software provided
   .mdSwAddr = 0x05,           //Software Provided PHYADR. 
   .mdPaddrPe= 0x1F,       //PADDR[4:0] PE Control.default 
   
//-----------Interrupt ------------     
   .mdPhyNonMatchIen = 0,  //Interrupt Enable for MD_PHYN. Disabled
   .mdPhyMatchIen = 0,     //Interrupt Enable for MD_PHYM. Disabled
   .mdDevNonMatchIen = 0,  //Interrupt Enable for MD_DEVN. Disabled
   .mdDevMatchIen = 0,         //Interrupt Enable for MD_DEVM. Disabled
   .mdReadIen = 1,              //Interrupt Enable for MD_RDF.
   .mdIncReadIen= 1,        //Interrupt Enable for MD_INCF.
   .mdAddressIen = 1,            //Interrupt Enable for MD_ADRF.
   .mdWriteIen = 1,              //Interrupt Enable for MD_WRF.
   
};

