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


#define MPU_REGION_NUMBER0 0
#define MPU_PRIVILEGED_DEFAULT 4u
#define MPU_TEST_PROTECT_ADDRESS	0x20010000
#define MPU_TEST_UNPROTECT_ADDRESS	0x20000000
#define MPU_TEST_LIMIT_ADDRESS	0x20010F00

#ifndef MPU_RBAR_BASE_Msk
   #define MPU_RBAR_BASE_Msk  5U
#endif

//Variables declaration
extern volatile uint32_t *pMem;

volatile uint32_t *pMem;


int main (void)
{
   uint32_t Temp;
   WdtGo(false);
   ClkSetup(&gClkSetup);
   
    SystemInit();
   INIT();
   SafetyWait();
   
   LED_ON();
   
   SCB->SHCSR |= SCB_SHCSR_MEMFAULTENA_Msk|SCB_SHCSR_BUSFAULTENA_Msk;	// Enable fault exceptions 
   if(MPU->TYPE ==0)
   {
      DEBUG_MESSAGE("MPU TYPE ERROR");
      while(1);
   }
   else
   {
      DEBUG_MESSAGE("Supported MPU region number: %d",MPU->TYPE>>MPU_TYPE_DREGION_Pos);
   }
	
   //write data without MPU 
   pMem = (volatile uint32_t *)(MPU_TEST_PROTECT_ADDRESS);  //test protection
   //pMem = (volatile uint32_t *)(MPU_TEST_UNPROTECT_ADDRESS);   //test un-protected address
   *pMem = 0xFEFE;  //INIT value;
   if(*pMem != 0xFEFE)
   {
      DEBUG_MESSAGE("INIT DATA WRITE FAIL");
   }
   else
   {
      DEBUG_MESSAGE("INIT DATA :0x%x",*pMem);
   }
   
   //setup MPU with read-only
   __DMB();
   /* Disable MPU */
   MPU->CTRL  &= ~MPU_CTRL_ENABLE_Msk;
   MPU->RNR = MPU_REGION_NUMBER0;   //goning to set protect address range for region 0
   MPU->RBAR = (MPU_TEST_PROTECT_ADDRESS & MPU_RBAR_BASE_Msk) | (3<<MPU_RBAR_AP_Pos);	//read-only by any privilege level
   MPU->RLAR = (MPU_TEST_LIMIT_ADDRESS & MPU_RLAR_LIMIT_Msk) | MPU_RLAR_EN_Msk;
   /* Enable MPU */
   MPU->CTRL   = MPU_PRIVILEGED_DEFAULT | MPU_CTRL_ENABLE_Msk;
   /* Flush instruction and data pipelines to insure assertion of new settings. */
   __ISB();
   __DSB();
   
   Temp= *pMem;       //test read 
   DEBUG_MESSAGE("READ Temp:0x%x",Temp);
   *pMem = 0xAEAE; 
   // test write, write to projected region will cause memfault		
   // following code excuted when writing to un-protected region
   Temp= *pMem;         // try to read from MemLoc
   DEBUG_MESSAGE("Modified Data:0x%x",Temp);
   
   

   while(1)
   {
      
   }

}


void MemManage_Handler(void)
{
   DEBUG_MESSAGE("Memory fault");
   DEBUG_MESSAGE("SHCSR:0x%x", SCB->SHCSR);
   while(1);
}

void HardFault_Handler() 
{
   DEBUG_MESSAGE("Hard fault");
   DEBUG_MESSAGE("SHCSR:0x%x", SCB->SHCSR);
   DEBUG_MESSAGE("HFSR:0x%x", SCB->HFSR);
   while(1);
}

void BusFault_Handler()
{
   DEBUG_MESSAGE("Bus fault");
   DEBUG_MESSAGE("SHCSR:0x%x", SCB->SHCSR);
   while(1);
}






