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
#include "util_pid.h"
#include "app_vio.h"

namespace utils {
namespace ctrl {

class APC : public utils::PID, public utils::ActiveObject {
  constexpr static int FINE_TUNE_PERIOD = 100;
  constexpr static int COARSE_TUNE_PERIOD = 20;
  
  public:
    virtual float x(void) override;
    virtual void y(float) override;
    virtual float y(void) override;
    
    virtual void active(bool state) override;
    virtual bool active(void) { return utils::PID::active(); }
    virtual void target(float value);
    virtual float target(void) { return utils::PID::target(); }


    int period(void) { return _period; }
    void period(int p) { _period = p; }

    void spin(void);
    bool isSteady();

    APC();
    ~APC() = default;

    enum { COARSE_STAGE = 0, FINE_STAGE = 1 };
    int stage() { return _stage; }
    void stage(int s) { _stage = s; }
    uint16_t breath_ticks(void) { return _breath_ticks; }

  protected:
    static const uint16_t DAC_FULL_SCALE = 0xFFF; // 4095 / 2.5V    
    static constexpr float VREF = 2.5f;
    static constexpr float VOLTAGE_NEUTRAL = VREF / 2.0f;

  private:
    app::vio::AIN _adc;
    app::vio::AOUT _dac;
    float _value;
    int _period;
    float _last_y;

    int _stage;
    int _stage_cnt;    
    bool ultra_low_output_flag;
    #ifdef DEBUG
    uint64_t _start_ticks;
    #endif
    static constexpr int APC_STACKSIZE = 5 * 256;
    uint16_t _breath_ticks = 0;
};

class APC_SOA : public utils::PID, public utils::ActiveObject {
  constexpr static int FINE_TUNE_PERIOD = 500;
  constexpr static int COARSE_TUNE_PERIOD = 250;
  
  public:
    virtual float x(void) override;
    virtual void y(float) override;
    virtual float y(void) override;
    
    virtual void active(bool state) override;
    virtual bool active(void) { return utils::PID::active(); }
    virtual void target(float value);
    virtual float target(void) { return utils::PID::target(); }


    int period(void) { return _period; }
    void period(int p) { _period = p; }

    void spin(void);
    bool isSteady();

    APC_SOA();
    ~APC_SOA() = default;

    enum { COARSE_STAGE = 0, FINE_STAGE = 1 };
    int stage() { return _stage; }
    void stage(int s) { _stage = s; }
    uint16_t breath_ticks(void) { return _breath_ticks; }
    static constexpr float DEFAULT_ATT_TARGET = 0.2f;
    app::vio::AOUT _dac_voa;
    app::vio::AOUT _dac_soa;
    
  protected:
    static const uint16_t DAC_FULL_SCALE = 0xFFF; // 4095 / 2.5V    
    static constexpr float VREF = 2.5f;
    static constexpr float VOLTAGE_NEUTRAL = VREF / 2.0f;

  private:


    float _last_y;

    int _period;

    int _stage;
    int _stage_cnt;    

    #ifdef DEBUG
    uint64_t _start_ticks;
    #endif
    static constexpr int APC_SOA_STACKSIZE = 5 * 256;
    uint16_t _breath_ticks = 0;
};


}   // namespace ctrl
}   // namespace utils

extern utils::ctrl::APC apc;
extern utils::ctrl::APC_SOA apc_soa;