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
#include "app_msa.h"
#include "app_ddm.h"
#include "app_vio.h"
#include "bd_s25fl064.h"
#include "ec_dsp.h"
#include "ec_dsp_canopus.h"
#include "ec_dsp_deneb.h"
#include "oc_cdm.h"
#include "util_clock.h"
#include "util_debug.h"
#include "util_imc.h"
#include "util_rtos.h"
#include "util_pid.h"
#include "util_apc.h"
#include <arm_math.h>

namespace utils {
namespace ctrl {


void APC::active(bool state) {
    if (state == active()) { 
        return;
    }
    if (state && sys_msa.is_TX_DISs()) { 
        return;
    }
    _stage = COARSE_STAGE;
    period(state ? COARSE_TUNE_PERIOD : FINE_TUNE_PERIOD);
    app::msa::MSA::internal_write_bit(0x9008, 5, 0);    
    app::msa::MSA::internal_write(0x907b, state ? 1 : 0);
    utils::PID::active(state);
    #ifdef DEBUG
    _start_ticks = sys_hrc.current();
    #endif
}

void APC::target(float value) {
    float output = sys_ddm.get_voa_by_target(value);
    // _dac.aval(output); 
    if (!sys_msa.is_TX_DISs()) _dac.aval(output);     
    utils::PID::target(value);
    #ifdef DEBUG
    _start_ticks = sys_hrc.current();
    #endif
}

float APC::x(void) {
    return sys_ddm.getDDMTxPower();
}

void APC::y(float pid_out) {
    static int i;
    float diff = target()- x();
    // app::msa::MSA::internal_write_float(0x9306, diff, pdBIG_ENDIAN); //monitor
    if (FINE_STAGE == _stage) {
        if (fabs(diff) > 0.3f) {
            _stage_cnt++;
            if (_stage_cnt >= 4) {
                _stage = COARSE_STAGE;
                period(COARSE_TUNE_PERIOD);
                app::msa::MSA::internal_write_bit(0x9008, 5, 0);
                _stage_cnt = 0;
                #ifdef DEBUG
                utils::debug::printf("APC COARSE_STAGE \n");
                _start_ticks = sys_hrc.current();
                #endif
            } 
        } else {
            _stage_cnt = 0;
        }
    } else {
        if (fabs(diff) <= 0.3f) {
            _stage_cnt++;
            if (_stage_cnt >= 4) {
                _stage = FINE_STAGE;
                period(FINE_TUNE_PERIOD);                
                app::msa::MSA::internal_write_bit(0x9008, 5, 1);    
                _stage_cnt = 0;
                #ifdef DEBUG
                uint64_t current;
                current = sys_hrc.current();
                utils::debug::printf("APC FINE_STAGE,s=%10.5f\n", (float)((current - _start_ticks) / (float)utils::clock::hrc::TICKS_PER_S));
                #endif
            }
        } else {
            _stage_cnt = 0;
        }                
    }
    auto output = y() - pid_out;
    if (output < 0.0f) {
        output = 0.0f;
    } else if (output > 7.0f) {
        output = 7.0f;
    }
    // app::msa::MSA::internal_write(0x9308, (uint16_t)(output*1000)); //monitor
    if (active() && !sys_msa.is_TX_DISs()) {
        _dac.aval(output); 
    }    
}
float APC::y(void) {
    return _dac.aval();
}

void APC::spin(void) {

    while (true) {
        utils::rtos::delay(_period);
        // utils::rtos::delay_until(_period); //delay_until() cause Task switching error
        // service();
        service_incremental();
    }
}

bool APC::isSteady() {
    return _stage == FINE_STAGE;
}

APC::APC()
    : utils::ActiveObject{"APC", osPriorityHigh, APC_STACKSIZE},
      PID(),
      _period{COARSE_TUNE_PERIOD}, // 20
      _adc{app::vio::AIN::ID::TX_MPD_DC_ADC},
      _dac{app::vio::AOUT::ID::TX_VOA_DAC} {
    y(0.0f);
    // gain(0.05, 0.0, 0.0);
    // gain(0.03, 0.0, 0.0);
    gain(0.025, 0.015, 0.0);
    integral_range(-100.0, 100.0);
    _stage = COARSE_STAGE;
}

}   // namespace ctrl
} // namespace utils
