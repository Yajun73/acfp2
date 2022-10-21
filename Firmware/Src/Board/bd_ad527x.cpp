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
#include "prj_common.h"
#include "bd_ad527x.h"
#include "util_clock.h"
#include "util_debug.h"

#if defined(MCU_MAIN)
#include "util_fsm.h"
#include "util_log.h"
#endif

namespace bd {
namespace aio {

AD527X::AD527X(mcu::i2c::I2C_BasicMaster &i2cm, utils::rtos::mutex &mutex, uint8_t addr, bool is_5274, float resistance)
    : _i2cm{i2cm}, _mutex{mutex}, _dev_addr{addr}, _is_5274{is_5274}, _resistance{resistance} {}

void AD527X::cmd_tx(uint16_t cmd) {
    // _mutex.acquire(osWaitForever);
    uint8_t retry_times = 0;
    uint8_t buf[2] = {0};
    buf[0] = cmd >> 8;
    buf[1] = cmd & 0xFF;

    while(mcu::i2c::I2C_RETURN_OK != _i2cm.tx(_dev_addr, buf, 2)){
        if(retry_times >= mcu::i2c::I2C_CHIP_TRY_COUNT){
            // _mutex.release();
// #if HAS_LOGGER
//             logger.log_OTHER(utils::log::OTHER_ID::OTHER_TYPE_AD527X_TX, 0, cmd);
// #endif
// #if defined(MCU_MAIN)
//             task_fsm.goto_fault();
// #endif // MCU_MAIN
            return;
        }
        retry_times ++;
    }
    // _mutex.release();
}

void AD527X::rdac(uint16_t rdacVal) {
#if !HAS_527x
    return;
#endif
    _mutex.acquire(osWaitForever);
    rdacVal = rdacVal <= getResolution()? rdacVal: getResolution();
    // if (rdacVal <= getResolution()) {
        uint16_t enRdacUpdate = 0x1C03;
        cmd_tx(enRdacUpdate);
        uint16_t writeRdacCmd = (COMMAND_WRITE_RDAC << 10) | (rdacVal << (isAD5274() ? 2 : 0));
        cmd_tx(writeRdacCmd);
    // }
    _mutex.release();
}

uint16_t AD527X::rdac(void) {
#if !HAS_527x
    return 0;
#endif
    _mutex.acquire(osWaitForever);
    uint16_t readRdacCmd = COMMAND_READ_RDAC << 10;
    cmd_tx(readRdacCmd);
    // sys_hrc.wait_us(200);
    uint8_t retry_times = 0;
    uint8_t buf[2] = {0};
    
    // _i2cm.rx(_dev_addr, buf, 2);
    while(mcu::i2c::I2C_RETURN_OK != _i2cm.rx(_dev_addr, buf, 2)){
        if(retry_times>=mcu::i2c::I2C_CHIP_TRY_COUNT){
            _mutex.release();
// #if defined(MCU_MAIN)
//             task_fsm.goto_fault();
// #endif
            return 0xffff;
        }
        retry_times ++;
    }
    uint16_t res = 0;
    res = (buf[0] << 8) | buf[1];
    res = (res >> (isAD5274() ? 2 : 0)) & getResolution(); 

    if (127 != res) {
        buf[0] = 0x5a;
    }
    _mutex.release();
    return res;
}

} // namespace aio
} // namespace bd
