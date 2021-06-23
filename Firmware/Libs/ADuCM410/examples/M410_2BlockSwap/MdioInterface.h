/*!
 *****************************************************************************
 * @file:   MdioInterface.h
 * @brief:  header file of MDIO interface 
 *-----------------------------------------------------------------------------
 *
Copyright (c) 2013-2018 Analog Devices, Inc. All Rights Reserved.

This software is proprietary to Analog Devices, Inc. and its licensors.
By using this software you agree to the terms of the associated
Analog Devices Software License Agreement.
 ******************************************************************************/
#ifndef MDIOINTERFACE_H
#define MDIOINTERFACE_H

#ifdef __cplusplus
extern "C" {
#endif 

#include "ADuCM410.h"
#include "WdtLib.h"
#include "common.h"
#include "DioLib.h"
#include "MdLib.h"
#include "ClkLib.h"
#include "FeeLib.h"

typedef struct
{
    uint32_t op;
    uint16_t data;
	uint16_t padding;
} MDIO_FRAME_Type;

typedef enum
{
    OP_ADDRESS = 0,
    OP_WRITE,
    OP_READ,
    OP_POST_READ_INC_ADD,
} MDIO_OP_Type;


extern MDIO_FRAME_Type mdioFrame;

void MdioInterfInit(void);
uint32_t MdioInterfRx(void);
void MdioInterfTx(uint32_t v);
uint32_t MdioCmdReceived(void);



#ifdef __cplusplus
}
#endif

#endif  //#ifndef MDIOINTERFACE_H
