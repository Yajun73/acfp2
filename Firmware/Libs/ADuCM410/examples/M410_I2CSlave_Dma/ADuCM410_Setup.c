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

#include "ClkLib.h"
#include "I2cLib.h"
#include "DmaLib.h"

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
   .pclk1Div = ENUM_CLOCK_CLKCON1_CDPCLK1_DIV1, 
    
   .clockOff = 0x00000000,  //all clock on

   //---------Interrupt------------
   .pllIntEn = 0,    //0 - disalbe interrrupt related to PLL

   //-------TEST CLOCK -------
   .clkOutput = ENUM_CLOCK_CLKCON0_CLKOUT_B1_PCLK,
};

/*I2C slave setup*/
I2CS_SETUP_t gI2C0SSetup = 
{
   .slaveEn = 1,
   .earlyTxReq = 1, //transmit request generated just after positive edge of SCL pulse for the direction bit
   .rxDmaEn = 1,
   .txDmaEn = 0,
   .idFifoEn = 0,  //each slave device ID has seperate transmit FIFO
   .slaveID[0] = 0xA0,
   .slaveID[1] = 0x55,
   .slaveID[2] = 0x66,
   .slaveID[3] = 0x77,
   .address10BitEn = 0,   //7 bit address
   .slaveID10bit = 0,
//------------ Interrupt setup ----
   .stopIntEn = 0, //stop interrupt enabled
   .rxIntEn = 0,   // slave receive request interrupt 
   .txIntEn = 1,   //slave transmit request interrupt enable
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

DMA_SETUP_t gDmaSetup =
{             
   .chanEn = I2C0SRX_B,   //enable i2c0 rx DMA channel
   .chanMask = 0, //no mask
   .useAlt = 0,   //use primary structure
   .priority = 0, //use defualt priority based on channel number
   .byteSwap = 0, //no byte swap
   .srcAddrDec = 0,  //no decreament
   .dstAddrDec = 0,  //no decreament
                //pointer to DMA channel description
   .pDmaChxDesc = NULL, //if NULL, it will be initialized in setup function
};

