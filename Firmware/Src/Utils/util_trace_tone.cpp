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

