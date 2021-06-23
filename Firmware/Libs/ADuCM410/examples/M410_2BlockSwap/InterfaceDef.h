/*!
 *****************************************************************************
 * @file:   InterfaceDef.h
 * @brief:  header file to define using I2C or MDIO
 *-----------------------------------------------------------------------------
 *
Copyright (c) 2013-2018 Analog Devices, Inc. All Rights Reserved.

This software is proprietary to Analog Devices, Inc. and its licensors.
By using this software you agree to the terms of the associated
Analog Devices Software License Agreement.
 ******************************************************************************/
#ifndef INTERFACEDEF_H
#define INTERFACEDEF_H

#ifdef __cplusplus
extern "C" {
#endif 


//comment it for using MDIO interface
//uncomment it for using I2C interface 
#define USE_I2C_INTERFACE      
  

#ifdef USE_I2C_INTERFACE
#include "I2cInterface.h"
#define interfInit()      I2cInterfInit()
#define interfRx()        I2cInterfRx()
#define interfTx(v)       I2cInterfTx(v)
#define interfCmdReceived()   I2cCmdReceived()


#else
#include "MdioInterface.h"
#define interfInit()      MdioInterfInit()
#define interfRx()        MdioInterfRx()
#define interfTx(v)       MdioInterfTx(v)
#define interfCmdReceived()   MdioCmdReceived()
#endif


#define CMD_DOWNLOAD                 (0x01)
#define CMD_RESET                    (0x02)
#define CMD_SWAP_STATUS              (0x04)
#define CMD_KEY1_STATUS              (0x08)
#define CMD_KEY2_STATUS              (0x10)
#define CMD_TRY_RUN                  (0x20)
#define CMD_NORMAL_RUN               (0x40)







#ifdef __cplusplus
}
#endif

#endif  //#ifndef INTERFACEDEF_H
