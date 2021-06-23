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

#define MASTER_RX_BUFFER_LEN 100
#define TX_DATA_LEN 8

//Variables decalaration
extern uint8_t MasterRxData[MASTER_RX_BUFFER_LEN];
extern volatile uint32_t RxCnt;
extern uint8_t TxData[TX_DATA_LEN];
extern volatile uint32_t TransmittedCnt;
extern volatile uint32_t TxDone;

// Function decalaration
void delay(uint32_t t);
void I2c0MasterTest(void);


uint8_t MasterRxData[MASTER_RX_BUFFER_LEN];
volatile uint32_t RxCnt = 0;
uint8_t TxData[TX_DATA_LEN] = {'A','D','u','C','M','4','1','0'};
volatile uint32_t TransmittedCnt = 0;
volatile uint32_t TxDone = 0;

void I2c0MasterTest()
{
   uint32_t slaveAddr = 0xA0;
   //I2C GPIO setup
    DioCfgPin(pADI_GPIO0,PIN4,P0_4_I2C0_SCL);
    DioCfgPin(pADI_GPIO0,PIN5,P0_5_I2C0_SDA);
   
    I2cMasterSetup(pADI_I2C0,&gI2C0MSetup);
    //setup I2C SCL frequency
    //Uclk=160MHz, 160/1/(180+220) = 400KHz
    I2cBaud(pADI_I2C0,4,180,220);
    NVIC_EnableIRQ(I2C0M_IRQn);
//    I2cTx(pADI_I2C0,MASTER, TxData[TransmittedCnt++]);
//    I2cTx(pADI_I2C0,MASTER, TxData[TransmittedCnt++]); //I2C has 2 byte FIFO for Tx
//    I2cMWrCfg(pADI_I2C0,0xA0);  //write slave address will triggle transmission
//    
//    while(TxDone!=1);   //waiting for transsmion
    
    I2cMRdCfg(pADI_I2C0,slaveAddr,8,0);   //read 8 bytes from slave
}
  
int main (void)
{
    TransmittedCnt = 0;
    TxDone = 0;
    RxCnt = 0;
    WdtGo(false);

    ClkSetup(&gClkSetup);

    SystemInit();
    INIT();
    SafetyWait();

    I2c0MasterTest();

    delay(3000); 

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
void I2C0_Master_Int_Handler()
{
    uint32_t Msta;
    Msta = pADI_I2C0->MSTAT;
    if(Msta&BITM_I2C_MSTAT_MTXREQ)
    {
       if(TransmittedCnt>=TX_DATA_LEN)
       {
           TransmittedCnt = 0;
           TxDone = 1;
           pADI_I2C0->MCTL &= ~BITM_I2C_MCTL_IENMTX;  //don't have further data to send
       }
       if(!TxDone)
       {
           I2cTx(pADI_I2C0,MASTER, TxData[TransmittedCnt++]);
       }  
    }
    if(Msta&BITM_I2C_MSTAT_MRXREQ)  //Rx irq
    {
      MasterRxData[RxCnt++] = (uint8_t)I2cRx(pADI_I2C0,MASTER);
    }

}







