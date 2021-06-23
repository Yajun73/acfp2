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
#include "MdioInterface.h"

MDIO_FRAME_Type mdioFrame;

void MdioInterfInit()
{
    /* GPIO mux */
    DioCfgPin(pADI_GPIO3,PIN5,P3_5_MCK);
    DioCfgPin(pADI_GPIO3,PIN6,P3_6_MDIO);
    DioDsPin(pADI_GPIO3,PIN5,1);
    DioDsPin(pADI_GPIO3,PIN6,1);
	
	 DioPullCfgPin(pADI_GPIO3,PIN6,1);
   DioPullCfgPin(pADI_GPIO3,PIN5,1);
   DioPulPin(pADI_GPIO3,PIN5,1);
   DioPulPin(pADI_GPIO3,PIN6,1);

    MdSetup(&gMdioSetup);
}

uint32_t MdioCmdReceived()
{
    uint32_t status;
    status = pADI_MDIO->MDSTA;
    return (status & BITM_MDIO_MDSTA_MD_WRF);
}

uint32_t MdioInterfRx()
{
    return pADI_MDIO->MDRXD;
}

void MdioInterfTx(uint32_t v)
{
    pADI_MDIO->MDTXD = (uint16_t)v;
}

