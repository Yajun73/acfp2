/*!
 *****************************************************************************
 * @file: main.c
 * @brief: main file to demonstrate I2C master basic operation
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
#include "I2cLib.h"
#include "ClkLib.h"
#include "DmaLib.h"

#define TX_DATA_LEN 8
#define SLAVE_RX_BUFFER_LEN 100
#define I2C_RX_DMA_NUM  10  //byte number to be transfered from Rx to SRAM 
#if I2C_RX_DMA_NUM >  SLAVE_RX_BUFFER_LEN
    #error "RxData Buffer is too small"
#endif 

//Variables declaration
extern uint8_t RxData[SLAVE_RX_BUFFER_LEN];
extern uint8_t TxData[TX_DATA_LEN];
extern volatile uint32_t TransmittedCnt;
extern volatile uint32_t TxDone;
extern volatile uint32_t i2cRxDmaDone;

// Function Definitions
void SafetyWait(void);
void delay(uint32_t t);
void I2c0SlaveTest(void);
void DmaInit(void);

//---------Slave Data-----------
uint8_t RxData[SLAVE_RX_BUFFER_LEN];
uint8_t TxData[TX_DATA_LEN] = {'A','D','u','C','M','4','1','0'};
volatile uint32_t TransmittedCnt = 0;
volatile uint32_t TxDone = 0;
volatile uint32_t i2cRxDmaDone = 0;

void I2c0SlaveTest()
{
   //I2C GPIO setup
   DioCfgPin(pADI_GPIO0,PIN4,P0_4_I2C0_SCL);
   DioCfgPin(pADI_GPIO0,PIN5,P0_5_I2C0_SDA);
   DioDsPin(pADI_GPIO0,PIN4,3);
   DioDsPin(pADI_GPIO0,PIN5,3);
   
   I2cSlaveSetup(pADI_I2C0,&gI2C0SSetup);
   //setup I2C SCL frequency
   //Uclk=160MHz, 160/(180+220) = 400KHz
   I2cBaud(pADI_I2C0,0,180,220);
   NVIC_EnableIRQ(I2C0S_IRQn);
   I2cTx(pADI_I2C0,SLAVE,TxData[TransmittedCnt++]);
   I2cTx(pADI_I2C0,SLAVE,TxData[TransmittedCnt++]);
}

void DmaInit()
{
   //DMA setup for SPI 
   DmaSetup(&gDmaSetup);
   //SPI DMA only support 16bit per transfer
   gDmaSetup.pDmaChxDesc[I2C0SRX_C].ctrlCfg.Bits.dst_inc = 0;   
   gDmaSetup.pDmaChxDesc[I2C0SRX_C].ctrlCfg.Bits.src_inc = 3;   
   gDmaSetup.pDmaChxDesc[I2C0SRX_C].ctrlCfg.Bits.src_size = SIZE_BYTE; 
   gDmaSetup.pDmaChxDesc[I2C0SRX_C].srcEndPtr = (uint32_t)(&pADI_I2C0->SRX);
   gDmaSetup.pDmaChxDesc[I2C0SRX_C].destEndPtr = ((uint32_t)RxData + I2C_RX_DMA_NUM -1);  //end address
   gDmaSetup.pDmaChxDesc[I2C0SRX_C].ctrlCfg.Bits.r_power = 0; //1 byte 
   gDmaSetup.pDmaChxDesc[I2C0SRX_C].ctrlCfg.Bits.n_minus_1 = I2C_RX_DMA_NUM - 1; 
   gDmaSetup.pDmaChxDesc[I2C0SRX_C].ctrlCfg.Bits.cycle_ctrl = DMA_BASIC;
   
   NVIC_EnableIRQ(DMA_I2C0S_RX_IRQn);
}

int main (void)
{
   TransmittedCnt = 0;
   TxDone = 0;
   WdtGo(false);
   
   ClkSetup(&gClkSetup);
   
    SystemInit();
   INIT();
   SafetyWait();
   
   DEBUG_MESSAGE("I2C slave running");
   
   DmaInit();
   I2c0SlaveTest();

   while(i2cRxDmaDone==0);  //wait for DMA done
   i2cRxDmaDone = 0;

   DEBUG_MESSAGE("Received Rx data:");
   for(uint32_t i=0;i<I2C_RX_DMA_NUM;i++)
   {
       DEBUG_MESSAGE("0x%x",RxData[i]);
   }



    while(1)
    {

    }

}

void delay(uint32_t t)
{
   uint32_t i;
   for(i=0;i<t;i++);
}

void DMA_I2C0_SRX_Int_Handler()
{
    i2cRxDmaDone =1;
}

//I2C slave interrupt
void I2C0_Slave_Int_Handler()
{
    uint32_t ssta;
    ssta = pADI_I2C0->SSTAT;
    //fifoSta = pADI_I2C0->IDFSTA;
    if(ssta&BITM_I2C_SSTAT_SRXREQ)
    {
        //handled by DMA
    }
    if(ssta&BITM_I2C_SSTAT_STXREQ)  
    {
       I2cTx(pADI_I2C0,SLAVE,TxData[TransmittedCnt]);  //send data
       if(TransmittedCnt < TX_DATA_LEN)
       {
          TransmittedCnt++;
       }
       if(TransmittedCnt >= TX_DATA_LEN)
       {
         TransmittedCnt = 0;
       }
    }
}






