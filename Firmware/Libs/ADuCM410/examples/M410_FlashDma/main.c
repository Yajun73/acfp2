/*!
 *****************************************************************************
 * @file: main.c
 * @brief: main file of FlashDma example project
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
#include "DmaLib.h"
#include "FeeLib.h"
#include "ClkLib.h"

#define TEST_FLASH_WRITE_ADDRESS 0x80000
#define TEST_DATA_LENGTH   10 

//Variables decalaration
extern uint32_t dataForTest[TEST_DATA_LENGTH];
extern volatile uint32_t FlahDmaDone;

//Function decalaration
void delay(uint32_t t);
void DmaInit(void);

uint32_t dataForTest[TEST_DATA_LENGTH];
volatile uint32_t FlahDmaDone = 0;

void DmaInit()
{
   //DMA setup for flash 
   DmaSetup(&gDmaSetup);
   DmaPeripheralStructSetup(FLASH_C,DMA_DSTINC_NO|DMA_SRCINC_WORD|DMA_SIZE_WORD);
   //DmaPeripheralStructSetup(FLASH_C,DMA_DSTINC_NO|DMA_SRCINC_WORD|DMA_SIZE_WORD);
   DmaStructPtrOutSetup(FLASH_C,TEST_DATA_LENGTH,(uint8_t *)dataForTest);  //this function requires src_size set first
   DmaGo(FLASH_C,TEST_DATA_LENGTH,DMA_BASIC);
   NVIC_EnableIRQ(DMA_FLASH_IRQn);
}

int main (void)
{
   uint32_t *pFlashData = (uint32_t *)TEST_FLASH_WRITE_ADDRESS;
   uint32_t i;
   int32_t testRlt =0;
   
   WdtGo(false);
   
   ClkSetup(&gClkSetup);
    SystemInit();
   INIT();
   SafetyWait();
  
   //initialize data array
   for(i=0;i<TEST_DATA_LENGTH;i++)
   {
      dataForTest[i] = i;
   }
   
   //erase data flash page
   for(i=TEST_FLASH_WRITE_ADDRESS;i<TEST_FLASH_WRITE_ADDRESS+4*TEST_DATA_LENGTH;)
   {
      while((pADI_FLASH->FEESTA&1)!=0); //wait for flash not busy
      FeePErs(i);   //page erase
      i += 8*1024;  //next page
   }
   
   pADI_FLASH->FEEFLADR = TEST_FLASH_WRITE_ADDRESS;
   DmaInit();
   
   //DMA write flash go
   pADI_FLASH->FEEKEY = 0xF123F456;
   pADI_FLASH->FEECON1 |= (BITM_FLASH_FEECON1_KHDMAEN);
   
   //check data of flash
   while(FlahDmaDone==0); //wait for DMA done
   FlahDmaDone = 0;
   for(i=0;i<TEST_DATA_LENGTH;i++)
   {
      if(*pFlashData == dataForTest[i])
      {
         pFlashData++;
      }
      else
      {
         DEBUG_MESSAGE("DATA CHECK FAIL");
         testRlt = -1;
      }
   }
   if(i>=TEST_DATA_LENGTH)
   {
      DEBUG_MESSAGE("DATA CHECK SUCEESS");
      testRlt = 1;
   }
   

   (void)testRlt;
   while(1) 
   {
      
      
   }
  
}

void delay(uint32_t t)
{
   uint32_t i;
   for(i=0;i<t;i++);
}


void DMA_Flsh_Int_Handler()
{
   pADI_FLASH->FEEKEY = 0xF123F456;
   pADI_FLASH->FEECON1 &= (~BITM_FLASH_FEECON1_KHDMAEN);           // Disable Flash DMA mode
   FlahDmaDone = 1;
}




