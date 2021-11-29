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

/**
 * @brief PCAL6416, the external IO expander.
 *
 * MCU-MAIN I2C1, multiplexed with LTC3884.
 *
 */

#pragma once

#include "mcu_i2c.h"
#include "util_debug.h"

namespace bd {
namespace aio {

using F32 = float;
using F64 = double;
using U32 = uint32_t;
using U16 = uint16_t;

class AD527X {
  public:
    AD527X(mcu::i2c::I2C_BasicMaster &, utils::rtos::mutex &, uint8_t, bool, float);

    void dval(uint16_t dval) {
        rdac(dval);
    }

    uint16_t dval(void) {
        return rdac();
    }

    float aval(void) {
        uint16_t r = rdac();
        return ( (float)r / (float)getResolution()) * _resistance;
    }

    void aval(float val) {
        uint16_t r = (uint16_t)((val / _resistance) * (float)getResolution());
        if (val > _resistance) {
            // utils::debug::printf("5272 aval() overflow, r=%d, av=%10.3f, _resistance=%10.3f, getResolution()=%10.3f \n", r, av, _resistance, (float)getResolution()); 
        }
        rdac(r);
    }

  private:
    mcu::i2c::I2C_BasicMaster &_i2cm;
    utils::rtos::mutex &_mutex;
    uint8_t _dev_addr;
    void cmd_tx(uint16_t cmd);
    bool isAD5274() { return _is_5274; };
    uint16_t getResolution() { return isAD5274() ? 0xff : 0x3ff; }; // AD5274 -> 255, AD5272 -> 1023

    bool _is_5274;
    float _resistance;
    void rdac(uint16_t rdacVal);
    uint16_t rdac(void);

  protected:
    static constexpr U32 COMMAND_WRITE_RDAC = 0b0001;
    static constexpr U32 COMMAND_READ_RDAC = 0b0010;
};

} // namespace aio
} // namespace bd
#if defined(MCU_MAIN)
extern bd::aio::AD527X ad5272;
#elif defined(MCU_ABC)
extern bd::aio::AD527X ad5274;
#endif
