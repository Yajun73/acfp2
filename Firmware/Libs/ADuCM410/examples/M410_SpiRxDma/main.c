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
#include "ClkLib.h"
#include "GptLib.h"
#include "DacLib.h"
#include "DmaLib.h"
#include "SpiLib.h"
#include "SPI_port.h"


extern volatile uint32_t DmaDone;

#define SPI_RX_BUFFER_LEN 1000
extern uint16_t SpiRxBuf[SPI_RX_BUFFER_LEN];

void SpiInit(void);
void delay(uint32_t t);
void DmaInit(void);

#define SPI_DMA_RX_GO(pSPI) pSPI->DMA |= BITM_SPI_DMA_RXEN

volatile uint32_t DmaDone = 0;
uint16_t SpiRxBuf[SPI_RX_BUFFER_LEN];

int main (void)
{
   uint32_t status;
   DmaDone = 0;
   WdtGo(false);
   
   ClkSetup(&gClkSetup);
   
    SystemInit();
   
   INIT();
   SafetyWait();
   
   //init buffer
   for(uint32_t i=0;i<SPI_RX_BUFFER_LEN;i++)
   {
      SpiRxBuf[i] = 0;
   }
   SpiInit();
   DmaInit();
   
   pSPI_INST->DMA = 1;
   
   SPI_DMA_RX_GO(pSPI_INST);
   status = pSPI_INST->RX;       //dummy read to trigger read
   
   while(DmaDone==0);
   DmaDone = 0; 
   
   status  =1;
   for(uint32_t i=0;i<SPI_RX_BUFFER_LEN;i++)
   {
     if (SpiRxBuf[i] != i)
     {
       status = 0;
       DEBUG_MESSAGE("TEST FAILED: expect %d, received %d",i,SpiRxBuf[i]);
     }
   }
   if(status)
   {
    DEBUG_MESSAGE("TEST PASS");
   }
   
   while(1)
   {
      delay(10000);
      //WdtRefresh();
   }

}

void SpiInit()
{
   DioCfgPin(SPI_PORT,SPI_PIN_SCLK,SPI_PIN_SCLK_PINFUNC);
   DioCfgPin(SPI_PORT,SPI_PIN_MISO,SPI_PIN_MISO_PINFUNC);
   DioCfgPin(SPI_PORT,SPI_PIN_MOSI,SPI_PIN_MOSI_PINFUNC);
   DioCfgPin(SPI_PORT,SPI_PIN_CS,SPI_PIN_CS_PINFUNC);
   DioDsPin(SPI_PORT,SPI_PIN_SCLK,3);
   DioDsPin(SPI_PORT,SPI_PIN_MISO,3);
   DioDsPin(SPI_PORT,SPI_PIN_MOSI,3);
   DioDsPin(SPI_PORT,SPI_PIN_CS,3);
   
   SpiSetup(pSPI_INST,&gSpi0Setup);
   
   //only used in master mode
   SpiBaud(pSPI_INST,1);   
   pSPI_INST->CNT = SPI_RX_BUFFER_LEN*2; 
   
}

void delay(uint32_t t)
{
   uint32_t i;
   for(i=0;i<t;i++);
}

void DmaInit()
{
   //DMA setup for SPI 
   DmaSetup(&gDmaSetup);
   //SPI DMA only support 16bit per transfer
   gDmaSetup.pDmaChxDesc[DMA_SPI_RX_CHANNEL].ctrlCfg.Bits.dst_inc = ENUM_DMA_INC_HWORD;   //no increment
   gDmaSetup.pDmaChxDesc[DMA_SPI_RX_CHANNEL].ctrlCfg.Bits.src_inc = ENUM_DMA_INC_NO;   //half word
   gDmaSetup.pDmaChxDesc[DMA_SPI_RX_CHANNEL].ctrlCfg.Bits.src_size = SIZE_HWORD;  //half word
   gDmaSetup.pDmaChxDesc[DMA_SPI_RX_CHANNEL].srcEndPtr = (uint32_t)(&pSPI_INST->RX);
   gDmaSetup.pDmaChxDesc[DMA_SPI_RX_CHANNEL].destEndPtr = (uint32_t)(SpiRxBuf + SPI_RX_BUFFER_LEN - 1);
   gDmaSetup.pDmaChxDesc[DMA_SPI_RX_CHANNEL].ctrlCfg.Bits.r_power = 0;  
   gDmaSetup.pDmaChxDesc[DMA_SPI_RX_CHANNEL].ctrlCfg.Bits.n_minus_1 = SPI_RX_BUFFER_LEN-1; //8 bytes in total
   gDmaSetup.pDmaChxDesc[DMA_SPI_RX_CHANNEL].ctrlCfg.Bits.cycle_ctrl = 1;
   
   NVIC_EnableIRQ(DMA_SPI_RX_IRQn);
}

void DMA_SPI_RX_INT_HANDLER()
{
   DmaDone = 1;
}









