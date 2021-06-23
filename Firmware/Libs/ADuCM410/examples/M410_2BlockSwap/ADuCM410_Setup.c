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
#include "I2cLib.h"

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
   .pclk0Div = ENUM_CLOCK_CLKCON1_CDPCLK0_DIV1,
   .pclk1Div = ENUM_CLOCK_CLKCON1_CDPCLK1_DIV1,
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


/*I2C slave setup*/
I2CS_SETUP_t gI2C0SSetup = 
{
   .slaveEn = 1,
   .earlyTxReq = 1, //transmit request generated just after positive edge of SCL pulse for the direction bit
   .rxDmaEn = 0,
   .txDmaEn = 0,
   .idFifoEn = 0,  //each slave device ID has seperate transmit FIFO
   .slaveID[0] = 0xA0,
   .slaveID[1] = 0xA1,
   .slaveID[2] = 0xA2,
   .slaveID[3] = 0xA3,
   .address10BitEn = 0,   //7 bit address
   .slaveID10bit = 0,
//------------ Interrupt setup ----
   .stopIntEn = 0, //stop interrupt enabled
   .rxIntEn = 0,   // slave receive request interrupt enable
   .txIntEn = 0,   //slave transmit request interrupt enable
   .reStartIntEn = 0,
   .stretchIntEn = 0, 
//--------------------- Auto stretch time out --------
  .autoStretchTime = 8,
  //following 3 parameters define auto stretch time period
  //Tstretch = Tuclk*(preDiv*256+highTime+lowTime)*2^autoStretchTime
  //for instance, if uclk=160Mhz, preDiv=4,highTime=230,lowTime=246,autoStretchTime=5
  //then Tstretch = 300us
  .highTime = 198,
  .lowTime = 199,
  .preDiv = 1,
//------------high speed mode -------------
   .sclDelay = 0,
   .sdaDelay = 0,//no delay between SDAOUT and SDAOEN
//------------ General call -------
   .generalCallEn = 1,   //slave support general call
   .HwGeenralCallEn = 1,  //enable hardware general call
   .masterAddress = 0,  //7 bit master address in general call, only used when general call enabled,
//----------- misc -----
   .txFifoUpdate = UPDATE_TXFIFO_STATUS_AT_BYTESTART, //update Tx FIFO status at the start of tx byte transmission
   .thdDat = 0x10,   //hold time for SDA into device, counted from falling edge of SCL
   .glitchFilter = 2,
};


