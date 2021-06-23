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

#define SLAVE_RX_BUFFER_LEN 100
#define TX_DATA_LEN 8

//Variables declaration
extern uint8_t SlaveRxData0[SLAVE_RX_BUFFER_LEN];
extern volatile uint32_t SlaveRxCnt0;
extern uint32_t oldCnt;
extern uint8_t TxData[TX_DATA_LEN];
extern volatile uint32_t TransmittedCnt;
extern volatile uint32_t TxDone;

// Function Definitions
void SafetyWait(void);
void delay(uint32_t t);
void I2c0SlaveTest(void);

//---------Slave Data-----------
uint8_t SlaveRxData0[SLAVE_RX_BUFFER_LEN];
volatile uint32_t SlaveRxCnt0 = 0;
uint32_t oldCnt = 0;
uint8_t TxData[TX_DATA_LEN] = {'A','D','u','C','M','4','1','0'};
volatile uint32_t TransmittedCnt = 0;
volatile uint32_t TxDone = 0;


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

int main (void)
{
   uint8_t rxData;
   TransmittedCnt = 0;
   TxDone = 0;
   oldCnt = 0;
   WdtGo(false);
   
   ClkSetup(&gClkSetup);
   
    SystemInit();
   INIT();
   SafetyWait();
   
   DEBUG_MESSAGE("I2C slave running");
   
   I2c0SlaveTest();



    while(1)
    {
        if(SlaveRxCnt0 > oldCnt)
        {
          rxData = SlaveRxData0[oldCnt++];
          DEBUG_MESSAGE("0x%x, %c", rxData,rxData);
        }
    }

}

void delay(uint32_t t)
{
   uint32_t i;
   for(i=0;i<t;i++);
}

//I2C slave interrupt
void I2C0_Slave_Int_Handler()
{
    uint32_t ssta;
    ssta = pADI_I2C0->SSTAT;
    //fifoSta = pADI_I2C0->IDFSTA;
    if(ssta&BITM_I2C_SSTAT_SRXREQ)
    {
      SlaveRxData0[SlaveRxCnt0] = (uint8_t)I2cRx(pADI_I2C0,SLAVE);
      SlaveRxCnt0++;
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






