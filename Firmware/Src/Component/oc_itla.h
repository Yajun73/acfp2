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

#include <stdint.h>
#include <cstddef>
#include "util_rtos.h"
#include "mcu_uart.h"

#define ITLA_MUTEX_EN                   1
#define ITLA_RETURN_ERROR               0xDEADDEAD
#define ITLA_RETRY_TIMES_BEFORE_RESET   4
#define ITLA_MAX_RETRY_TIMES            9
#define ITLA_READ_DELAY_MS              10
namespace oc {
namespace itla {

class ITLA {
   public:
    ITLA(mcu::uart::UART&);
    ~ITLA() = default;

    uint32_t read(uint8_t regaddr, bool clearRX=false);
    uint32_t write(uint8_t regaddr, uint16_t regval, bool clearRX=false);
    bool check_resp_valid(uint32_t ret);
    void Initialize();
    uint32_t getMHz();
    uint32_t getGHz();
    float getTHz();
    void change_channel(int channel, int grid);
    void refreshRegister();
    void getCaseTemperatures();    
    bool wip(void);
    void wait_wip(uint16_t timeout_secs);
    bool read_is_untrusted();
    uint32_t get_release();

    static const uint16_t DEFAULT_PWR = 1700; // 17dbm*100
    static const uint32_t DEFAULT_FCF = 190675; // 190.675THz
#if 0
    static const uint8_t CMD_WIP = 0x0; // NOP
    static const uint8_t CMD_STATUS_F = 0x20;
    static const uint8_t CMD_CHANNEL = 0x30;
    static const uint8_t CMD_CHANNEL_H = 0x65;
    static const uint8_t CMD_FTF = 0x62;
    static const uint8_t CMD_PWR = 0x31;
    static const uint8_t CMD_RESET_ENABLE = 0x32;
    static const uint8_t CMD_GRID = 0x34;
    static const uint8_t CMD_GRID2 = 0x66;
    static const uint8_t CMD_FINE_TUNE_FREQUENCY = 0x62;
    static const uint8_t CMD_FCF1_R = 0x35; // CHANNEL FC FREQUENCY1
    static const uint8_t CMD_FCF2_R = 0x36; // CHANNEL FC FREQUENCY2
    static const uint8_t CMD_FCF3_R = 0x67; // CHANNEL FC FREQUENCY3
    static const uint8_t CMD_LF1_R = 0x40; // CHANNEL FREQUENCY1
    static const uint8_t CMD_LF2_R = 0x41; // CHANNEL FREQUENCY2
    static const uint8_t CMD_OPSL = 0x50; // OPTICAL POWR LOWEST
    static const uint8_t CMD_OPSH = 0x51; // OPTICAL POWR HIGHEST
    static const uint8_t CMD_LF3_R = 0x68; // CHANNEL FREQUENCY3
    static const uint8_t CMD_OOP_R = 0x42; // optical power encoded as dBm*100
    static const uint8_t CMD_CTEMP_R = 0x43; // tec temperature (monitored by the temperature alarm) encoded as C*100.
    static const uint8_t CMD_CURRENTS_R = 0x57; // module currents
    static const uint8_t CMD_Module_Temperatures_R = 0x58; // case temperatures
    static const uint8_t CMD_AGE = 0x61;
#endif
    static const uint8_t CMD_WIP = 0x0; // NOP
    static const uint8_t CMD_NOP = 0x0;
    static const uint8_t CMD_EAR = 0x10;
    static const uint8_t CMD_DLConfig = 0x14;
    static const uint8_t CMD_DLStatus = 0x15;
    static const uint8_t CMD_STATUS_F = 0x20;
    static const uint8_t CMD_CHANNEL = 0x30;
    static const uint8_t CMD_FTF = 0x62;
    static const uint8_t CMD_PWR = 0x31;
    static const uint8_t CMD_RESET_ENABLE = 0x32;
    static const uint8_t CMD_GRID = 0x34;   //0.1GHz
    static const uint8_t CMD_GRID2 = 0x66;  //MHz
    static const uint8_t CMD_FINE_TUNE_FREQUENCY = 0x62;
    static const uint8_t CMD_FCF1_R = 0x35; // FIRST CHANNEL FREQUENCY1
    static const uint8_t CMD_FCF2_R = 0x36; // FIRST CHANNEL FREQUENCY2
    static const uint8_t CMD_FCF3_R = 0x67; // FIRST CHANNEL FREQUENCY3
    static const uint8_t CMD_LF1_R = 0x40; // LASER FREQUENCY1,THz
    static const uint8_t CMD_LF2_R = 0x41; // LASER FREQUENCY2,(GHz*10)
    static const uint8_t CMD_OPSL = 0x50; // OPTICAL POWR LOWEST
    static const uint8_t CMD_OPSH = 0x51; // OPTICAL POWR HIGHEST
    static const uint8_t CMD_LF3_R = 0x68; // LASER FREQUENCY3, MHz 
    static const uint8_t CMD_OOP_R = 0x42; // optical power encoded as dBm*100
    static const uint8_t CMD_CTEMP_R = 0x43; // tec temperature (monitored by the temperature alarm) encoded as C*100.
    static const uint8_t CMD_CURRENTS_R = 0x57; // module currents
    static const uint8_t CMD_Module_Temperatures_R = 0x58; // case temperatures
    static const uint8_t CMD_AGE = 0x61;
    static const uint8_t CMD_FTFR = 0x4F; // max fine tune range
    static const uint8_t IOCap = 0x0D;
    static constexpr uint32_t BAUD_RATE_LIST[5] = {9600, 19200, 38400, 57600, 115200};
    
    void deInitialize();
    void reset();

    bool is_pending() {
        return read(oc::itla::ITLA::CMD_NOP) >> 8 & 0xff;
    }
#if HAS_ITLA_DOWNLOAD
    bool download_start();
    bool download_block(uint8_t *str, int16_t byte_len);
    bool download_complete();
#endif
    bool baud_rate(uint32_t baud);
    uint32_t baud_rate();
    void power_on();
    bool is_power_on();
    void power_down();
#if ITLA_MUTEX_EN
    utils::rtos::mutex mutex_;
#endif
    bool initialized;
    app::vio::DIO rst_n;

   private:
    mcu::uart::UART & _uart;
    bool bip4(uint8_t *command, bool insert);

    void mutex_acquire() {
#if ITLA_MUTEX_EN
        mutex_.acquire(osWaitForever);
#endif
    }

    void mutex_release() {
#if ITLA_MUTEX_EN
        mutex_.release();
#endif
    }
    uint32_t send_and_recv();
    uint32_t send_and_recv(const uint16_t cmdDelay_ms, const uint8_t retryTimes, bool clearRX=false);
    uint8_t command_[4];
    uint8_t response_[4];

    bool _ITLA_FW_START;
    uint32_t _baud_rate;
    bool fw_dld_turn_on_flag;
};



}  // namespace itla
}  // namespace oc

extern oc::itla::ITLA itla;
