/*!
 *****************************************************************************
 * @file:   I2cInterface.h
 * @brief:  header file of I2C interface 
 *-----------------------------------------------------------------------------
 *
Copyright (c) 2013-2018 Analog Devices, Inc. All Rights Reserved.

This software is proprietary to Analog Devices, Inc. and its licensors.
By using this software you agree to the terms of the associated
Analog Devices Software License Agreement.
 ******************************************************************************/
#ifndef I2CINTERFACE_H
#define I2CINTERFACE_H

#ifdef __cplusplus
extern "C" {
#endif 

#include "ADuCM410.h"
#include "WdtLib.h"
#include "common.h"
#include "DioLib.h"
#include "I2cLib.h"
#include "ClkLib.h"
#include "FeeLib.h"

extern void I2cInterfInit(void);
extern uint32_t I2cInterfRx(void);
extern void I2cInterfTx(uint32_t v);
extern uint32_t I2cCmdReceived(void);


#ifdef __cplusplus
}
#endif

#endif  //#ifndef I2CINTERFACE_H
