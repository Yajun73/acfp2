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
#include "CrcLib.h"

// Function declaration
void delay(uint32_t t);

int main (void)
{
    uint32_t testValue;
    uint32_t rlt1,rlt2,rlt3;
	  rlt3 = 0;
    WdtGo(false);
    ClkSetup(&gClkSetup);
    SystemInit();
    INIT();
    SafetyWait();
    
    //crc8 test
    testValue = 0x55;
    gCrcSetup.poly = CRC8_POLY;
    CrcSetup(&gCrcSetup);
    CrcEnable();
    rlt1 = hw_crc8(testValue);
    rlt2 = sw_crc8((uint8_t*)(&testValue),1,0,CRC8_POLY);
    if(rlt1 == rlt2)
    {
        DEBUG_MESSAGE("CRC8 TEST SUCCESS");
    }
    else
    {
        DEBUG_MESSAGE("CRC8 TEST FAIL");
    }
    
    //crc16 test
    CrcDisable();
    gCrcSetup.poly = CRC16_POLY;
    CrcSetup(&gCrcSetup);
    CrcEnable();
    testValue = 0x55AA;
    rlt1 = hw_crc16(testValue);
    rlt2 = sw_crc16((uint16_t*)(&testValue),1,0,CRC16_POLY);
    if(rlt1 == rlt2)
    {
        DEBUG_MESSAGE("CRC16 TEST SUCCESS");
    }
    else
    {
        DEBUG_MESSAGE("CRC16 TEST FAIL");
    }

    //crc32 test
    CrcDisable();
    gCrcSetup.poly = CRC32_POLY;
    CrcSetup(&gCrcSetup);
    CrcEnable();
    testValue = 0x12345678;
    rlt1 = hw_crc32(testValue);
    rlt2 = sw_crc32(&testValue,1,0,CRC32_POLY);
    if(rlt1 == rlt2)
    {
        DEBUG_MESSAGE("CRC32 TEST SUCCESS");
    }
    else
    {
        DEBUG_MESSAGE("CRC32 TEST FAIL");
    }
    
    //flash signiture test
    FeeSign(0,1024*8-4);  // generate signature for page0
    while((pADI_FLASH->FEESTA & BITM_FLASH_FEESTA_CMDCOMP)==0);
    rlt1 = FeeSig();
    uint32_t *pflash = (uint32_t *)0;
    uint32_t cntWord = 1024*8/4 - 1;
    rlt2 = sw_crc32(pflash,cntWord,0xFFFFFFu<<8,CRC24_POLY<<8);
    rlt2 >>=8 ;
    CrcDisable();
    gCrcSetup.poly = CRC24_POLY;
    gCrcSetup.seed = 0xFFFFFFu;
    CrcSetup(&gCrcSetup);
    CrcEnable();
    for(uint32_t i=0;i<cntWord;i++)
    {
        rlt3 = hw_crc24(*pflash);
        pflash++;
    }
    

    if((rlt1 == rlt2) && (rlt2 ==rlt3))
    {
        DEBUG_MESSAGE("Flash CRC TEST SUCCESS");
    }
    else
    {
        DEBUG_MESSAGE("Flash CRC TEST FAIL");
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





