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
 * @brief LTC3884, Dual Output PolyPhase Step-Down Controller.
 *
 * MCU-MAIN, I2C1, multiplexed with PCAL6416, the external IO Expander.
 * to control VDD of DSP.
 *
 */

#pragma once

#include "mcu_i2c.h"
#include "util_clock.h"

namespace bd {
namespace dsp {

class LTC3884 {
  public:
    LTC3884(mcu::i2c::I2C_BasicMaster &, utils::rtos::mutex &, uint16_t);

    void linear_5s_11s(uint16_t val, int &mantissa, int &exponent);

    void mfr_id(void);
    void mfr_spec_id(void);
    void mfr_model(void);
    uint8_t mfr_common(void);

    uint8_t read_byte(const uint8_t reg);
    void write_byte(const uint8_t reg, const uint8_t val);
    // int write_byte_withcheck(const uint8_t reg, const uint8_t val);
    uint16_t read_word(const uint8_t reg);
    void write_word(const uint8_t reg, const uint16_t val);

    void Initialize();

    float temperature();
    
    uint16_t vout_val; // dac

    inline uint16_t get_dac_by_mv(float mv) {
      return (uint16_t)(mv * 0x1000 / 1000);
    }

    inline float get_mv_by_dac(uint16_t dac) {
      return (float)(dac * 1000) / 4096.0f;
    }
    static constexpr int RD_SHIFT = 0;
    static const uint8_t VOUT_COMMAND = 0x21;
    static const uint8_t VOUT_MAX = 0x24;
    static const uint8_t VIN_ON = 0x35;
    static const uint8_t VIN_OFF = 0x36;
    static const uint8_t VOUT_OV_FAULT_LIMIT = 0x40; // over voltage
    static const uint8_t VOUT_UV_FAULT_RESPONSE = 0x45; // under voltage
    static const uint8_t IOUT_OC_FAULT_RESPONSE = 0x47; // overcurrent
    static const uint8_t OT_FAULT_RESPONSE = 0x50; // over temperature
    static const uint8_t UT_FAULT_RESPONSE = 0x54; // under temperature
    static const uint8_t VIN_UV_WARN_LIMIT = 0x58; // under voltage
    static const uint8_t MFR_FAULT_RESPONSE = 0xd5;
    static const uint8_t FREQUENCY_SWITCH = 0x33;
    static const uint8_t IOUT_CAL_GAIN = 0x38;
    static const uint8_t UT_FAULT_LIMIT = 0x53;
    static const uint8_t MFR_PWM_MODE = 0xd4;

    static const uint8_t MFR_CONFIG_ALL = 0xd1;
    static const uint8_t MFR_PWM_COMP = 0xd3;
    static const uint8_t MFR_PWM_CONFIG = 0xf5;

    static const uint8_t READ_TEMPERATURE_2 = 0x8E; //Internal die junction temperature
    static const uint8_t MFR_COMMON = 0xef;
  private:
    mcu::i2c::I2C_BasicMaster &_i2cm;
    utils::rtos::mutex &_mutex;
    uint16_t _dev_addr;

    static constexpr int I2C_WAITTIME = 0; // in unit of us
    // void write_byte_withcheck(const uint8_t reg, const uint8_t val);  
    // void write_word_withcheck(const uint8_t reg, const uint16_t val); 
    void wait_idle(); 
    uint8_t read_byte_without_mutex(const uint8_t reg);
};

} // namespace dsp
} // namespace bd
extern bd::dsp::LTC3884 ltc3884;
