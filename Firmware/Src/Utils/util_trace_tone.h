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
#include "app_vio.h"

namespace utils {
namespace ctrl {

class TraceTone : public utils::PID, public utils::ActiveObject {
  constexpr static int FINE_TUNE_PERIOD = 100;
  constexpr static int COARSE_TUNE_PERIOD = 100;

  public:
    virtual float x(void) override;
    virtual void y(float) override;
    virtual float y(void) override;

    int period(void) { return _period; }
    void period(int p) { _period = p; }

    void spin(void);
    
    TraceTone();
    ~TraceTone() = default;
    
    // enum { COARSE_STAGE = 0, FINE_STAGE = 1 };
    // int stage() { return _stage; }
    // void stage(int s) { _stage = s; }

  protected:
    static const uint16_t DAC_FULL_SCALE = 0xFFF; // 4095 / 2.5V    
    static constexpr float VREF = 2.5f;
    static constexpr float VOLTAGE_NEUTRAL = VREF / 2.0f;

  private:
    app::vio::AIN _ac_adc; // MPD_AC_ADC
    app::vio::AIN _dc_adc; // MPD_DC_ADC
    app::vio::AOUT _dac;
    float _value;
    int _period;
    static constexpr int TRACE_STACKSIZE = 2 * 256;    
};

}   // namespace ctrl
} // namespace utils

extern utils::ctrl::TraceTone trace_tone;