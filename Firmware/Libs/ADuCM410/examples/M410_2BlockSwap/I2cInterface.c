/*!
 *****************************************************************************
 * @file:
 * @brief:
 *-----------------------------------------------------------------------------
 *
Copyright (c) 2013-2019 Analog Devices, Inc. All Rights Reserved.

This software is proprietary to Analog Devices, Inc. and its licensors.
By using this software you agree to the terms of the associated
Analog Devices Software License Agreement.
 ******************************************************************************/
#include "I2cInterface.h"

void I2cInterfInit()
{
    //I2C GPIO setup
   DioCfgPin(pADI_GPIO0,PIN4,P0_4_I2C0_SCL);
   DioCfgPin(pADI_GPIO0,PIN5,P0_5_I2C0_SDA);
   DioDsPin(pADI_GPIO0,PIN4,1);
   DioDsPin(pADI_GPIO0,PIN5,1);
   
   I2cSlaveSetup(pADI_I2C0,&gI2C0SSetup);
}
uint32_t I2cInterfRx()
{
    return I2cRx(pADI_I2C0,SLAVE);
}
void I2cInterfTx(uint32_t v)
{
    I2cTx(pADI_I2C0,SLAVE,v);
}
uint32_t I2cCmdReceived()
{
    return pADI_I2C0->SSTAT&BITM_I2C_SSTAT_SRXREQ;
}

