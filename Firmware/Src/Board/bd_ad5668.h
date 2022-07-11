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
 * @brief AD5592, 12-bits 8-channels ADC/DAC
 *
 * MCU_MAIN SPI0, multiplexed with S25FL064, the external FLASH.
 * to control ICR: GA_XI/XQ/YI/YQ, OA_XI/XQ/YI/YQ
 */

#include "mcu_gpio.h"
#include "mcu_spi.h"
#include "util_rtos.h"
#include <stdint.h>

namespace bd {
namespace aio {

using F32 = float;
using F64 = double;
using U32 = uint32_t;
using U16 = uint16_t;

class AD5668 {
  public:
    void aval(int, float);
    float aval(int ch) { return _avals[ch]; }
    void dval(int, uint16_t);
    uint16_t dval(int ch) { return _dvals[ch]; }

    AD5668(mcu::spi::SPI_BasicMaster &, mcu::gpio::ID);
    ~AD5668() = default;
    utils::rtos::mutex mutex_;

  protected:
    static constexpr F32 AD5668VREF = 2.5f;
    static constexpr U32 FULLSCALE = 0xFFFF;
    static constexpr U32 COMMAND_WRITE_UPDATE_DAC_N = 0b0011;

  private:
    mcu::spi::SPI_BasicMaster &_spi;
    mcu::gpio::Pin _cs;
    uint16_t _dvals[8];
    float _avals[8];

    void cmd_tx(uint32_t cmd);
    void tx(const uint8_t *data, size_t len);
    void rx(uint8_t *data, size_t len);
};

} // namespace aio
} // namespace bd


extern bd::aio::AD5668 ad5668;