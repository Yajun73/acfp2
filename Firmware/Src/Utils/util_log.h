/*====================================================================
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
#include "bd_s25fl064.h"
#include "ec_dsp.h"
#include "ec_dsp_canopus.h"
#include "ec_dsp_deneb.h"



namespace utils {
namespace log {

enum OTHER_ID : uint8_t {
    OTHER_TYPE_RESET_I2C_TX,
    OTHER_TYPE_RESET_I2C_RX,
    OTHER_TYPE_RESET_I2C_RRX,

    OTHER_TYPE_RESET_SPI_TX,
    OTHER_TYPE_RESET_SPI_RX,
    OTHER_TYPE_RESET_SPI_XIC,

    OTHER_TYPE_RESET_UART_TX,
    OTHER_TYPE_RESET_UART_RX,

    OTHER_TYPE_RESET_LTC3884,
    OTHER_TYPE_RESET_LTC3884_FAIL,
    OTHER_TYPE_AD527X_TX,
    OTHER_TYPE_RESET_AD5272,
    OTHER_TYPE_RESET_AD5272_FAIL,
    OTHER_TYPE_RESET_AD5274,
    OTHER_TYPE_RESET_AD5274_FAIL,

    OTHER_TYPE_RESET_AD5592,
    OTHER_TYPE_RESET_AD5592_FAIL,

    OTHER_TYPE_RESET_ITLA,
    OTHER_TYPE_RESET_ITLA_FAIL,

    OTHER_TYPE_GET_ETHERNET_PM_FAIL,
    ID_MAX
};

enum {
    LEVEL_ASSERT = 0,
    LEVEL_ERROR,
    LEVEL_WARNING,
    LEVEL_INFO,
    LEVEL_DEBUG,
    LEVEL_VERBOSE
};

enum {
    TYPE_FAULT = 0,
    TYPE_FSM,
    TYPE_MSA,
    TYPE_CDM,   //reserved
    TYPE_DSP,   //reserved
    TYPE_ITLA,  //reserved
    TYPE_HTP,   // High Temperature Protection
    TYPE_CTRL,   //ID: SERVICE, LOCK, INFO: val
    TYPE_AIN,   //ID: AIO_id, INFO: val
    TYPE_AOUT,  //ID: AIO_id, INFO: val
    TYPE_DIO,   //ID: AIO_id, INFO: val 
    TYPE_OTHER, 
    // TYPE_INFO, 
};

//FAULT log Definition
//Level: LEVEL_ASSERT
enum FAULT_ID: uint8_t {
    FAULT_CRC_CHECKSUM = 1,
    FAULT_POWER_SUPPLY = 5,
    FAULT_FLASH_INIT,
    FAULT_DSP_JUN_TEMP,
    FAULT_LASER_TEMP,
    FAULT_CASE_TEMP,
    FAULT_DSP_VCC,
    FAULT_CDM_TEC,
    FAULT_OTHER = 15
};

enum FAULT_INFO: uint8_t {
    NONE = 0,
    FAULT_OTHER_I2C,
    FAULT_OTHER_SPI,
    FAULT_OTHER_UART,
    FAULT_OTHER_LTC_RW,
    FAULT_OTHER_RSVD5,
    FAULT_OTHER_SET_MAIN_5272_R,
    FAULT_OTHER_SET_ABC_VGA_R,
    FAULT_OTHER_UART_ITLA,
    FAULT_OTHER_CDM_REGW,
    FAULT_OTHER_RSVD10,
    FAULT_OTHER_IMC,
    FAULT_OTHER_INVALID_DSP_FW,
};


//FSM log Definition
//Level: LEVEL_DEBUG
enum FSM_ID: uint8_t {
    state_Reset = 0,        //Reserved,//dis log 
    state_Initialize,       //Reserved //dis log 
    state_LowPower,
    state_HighPowerUp,      //dis log 
    state_TxOff,    
    state_TxTurnOn,         //dis log 
    state_Ready,
    state_TxTurnOff,        //dis log 
    state_HighPowerDown,    //dis log 
    state_Fault
};

enum FSM_INFO: uint8_t {
    ENTER,
    EXIT        //dis log 
};

//MSA log Definition
/*
    Level: LEVEL_INFO
    ID:   0
    INFO: addr, write value
*/

//HTP log Definition
/*
    Level: LEVEL_ERROR
    ID:   
    INFO: temperature value
*/
enum HTP_ID: uint8_t {
    HTP_CASE = 0,
    HTP_ITLA_CASE,
    HTP_ITLA_TEC,
    HTP_DSP,        //LRX
    HTP_CDM_DRV,
    HTP_CDM_TEC,
    HTP_MCU_MAIN,   //reserved
    HTP_MCU_SLAVE,  //reserved
    HTP_AD5592_1,   //reserved
    HTP_AD5592_2    //reserved
};


