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

#include "GptLib.h"
#include "ClkLib.h"
#include "DacLib.h"
#include "DmaLib.h"
#include "AdcLib.h"
#include "SpiLib.h"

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

DMA_SETUP_t gDmaSetup =
{             
   .chanEn = TIMERPLA0_B|ADC_B,   //enable timer trigger and ADC
   .chanMask = 0, //no mask
   .useAlt = 0,   //use primary structure
   .priority = 0, //use defualt priority based on channel number
   .byteSwap = 0, //no byte swap
   .srcAddrDec = 0,  //no decreament
   .dstAddrDec = 0,  //no decreament
                //pointer to DMA channel description
   .pDmaChxDesc = NULL, //if NULL, it will be initialized in setup function
};

GPT_SETUP_t gGpt0Setup = 
{
   .clockSource = ENUM_TMR_CON_CLK_HCLK,
   .prescaler=ENUM_TMR_CON_PRE_DIV16,
   .countUp = 0,  //counting down
   .periodicMode = 1,
   .loadValue = 1250,   //160M/16/1250 = 8000Hz
   .reload = 1,

   //Event/Capture configuration -----
   .eventSource = 0,
   .eventEn = 0,
};

GPT_SETUP_t gGpt2Setup = 
{
   .clockSource = ENUM_TMR_CON_CLK_HCLK,
   .prescaler=ENUM_TMR_CON_PRE_DIV16,
   .countUp = 0,  //counting down
   .periodicMode = 1,
   .loadValue = 1250,
   .reload = 1,

   //Event/Capture configuration -----
   .eventSource = 0,
   .eventEn = 0,
};

ADC_SETUP_t gAdcSetup = 
{
   .adcPwrDown = 0,  //power up ADC
   .dmaEnForNonSeq = 1, //DMA for non-sequence mode
   .dmaEnForSeq = 0, //no DMA for sequnce mode  
   .pinMode = ENUM_ADC_ADCCON_PINMOD_PIN_EDGE,  
   .timerTrigConv = 1,  //ADC conversion triggered by timer event 
   .osr = ENUM_ADC_ADCCON_OSR_OSR_NS1, //no oversample
   .cnvFreqHighDiv = 160,   //conversion frequency = ADC clock(16M)/16 = 1MHz
   .cnvFreqLowDiv = 1600,     //conversion frequency = ADC clock(16M/160 = 100KHz
   .bypassPChanPreBuf = 0, //P channel precharge buffer
   .bypassNChanPreBuf = 0, //N channel precharge buffer
//------------ sequnce ---------
   .seqInterval = 255,  //run sequence once
   .seqEn = 0,       //enable sequence
//---------- Interrupt setup -------
   .CnvIntEn = 0, //disable ADC conversion interrupt
   .seqIntEn = 0, //disable sequence interrupt
   .refBufPwrDown = 0,  //reference buffer power up
};



SPI_SETUP_t gSpi0Setup = 
{
   .spiEn = 1,
   .masterEn = 1,
   .cpha = 1,   //clock pahse
   .cpol = 0,      //clock polarity 
   .wireOrEn = 0,//0 - SPI wire or mode disabled
   .lsbFirst = 0,   //0 - MSB transfered first
   .txTrigTransfer = 1, //0 - initiate transfer when read Rx reigster.
   .rxOverwrite = 1,//1 - Rx resigter is overwriten by new serial byte received
   .fifoEmtpyTx = FIFOEMPTY_TX_0,   //1 - send '0' when no valid data in Tx FIFO
   .misoEn = 0,  //1 - enable miso drive in slave mode
   .continousTx = 1,   //1 - transfer continous until no valid data in Tx register.
   .loopback = 0, 
   .threePinMode = 0,  //0 - normal mode

   //----------- Interrupt -------------
   .txrxIrqByte = ENUM_SPI_IEN_IRQMODE_TX1RX1,//Interrupt Occurs After 4 Byte is Transfered or Received
   .csIntEn = 0,
   .txUnderflowIntEn = 0,
   .rxOverflowIntEn = 0,
   .readyIntEn = 0,
   .txDoneIntEn = 0,
   .frameEndIntEn = 0,
   .txFifoEmptyIntEn = 0,

   //------------- Dma -----------------
   .txDmaEn = 0,
   .rxDmaEn = 0,

   //-------------- Read command mode -----------
   .readCmdEn = 0, //0 - disable read command mode
   .txByte = 0,    //number of bytes to be transmitted before reading data
   .txRxOverlap = 0,
};


