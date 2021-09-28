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
#include "ec_dsp.h"
#include "ec_dsp_canopus.h"
#include "ec_dsp_deneb.h"

// i2c dev_addr, 0x40(PCAL6416), 0x5e(AD5272), 0x60(LTC3884), 0x80(Slave MCU) 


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
    TYPE_FSM = 0,
    TYPE_MSA,
    TYPE_CDM,
    TYPE_DSP,
    TYPE_HTP, // High Temperature Protection
    TYPE_DDB,
    TYPE_RXLOS,
    TYPE_LATCH,
    TYPE_IMC,
    TYPE_ITLA,
    TYPE_AIN, // dsp vcc adc, 10
    TYPE_LTC, // ltc3884, 11    
    TYPE_AD5592, // 12    
    TYPE_DIO, // 13    
    TYPE_AOUT, // 14    
    TYPE_OTHER, // 15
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

    bool log_HTP(uint8_t type_id, uint32_t count, float aval);
    bool log_AIN(uint8_t type_id, uint32_t count, float aval);
    bool log_Canopus_DSP(ec::dsp::canopus::ArgHeader *argHeader, ec::dsp::canopus::RspHeader *rspHeader);
    bool log_Deneb_DSP(ec::dsp::deneb::ArgHeader *argHeader, ec::dsp::deneb::RspHeader *rspHeader);
    bool log_LTC(uint8_t cmd, uint16_t count, uint16_t dval, uint8_t is_write);
    bool log_OTHER(uint8_t type_id, uint16_t count, uint16_t val = 0); 

    utils::rtos::mutex mutex_;

  private:
    uint16_t _boot_count;
    uint32_t _log_index_addr;
    uint32_t _log_index;


    bool enabled = true;
    uint32_t log_type_mask = 0x3ff;
    uint8_t log_level = LEVEL_DEBUG;

    bool res_acquire(uint32_t timeout);
    void res_release();

    bool load(void);
    bool log_save(int log_index, event_log_t *log);
    bool log_rotate(void);
    bool log_save_index(void);

    bool log(uint8_t level, uint8_t type, uint8_t type_id, void *info, uint32_t timeout);
};

//#else
//class Recorder { // dummy functions
//  public:
//    bool log_HTP(uint8_t type_id, uint32_t count, float aval) {} 
//    bool log_AIN(uint8_t type_id, uint32_t count, float aval) {}
//    bool log_Canopus_DSP(ec::dsp::canopus::ArgHeader *argHeader, ec::dsp::canopus::RspHeader *rspHeader) {}
//    bool log_Deneb_DSP(ec::dsp::deneb::ArgHeader *argHeader, ec::dsp::deneb::RspHeader *rspHeader) {}
//    bool log_LTC(uint8_t cmd, uint16_t count, uint16_t dval, uint8_t is_write) {}
//    bool log_OTHER(uint8_t type_id, uint16_t count, uint16_t val = 0) {}   
//};
#endif
} // namespace log
} // namespace utils
#if HAS_LOGGER 
extern utils::log::Recorder logger;
#endif