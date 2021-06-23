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
#include "FeeLib.h"
#include "ClkLib.h"

#define TEST_FLASH_WRITE_ADDRESS 0x60000
#define TEST_DATA_LENGTH   4
#define TEST_CYCLE   2

//Varaibles decalaration
extern uint32_t dataForTest[TEST_DATA_LENGTH];
extern volatile uint32_t *pFlashData; 

//Function decalaration
void delay(uint32_t t);
void flashTest(void);

uint32_t dataForTest[TEST_DATA_LENGTH];
volatile uint32_t *pFlashData = (volatile uint32_t *)TEST_FLASH_WRITE_ADDRESS; 

void flashTest()
{
   uint32_t addr = TEST_FLASH_WRITE_ADDRESS;
   uint64_t data = 0xFFFFFFFFFFFFFFFF;
   uint32_t status,i,j;
   
   for(j=0;j<TEST_CYCLE;j++)
   {
      data = 0xFFFFFFFFFFFFFFFF;
      status = 0;
      addr = TEST_FLASH_WRITE_ADDRESS;
      pFlashData = (volatile uint32_t *)TEST_FLASH_WRITE_ADDRESS; 
      //initialize data array
      for(i=0;i<TEST_DATA_LENGTH;i++)
      {
         dataForTest[i] = i + j;
      }
      
      //erase data flash page
      for(i=TEST_FLASH_WRITE_ADDRESS;i<TEST_FLASH_WRITE_ADDRESS+4*TEST_DATA_LENGTH;)
      {
         while((pADI_FLASH->FEESTA&1)!=0); //wait for flash not busy
         FeePErs(i);   //page erase
         i += 8*1024;  //next page
         do
         {
            status = pADI_FLASH->FEESTA;
         }while(!(status&BITM_FLASH_FEESTA_CMDCOMP));
      }
      DEBUG_PIN0_TOGGLE();

		//verify data all 0xFFFFFFFF
		pFlashData = (volatile uint32_t *)TEST_FLASH_WRITE_ADDRESS; 
		 status = 1;
      for(i=0;i<TEST_DATA_LENGTH;i++)
      {
         if(*pFlashData == 0xFFFFFFFF)
         {
            pFlashData++;
         }
         else
         {
            DEBUG_MESSAGE("DATA CHECK FAIL, Cycle: %d, Addr: 0x%x, ExpectDat: 0xFFFFFFFF, ActualDat: 0x%x",j,(uint32_t)pFlashData,*pFlashData);
            status = 0;
         }
      }
      if(status)
      {
         DEBUG_MESSAGE("DATA ALL F, Erase Success");
      }
      
      //write data into Flash
      for(i=0; i<TEST_DATA_LENGTH;)
      {
         if(i==TEST_DATA_LENGTH -1)
         {
            data = (uint64_t)dataForTest[i]|0xFFFFFFFF00000000;
         }
         else
         {
            data = ((uint64_t)dataForTest[i+1]<<32)|(dataForTest[i]);
         }
         FeeWr(addr, data);
         do
         {
            status = pADI_FLASH->FEESTA;
         }while(!(status&BITM_FLASH_FEESTA_CMDCOMP));
         
         //if((*(uint32_t *)addr) == (uint32_t)data)
         {
            addr += 8;
            i += 2;
         }
      }
      
      //verify data
		pFlashData = (volatile uint32_t *)TEST_FLASH_WRITE_ADDRESS; 
      status = 1;
      for(i=0;i<TEST_DATA_LENGTH;i++)
      {
         if(*pFlashData == dataForTest[i])
         {
            DEBUG_MESSAGE("check data addr: 0x%x, Success",(uint32_t)pFlashData);
         }
         else
         {
            DEBUG_MESSAGE("DATA CHECK FAIL, Cycle: %d, Addr: 0x%x, ExpectDat: 0x%x, ActualDat: 0x%x",j,(uint32_t)pFlashData,dataForTest[i],*pFlashData);
            status = 0;
         }
         pFlashData++;
      }
      if(status)
      {
         DEBUG_MESSAGE("DATA CHECK SUCEESS");
      }
      
   }
   
}


int main (void)
{  
   pFlashData = (volatile uint32_t *)TEST_FLASH_WRITE_ADDRESS;  
   WdtGo(false);
   ClkSetup(&gClkSetup);
    SystemInit();
   INIT();
   SafetyWait();


   flashTest();
   

   while(1) 
   {
      
      
   }
 
}

void delay(uint32_t t)
{
   uint32_t i;
   for(i=0;i<t;i++);
}






