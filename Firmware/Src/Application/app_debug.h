/*********************************************************************
*    _   _            _____  _           _              _            *
*   | \ | |          |  __ \| |         | |            (_)           *
*   |  \| | ___  ___ | |__) | |__   ___ | |_ ___  _ __  _  ___ ___   *
*   | . ` |/ _ \/ _ \|  ___/| '_ \ / _ \| __/ _ \| '_ \| |/ __/ __|  *
*   | |\  |  __/ (_) | |    | | | | (_) | || (_) | | | | | (__\__ \  *
*   |_| \_|\___|\___/|_|    |_| |_|\___/ \__\___/|_| |_|_|\___|___/  *
*                                                                    *
**********************************************************************
*                                                                    *
*                 (c) 2018 NeoPhotonics Copyright                    *
*                        www.neophotonics.com                        *
*                                                                    *
**********************************************************************
*                                                                    *
* All rights reserved.                                               *
*                                                                    *
* The source code contained or described herein and all documents    *
* related to the source code ("Material") are owned by NeoPhotonics  *
* or its suppliers or licensors. Title to the Material remains with  *
* NeoPhotonics or its suppliers and licensors. The Material may      *
* contain trade secrets and proprietary and confidential information *
* of NeoPhotonics and its suppliers and licensors, and is protected  *
* by worldwide copyright and trade secret laws and treaty provisions.*
* No part of the Material may be used, copied, reproduced, modified, *
* published, uploaded, posted, transmitted, distributed, or          *
* disclosed in any way without NeoPhotonics's prior express written  *
* permission. No license under any patent, copyright, trade secret   *
* or other NeoPhotonics intellectual property right is granted to or *
* conferred upon you by disclosure or delivery of the Materials,     *
* either expressly, by implication, inducement, estoppel or          *
* otherwise. Any license under such NeoPhotonics intellectual        *
* property rights must be express and approved by NeoPhotonics in    *
* writing.                                                           *
*                                                                    *
**********************************************************************

-------------------------- END-OF-HEADER -----------------------------

*/

#pragma once

#include "util_ao.h"
#include "util_debug.h"
#include <stdint.h>
#include "app_vio.h"
#include "mcu_flash.h"
namespace app {
namespace debug {

#define DDB_STATUS_IDLE 0x00
#define DDB_STATUS_CMD_COMPLETED_SUCCEED 0x01
#define DDB_STATUS_CMD_IN_PROGRESS 0x02
#define DDB_STATUS_CMD_FAILED 0x03 // bit 15-8: status, bit 7-0: fail reason

#define DDB_IDLE_MESSAGE_READY_FOR_HOST_CMD 0x01
#define DDB_CCS_MESSAGE_NO_SPECIFIC_MSG 0x01
#define DDB_CIP_MESSAGE_CMD_EXEC 0x03

#define DDB_CF_MESSAGE_DDB_LENGTH_ERR 1
#define DDB_CF_MESSAGE_UNKNOWN_CMD 2
#define DDB_CF_MESSAGE_CMD_CHECKING_ERR 3
#define DDB_CF_MESSAGE_CMD_CHECKING_TIMEOUT 4
#define DDB_CF_MESSAGE_CRC_ERR 5
#define DDB_CF_MESSAGE_PASSWORD_ERR 6
#define DDB_CF_MESSAGE_CMD_EXEC_ERR 0b10000 // 0x10

#define DDB_CMD_DECODE_OK 0
#define DDB_CMD_DECODE_ERR 1

#define DDB_LEN0_CRC_VAL    0x4a4a5a5a
#define DDB_CRC_MAX_LEN     508 //0x200 -4

class DDB : public utils::ActiveObject {
  public:

    enum class DDB_STATUS : uint8_t { IDLE,
                                      CMD_COMPLETED_SUCCEED,
                                      CMD_IN_PROGRESS,
                                      CMD_FAILED };

    enum class DDB_IDLE_MESSAGE : uint8_t { READY_FOR_HOST_CMD = 0b01 };

    enum class DDB_CCS_MESSAGE : uint8_t { NO_SPECIFIC_MSG = 0b01 };

    enum class DDB_CIP_MESSAGE : uint8_t { CMD_CAPTURING = 0b01,
                                           CMD_CHECKING,
                                           CMD_EXEC };

    enum class DDB_CF_MESSAGE : uint8_t {
        DDB_LENGTH_ERR = 0b01,
        UNKNOWN_CMD,
        CMD_CHECKING_ERR,
        CMD_CHECKING_TIMEOUT,
        CRC_ERR,
        PASSWORD_ERR,
        CMD_EXEC_ERR = 0b10000
    };

    enum class DDB_CMD_CODE : uint16_t {
        I2C2 = 0x0e01,
        SPI = 0x0e02,
        IMC = 0x0e03,
        APC = 0x0e04,
        TRACE_TONE = 0x0e05,
        CFG = 0x0e06,
        LOG = 0x0e07,
        UART = 0x0e08,
        VERSION = 0x0f01,
        DIN = 0x0f02,
        DOUT = 0x0f03,
        AIN = 0x0f04,
        AOUT = 0x0f05,
        FLASH = 0x0f06,
        DSP = 0x0f07,
        ABC = 0x0f08,
        LASER = 0x0f09,
        CDM = 0x0f0a,
        LTC = 0x0f0b,
        UPGRADE = 0x0f0c,
        ABC_MCU = 0x0f0d,
        WDT = 0x0f0e
    };

    static constexpr int DDB_BASEADDR = 0x9C00;
    static constexpr int DDB_SIZE = 0x200;
    static constexpr int DDB_INPROCESS = 0x0203;
    static constexpr int DDB_IDLE = 0x0001;

#if defined(MCU_MAIN)
    static constexpr int DDB_STACKSIZE = 32 * 256; //7 * 128
#elif defined(MCU_ABC)
    static constexpr int DDB_STACKSIZE = 32 * 256;
#endif
    static constexpr bool CRC_EN = false;

    static bool within(uint16_t addr);
    static void write(uint16_t addr, uint16_t val);
    static uint16_t read(uint16_t addr);
    static void swap_big_endian_to_little(uint16_t addr, uint16_t len);
    void crc_insert();
    bool crc_check();
    #if defined (DEBUG_RTOS)
    static void print_RtosTask_status();
    #endif
    void initialize();
    uint16_t breath_ticks(void) { return _breath_ticks; }
    DDB();
    static uint16_t _regs[DDB_SIZE];

  private:
  
    void cmdDecode(uint16_t val);

    void spin(void);

    int i2c2();
    int uart();
    int spi();
    int imc();
    int ver();
    int din();
    int dout();
    int ain();
    int aout();
    int flash();
    int dsp();
    int abc(uint16_t);
    int laser();
    int cdm(uint16_t);
    int ltc();
    int upgrade();
    int apc_x();
    int abc_mcu();
#if TRACE_TONE_EN      
    int trace_tone_x();
#endif    
    int cfg_x();
    int log_x();
    int wdt(uint16_t);


#if defined(MCU_ABC)
    unsigned long long fwDownloadAddr = mcu::flash::FLASH::INACTIVE_IMAGE_BASE;
#endif

    // utils::rtos::message_queue _mq;

    // DDB_STATUS _ddb_status;
    // uint8_t _ddb_msg;
    bool crcConsist = true;
    uint16_t _breath_ticks = 0;
};

} // namespace debug
} // namespace app


extern app::debug::DDB sys_ddbg;  //sys_ddbg