//TYPE_ABC,TYPE_APC log Definition
/*
    Level: LEVEL_DEBUG
    ID:   SERVICE, LOCK
    INFO: val
*/
enum CTRL_ID: uint8_t {
    ABC = 0,
    APC,
    APC_SOA,
    CDM_TEC,
};

enum CTRL_INFO: uint8_t {
    SERVICE = 0,
    LOCK,
};

struct event_log_t { // 16 bytes per record
    struct {
        uint32_t level : 3;
        uint32_t type : 5;
        uint32_t id : 8;
        uint32_t boot_count : 16;
        float timestamp;
    } header; // 8 bytes
    struct {
        uint32_t resvd1;
        uint32_t resvd2;
    } record; // 8 bytes
};

// log total size = 0x8000(32k bytes) = 8 sector
// log count-size = 256 * 8 = 2048
static constexpr uint16_t LOG_SIZE = 16;            // bytes
static constexpr uint16_t LOG_NUM_1SECTOR = 256;    // 256 = 4096/16
static constexpr uint16_t INDEX_SIZE = 4;           // bytes
static constexpr uint16_t INDEX_NUM_1SECTOR = 1024; // 1024 = 4096/4

#if HAS_LOGGER && defined(MCU_MAIN)
class Recorder {
  public:
    Recorder();
    ~Recorder() = default;

    inline __attribute__((always_inline)) bool enable(void) {
        return enabled;
    }
    inline __attribute__((always_inline)) void enable(bool ena) {
        enabled = ena;
    }

    inline __attribute__((always_inline)) uint8_t level(void) {
        return log_level;
    }
    inline __attribute__((always_inline)) void level(uint8_t level) {
        log_level = level;
    }

    inline __attribute__((always_inline)) uint32_t type_mask(void) {
        return log_type_mask;
    }
    inline __attribute__((always_inline)) void type_mask(uint32_t mask) {
        log_type_mask = mask;
    }

    inline __attribute__((always_inline)) size_t index2sector(size_t index) {
        size_t sector_index = (size_t)(index / LOG_NUM_1SECTOR);
        return sector_index % 8;
    }

    inline __attribute__((always_inline)) size_t index2offset_in_sector(size_t index) {
        return index % LOG_NUM_1SECTOR;
    }

    inline __attribute__((always_inline)) uint32_t log_addr_by_index(uint32_t index) {
        return bd::flash::S25FL064::LOG_DATA_BASE 
                        + index2sector(index) * bd::flash::S25FL064::SECTOR_SIZE 
                        + index2offset_in_sector(index) * LOG_SIZE;  //sizeof(event_log_t) = 16;
    }

    bool log_FAULT(uint8_t type_id, uint16_t detail);
    bool log_FSM(uint8_t type_id, uint16_t action);
    bool log_MSA(uint16_t addr, uint16_t val, uint16_t oldVal);
    bool log_HTP(uint8_t type_id, float aval);
    bool log_HTP(uint8_t type_id, float aval, uint16_t count);
    bool log_CTRL(uint8_t type_id, uint16_t action_type, uint16_t action_val);
    bool log_AIN(uint8_t id, float aval);
    bool log_AOUT(uint8_t id, float aval);
    bool log_DIO(uint8_t id, uint16_t val);

    bool log_ITLA(uint8_t* command, uint8_t* response);
    bool log_Canopus_DSP(ec::dsp::canopus::ArgHeader *argHeader, ec::dsp::canopus::RspHeader *rspHeader);
    bool log_Deneb_DSP(ec::dsp::deneb::ArgHeader *argHeader, ec::dsp::deneb::RspHeader *rspHeader);
    // bool log_OTHER(uint8_t type_id, uint16_t count, uint16_t val = 0); 
    // bool logInfoPrintf(const char* format, ...);
    bool clear_all_log();
    uint16_t export_log(uint8_t *buf, size_t buf_size, uint16_t index_offset, uint16_t export_log_count, uint16_t *remain_count); 
    utils::rtos::mutex mutex_;

  private:
    uint32_t _boot_count;
    uint32_t _log_index_addr;
    uint32_t _log_index;    
    uint32_t _log_index_start; // 1st log index in current exflash 

    uint32_t log_type_mask;
    static bool enabled;
    static uint8_t log_level;

    bool res_acquire(uint32_t timeout);
    void res_release();

    bool load(void);
    bool log_save(int log_index, event_log_t *log);
    bool log_rotate(void);
    bool log_save_index(void);
    void refresh_log_index_start();

    bool log(uint8_t level, uint8_t type, uint8_t type_id, void *info, uint32_t timeout);
};

#endif
} // namespace log
} // namespace utils
#if HAS_LOGGER 
extern utils::log::Recorder logger;
#endif