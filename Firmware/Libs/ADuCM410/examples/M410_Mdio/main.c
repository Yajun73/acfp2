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
#include "MdLib.h"
#include "ClkLib.h"

#define MDIO_TX_BUF_LENGTH 8
  
typedef struct
{
   uint32_t op;
   uint16_t data;
	 uint16_t padding;
}MDIO_FRAME_Type;

typedef enum
{
   OP_ADDRESS = 0,
   OP_WRITE,
   OP_READ,
   OP_POST_READ_INC_ADD,
}MDIO_OP_Type;

//variables declaration
extern MDIO_FRAME_Type mdioFrame;
extern uint16_t mdioTxBuf[MDIO_TX_BUF_LENGTH];
extern uint32_t txCnt;

//function decalration
void MdioTest(void);

uint16_t mdioTxBuf[MDIO_TX_BUF_LENGTH]={0x41,0x44,0x75,0x43,0x4D,0x34,0x31,0x30};
uint32_t txCnt = 0;
MDIO_FRAME_Type mdioFrame;

void MdioTest()
{
   //GPIO mux
   DioCfgPin(pADI_GPIO3,PIN5,P3_5_MCK);
   DioCfgPin(pADI_GPIO3,PIN6,P3_6_MDIO);
   DioCfgPin(pADI_GPIO3,PIN0,P3_0_MDADDR0);
   DioCfgPin(pADI_GPIO3,PIN1,P3_1_MDADDR1);
   DioCfgPin(pADI_GPIO3,PIN2,P3_2_MDADDR2);
   DioCfgPin(pADI_GPIO3,PIN3,P3_3_MDADDR3);
   DioCfgPin(pADI_GPIO3,PIN4,P3_4_MDADDR4);
//   DioPulPin(pADI_GPIO3,PIN5,1);
//   DioPulPin(pADI_GPIO3,PIN6,1);

   
   MdSetup(&gMdioSetup);
   
   NVIC_EnableIRQ(MDIO_IRQn);  //Enable MDIO interrupt source in NVIC.

}
   
int main(void)
{
   txCnt = 0;
   WdtGo(false);

   ClkSetup(&gClkSetup);
   
    SystemInit();
   INIT();
   SafetyWait();


   MdioTest();
   

   while(1)
   {
      
   }
   

}

void MDIO_Int_Handler()
{
   uint32_t iMdioSta;
   iMdioSta = pADI_MDIO->MDSTA;	
   if(iMdioSta & BITM_MDIO_MDSTA_MD_WRF)                //if Write Frame Satus
   {
      mdioFrame.op = OP_WRITE;
      mdioFrame.data = pADI_MDIO->MDRXD;
   } 
   if(iMdioSta & BITM_MDIO_MDSTA_MD_ADRF)                //if Address Frame Status
   {
      mdioFrame.op = OP_ADDRESS;
      mdioFrame.data = pADI_MDIO->MDADR;
   }
   if(iMdioSta & BITM_MDIO_MDSTA_MD_INCF)                //if Post Read Increment Address Frame Status
   {
      MdTxd(mdioTxBuf[txCnt]);
      mdioFrame.op = OP_POST_READ_INC_ADD;
      txCnt = (txCnt>=MDIO_TX_BUF_LENGTH)? 0 :(txCnt+1);
   }   
   if(iMdioSta & BITM_MDIO_MDSTA_MD_RDF)                 //if Read Frame Status
   {
      mdioFrame.op = OP_READ;
      MdTxd(mdioTxBuf[txCnt]);
   }   
   if(iMdioSta & BITM_MDIO_MDSTA_MD_DEVM)
   {
     //if Device Address Matching Status
   }
   if(iMdioSta & BITM_MDIO_MDSTA_MD_DEVN)
   {
      //if Device Address None Match Status
   }
   if(iMdioSta & BITM_MDIO_MDSTA_MD_PHYM)
   {
     //if PHY Address Matching Status
   }
   if(iMdioSta & BITM_MDIO_MDSTA_MD_PHYN)
   {
       //if PHY Address Non Matching Status
   } 

}


