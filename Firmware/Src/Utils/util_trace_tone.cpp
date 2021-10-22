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
#include <arm_math.h>
#include "bd_s25fl064.h"
#include "ec_dsp.h"
#include "ec_dsp_canopus.h"
#include "ec_dsp_deneb.h"
#include "oc_cdm.h"
#include "util_trace_tone.h"
#include "util_clock.h"
#include "util_debug.h"
#include "util_imc.h"
#include "util_rtos.h"
#include "app_msa.h"
#include "app_vio.h"
#include "app_ddm.h"


namespace utils {
namespace ctrl {

float TraceTone::x(void) {
#if TRACE_TONE_EN
    if(sys_ddm.ddm_other_inram.mi_target > 5)
        return 100.0f * (sys_ddm.ddm_other_inram.mi_coeff_k_10 * _ac_adc.aval() / _dc_adc.aval() + sys_ddm.ddm_other_inram.mi_coeff_b_10);
    else
        return 100.0f * (sys_ddm.ddm_other_inram.mi_coeff_k_5 * _ac_adc.aval() / _dc_adc.aval() + sys_ddm.ddm_other_inram.mi_coeff_b_5);
#else
    return 100.0f * _ac_adc.aval() / _dc_adc.aval(); // eMI
    // return -0.0247 * _ac_adc.aval() / _dc_adc.aval() + 5.244; // 16QAM-ps, 5%
#endif
}

void TraceTone::y(float delta) {
    int output = (int)(y() - delta);
    if (output < 0.0f) {
        output = 0;
    } else if (output > 1023) {
        output = 1023;
    }
    _dac.dval(output);
    float diff = x() - target();
    if (fabs(diff) / target() < 0.05) {
        // sys_msa.internal_write_bit(0x90B7, 1, 1);
    }
    else {
        // sys_msa.internal_write_bit(0x90B7, 1, 0);
    }
    // sys_msa.internal_write_bits(0x9072, 0x3ff, output);     
}

float TraceTone::y(void) {
    return _dac.dval();
}

void TraceTone::spin(void) {
    while (true) {
        // utils::rtos::delay_until(_period); //delay_until() cause Task switching error
        utils::rtos::delay(_period);
        service();
    }
}

TraceTone::TraceTone()
    : utils::ActiveObject{"TraceTone", osPriorityBelowNormal, TRACE_STACKSIZE},
      PID(),
      _ac_adc{app::vio::AIN::ID::TX_MPD_AC_ADC},
      _dc_adc{app::vio::AIN::ID::TX_MPD_DC_ADC},
      _dac{app::vio::AOUT::ID::TRACE_R} {

    _period = COARSE_TUNE_PERIOD;
    _dac.dval(0);
    gain(-10.0, 0.0, 0.0);
    integral_range(-0.0, 0.0);
    // _stage = COARSE_STAGE;
}

}   // namespace ctrl
}   // namespace utils

