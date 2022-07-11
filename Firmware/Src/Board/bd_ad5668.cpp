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
#include "bd_AD5668.h"
#include "prj_common.h"
#include <cassert>
#include "app_vio.h"

namespace bd {
namespace aio {

const osMutexAttr_t AD5668_MUTEX_ATTR = {
    "AD5668",                                // human readable mutex name
    osMutexRecursive | osMutexPrioInherit, // attr_bits
    NULL,                                  // memory for control block
    0U                                     // size for control block
};

void AD5668::cmd_tx(uint32_t cmd) {
#if !HAS_5668
    return;
#endif
    uint8_t cmdBuf[4];
    cmdBuf[0] = cmd >> 24;
    cmdBuf[1] = (cmd >> 16) & 0xFF;
    cmdBuf[2] = (cmd >> 8) & 0xFF;
    cmdBuf[3] = cmd & 0xFF;
    // _cs.state(mcu::gpio::State::LOW);
    tx(cmdBuf, 4);
    // _cs.state(mcu::gpio::State::HIGH);
}

void AD5668::aval(int channel, float vol) { // set dac as voltage
    mutex_.acquire(osWaitForever);
    assert(channel >= 0 && channel < 8);
    _avals[channel] = vol;
    uint16_t dacVal = (vol / AD5668VREF) * 0xFFFF;
    _dvals[channel] = dacVal;
    dval(channel, dacVal);
    mutex_.release();
}

void AD5668::dval(int channel, uint16_t dacVal) { // set dac as dac value
    mutex_.acquire(osWaitForever);
    assert(channel >= 0 && channel < 8);
    _dvals[channel] = dacVal;
    _avals[channel] = dacVal * 1.0 * AD5668VREF / 0xffff;
    uint32_t dacSet = (COMMAND_WRITE_UPDATE_DAC_N << 24) | (channel << 20) | (dacVal << 4);
    cmd_tx(dacSet);
    mutex_.release();
}

void AD5668::tx(const uint8_t *data, size_t len) {
    _cs.state(mcu::gpio::State::LOW);
    _spi.configure(BITM_SPI_CTL_CON | BITM_SPI_CTL_RXOF | BITM_SPI_CTL_ZEN | BITM_SPI_CTL_TIM |
                                          BITM_SPI_CTL_CPHA | BITM_SPI_CTL_SPIEN);  //CPOL=0,CPHA=1
    _spi.tx(data, len);
    _cs.state(mcu::gpio::State::HIGH);
}

void AD5668::rx(uint8_t *data, size_t len) {
    _cs.state(mcu::gpio::State::LOW);
    _spi.configure(BITM_SPI_CTL_CON | BITM_SPI_CTL_RXOF | BITM_SPI_CTL_ZEN | BITM_SPI_CTL_TIM |
                                          BITM_SPI_CTL_CPHA | BITM_SPI_CTL_SPIEN);  //CPOL=0,CPHA=1
    _spi.rx(data, len);
    _cs.state(mcu::gpio::State::HIGH);
}

AD5668::AD5668(mcu::spi::SPI_BasicMaster &spi, mcu::gpio::ID cs_id) 
:   _spi{spi}, 
    _cs{cs_id},
    mutex_{&AD5668_MUTEX_ATTR}

    { 
    #if HAS_MODULE_HITLESS
        if (a_cfp2::hitless_flag) return;
    #endif
        for (int i = 0; i < 8; i++) {
            _avals[i] = 0.0f;
            _dvals[i] = 0;
        }
    }

} // namespace aio
} // namespace bd