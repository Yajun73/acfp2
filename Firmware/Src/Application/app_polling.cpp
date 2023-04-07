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
#include <cassert>
#include <cmath>
#include <cstring>
#include <debugio.h>
#include "ADuCM410.h"
#include "FreeRTOS.h"
#include "DioLib.h"
#include "FeeLib.h"
#include "IntLib.h"
#include "task.h"
#include "GptLib.h"

#include "app_vio.h"
#include "mcu_adc.h"
#include "mcu_dac.h"
#include "mcu_flash.h"
#include "mcu_i2c.h"
#include "bd_ad527x.h"
#include "util_crc.h"
#include "util_version.h"
#include "util_clock.h"
#include "util_debug.h"
#include "util_fsm.h"
#include "util_imc.h"
#include "util_rtos.h"

#if defined(MCU_MAIN) 
#include "app_ddm.h"
#include "app_debug.h"
#include "app_odcc.h"
#include "app_msa.h"
#include "app_dip.h"
#include "app_pm.h"
#include "app_polling.h"
#include "ec_dsp.h"
#include "ec_dsp_canopus.h"
#include "ec_dsp_deneb.h"
#include "oc_cdm.h"
#include "oc_itla.h"
#include "bd_ad5592.h"
#include "bd_s25fl064.h"
#include "bd_ltc3884.h"
#include "mcu_mdio.h"
#include "util_log.h"
#include "util_apc.h"
#include "util_trace_tone.h"
#elif defined(MCU_ABC)
#include "bd_cdmdrv.h"
#include "bd_ad5668.h"
#include "util_abc.h"
#endif

using namespace ec::dsp; // in order to solve register.cpp include m200.h

namespace app {
namespace msa {
#if TIMING_DEBUG
static uint64_t poll_ticks_used = 0;
static uint64_t pollslow_ticks_used = 0;
#endif
#if SIOP_CTRL_LOOP_EN

static bool VOA_FINE_FLAG = false;

void siop_check_VOA_flag(float siopDbm) {
    static float siopDbm_last = 0;
    static uint16_t VOA_CNT = 0;
    if (abs(siopDbm - siopDbm_last) < 0.2) {
        if (!VOA_FINE_FLAG) {
            if (VOA_CNT < 0xffff) {
                VOA_CNT++;
            }
            if (VOA_CNT == 1) {
                VOA_FINE_FLAG = true;
            }
        }
    } else {
        VOA_CNT = 0; // over
    }
    siopDbm_last = siopDbm;
}

void siop_ctrl_loop() {
    icr_pi_ctrl_loop();
    if (isnan(sys_ddm.ddm_other_inram.rxvoa_att[0])) { // if siop parameters does not exists in config table
        return;
    }
    static float ATT_NOW = 0, ATT_STEP, DDMSiop;
    // app::vio::AIN GA_XI(app::vio::AIN::ID::GA_XI);
    float ga_aver_aval = sys_ddm.get_ga_average();
    if (ga_aver_aval < sys_ddm.ddm_other_inram.tia_ga_min) {
        ATT_NOW = sys_ddm.ddm_other_inram.rxvoa_att[0];
    } else if (ga_aver_aval > sys_ddm.ddm_other_inram.tia_ga_max) {
        ATT_NOW = sys_ddm.ddm_other_inram.rxvoa_att[6];
    } else {
        DDMSiop = sys_ddm.siopCal();
        int8_t sign;
        sign = (sys_ddm.ddm_other_inram.rxvoa_siop_target - DDMSiop) > 0 ? 1 : -1;
        if (abs(sys_ddm.ddm_other_inram.rxvoa_siop_target - DDMSiop) < 2) {
            if (VOA_FINE_FLAG) {
                ATT_STEP = DDMSiop - sys_ddm.ddm_other_inram.rxvoa_siop_target;
                VOA_FINE_FLAG = false;
            } else {
                ATT_STEP = 0;
            }
        } else if (abs(sys_ddm.ddm_other_inram.rxvoa_siop_target - DDMSiop) < 4) {
            ATT_STEP = -0.5 * sign;
        } else if (abs(sys_ddm.ddm_other_inram.rxvoa_siop_target - DDMSiop) > 8) {
            ATT_STEP = -5 * sign;
        } else {
            ATT_STEP = -2 * sign;
        }
        ATT_NOW = ATT_NOW + ATT_STEP;
        if (ATT_NOW > sys_ddm.ddm_other_inram.rxvoa_att[0]) {
            ATT_NOW = sys_ddm.ddm_other_inram.rxvoa_att[0];
        } else if (ATT_NOW < sys_ddm.ddm_other_inram.rxvoa_att[6]) {
            ATT_NOW = sys_ddm.ddm_other_inram.rxvoa_att[6];
        }
    }

    float rx_power = sys_ddm.DDMRxPower();
    if (rx_power < sys_ddm.ddm_other_inram.rxvoa_siop_target) {
        ATT_NOW = sys_ddm.ddm_other_inram.rxvoa_att[6];
    }

    app::vio::AOUT rx_voa(app::vio::AOUT::ID::RX_VOA_DAC);
    rx_voa.aval(att_fun(ATT_NOW));
    // float rx_voa_v = sys_ddm.linear_n(sys_ddm.ddm_other_inram.rxvoa_att, sys_ddm.ddm_other_inram.rxvoa_vol, ATT_NOW, 7, 7, 1);
    sys_ddm.siopCal_delta = ATT_NOW;
}

float att_fun(float Att) {
    float VolCalc;
    float x[7] = {sys_ddm.ddm_other_inram.rxvoa_att[6], sys_ddm.ddm_other_inram.rxvoa_att[5], sys_ddm.ddm_other_inram.rxvoa_att[4], sys_ddm.ddm_other_inram.rxvoa_att[3], sys_ddm.ddm_other_inram.rxvoa_att[2], sys_ddm.ddm_other_inram.rxvoa_att[1], sys_ddm.ddm_other_inram.rxvoa_att[0]};
    float y[7] = {sys_ddm.ddm_other_inram.rxvoa_vol[6], sys_ddm.ddm_other_inram.rxvoa_vol[5], sys_ddm.ddm_other_inram.rxvoa_vol[4], sys_ddm.ddm_other_inram.rxvoa_vol[3], sys_ddm.ddm_other_inram.rxvoa_vol[2], sys_ddm.ddm_other_inram.rxvoa_vol[1], sys_ddm.ddm_other_inram.rxvoa_vol[0]};
    VolCalc = linear(x, y, Att);
    if (VolCalc > sys_ddm.ddm_other_inram.rxvoa_vol[6]) {
        VolCalc = sys_ddm.ddm_other_inram.rxvoa_vol[6];
    } else if (VolCalc < sys_ddm.ddm_other_inram.rxvoa_vol[0]) {
        VolCalc = sys_ddm.ddm_other_inram.rxvoa_vol[0];
    }
    return VolCalc;
}

float linear(float *x, float *y, float input) {
    float output;
    int i;
    if (input > x[6])
        output = y[6];
    else if (input < x[0])
        output = y[0];
    else {
        for (i = 0; i < 6; i++) {
            if (x[i] <= input && x[i + 1] >= input) {
                output = y[i] + (y[i + 1] - y[i]) * (input - x[i]) / (x[i + 1] - x[i]);
                break;
            }
        }
    }
    return output;
}

void icr_pi_ctrl_loop() {
    if (MSA::DISABLE_DDM_ICR_PI_LOOP()) {
        return;
    }
    app::vio::AIN pi[4] = {
        app::vio::AIN(app::vio::AIN::ID::PI_XI), 
        app::vio::AIN(app::vio::AIN::ID::PI_XQ), 
        app::vio::AIN(app::vio::AIN::ID::PI_YI), 
        app::vio::AIN(app::vio::AIN::ID::PI_YQ)
    };
    // float icr_pi_target[4] ={
    //     sys_ddm.ddm_other_inram.tia_peaking_xi,
    //     sys_ddm.ddm_other_inram.tia_peaking_xq,
    //     sys_ddm.ddm_other_inram.tia_peaking_yi,
    //     sys_ddm.ddm_other_inram.tia_peaking_yq
    // };
    sys_ddm.icr_pi_target_dval[0] = AVAL2DVAL(sys_ddm.ddm_other_inram.tia_peaking_xi);
    sys_ddm.icr_pi_target_dval[1] = AVAL2DVAL(sys_ddm.ddm_other_inram.tia_peaking_xq);
    sys_ddm.icr_pi_target_dval[2] = AVAL2DVAL(sys_ddm.ddm_other_inram.tia_peaking_yi);
    sys_ddm.icr_pi_target_dval[3] = AVAL2DVAL(sys_ddm.ddm_other_inram.tia_peaking_yq);

    app::vio::AOUT oa[4] = {
        app::vio::AOUT(app::vio::AOUT::ID::OA_XI),
        app::vio::AOUT(app::vio::AOUT::ID::OA_XQ),
        app::vio::AOUT(app::vio::AOUT::ID::OA_YI),
        app::vio::AOUT(app::vio::AOUT::ID::OA_YQ)
    };
    app::vio::AIN ga[4] = {
        app::vio::AIN(app::vio::AIN::ID::GA_XI), 
        app::vio::AIN(app::vio::AIN::ID::GA_XQ), 
        app::vio::AIN(app::vio::AIN::ID::GA_YI), 
        app::vio::AIN(app::vio::AIN::ID::GA_YQ)
    };
    uint16_t dsp_rms_current[4] = {0}; // 0: XI_vq, 1:XQ_vi, 2:YI_hq, 3:YQ_hi
    //get current dsp AGC RMS
    if( 1 == sys_ddm.ddm_other_inram.en_rms_loop_ctrl) {
        if (!ec::dsp::dsp_is_ready()) {
            return;
        }
        if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
            const uint8_t average_times = 4;
            uint8_t sample_count = 0;
            canopus::IPHI_GetLineIngressAgcStatus_rsp_t buf;
            canopus::IPHI_GetLineIngressAgcStatus_rsp_t *rsp;
            for (uint8_t i=0; i < average_times; i++) {
                rsp = dsp_canopus.GetLineIngressAgcStatus((canopus::IPHI_GetLineIngressAgcStatus_rsp_t *)&buf);
                if(NULL != rsp) {
                    dsp_rms_current[0] += rsp->amplitude_vq;
                    dsp_rms_current[1] += rsp->amplitude_vi;
                    dsp_rms_current[2] += rsp->amplitude_hq;
                    dsp_rms_current[3] += rsp->amplitude_hi;
                    sample_count ++;
                    // utils::rtos::delay(DSP_DELAY_MS) //dsp delay or not
                }
            }
            if (0 != sample_count) {
                for (uint8_t lane = 0; lane < 4; lane++) {
                    dsp_rms_current[lane] /= sample_count;
                }
            } else {
                return;  //dsp api error
            }
        }
    }

    for (uint8_t lane = 0; lane < 4; lane++) {
        float ga_aval = ga[lane].aval();
        // sys_msa.internal_write(0x9203 + lane, (uint16_t)(pi[lane].aval()*1000));
        // sys_msa.internal_write(0x9207 + lane, (uint16_t)(ga_aval*1000));
        // sys_msa.internal_write(0x920B + lane, (uint16_t)(oa[lane].aval()*1000));
        if (ga_aval < sys_ddm.ddm_other_inram.tia_ga_min || ga_aval > sys_ddm.ddm_other_inram.tia_ga_max) {
            continue;
        }
        // float target_delta = pi[lane].aval() - icr_pi_target[lane];
        
        // if (fabs(target_delta) < 0.002f) { //0.005f
        //     continue;
        // }
        
        int16_t target_delta_dval = 0;
        if( 1 == sys_ddm.ddm_other_inram.en_rms_loop_ctrl) {
            target_delta_dval = dsp_rms_current[lane] - sys_ddm.ddm_other_inram.rms_target_dval[lane];
            if (abs(target_delta_dval) < sys_ddm.ddm_other_inram.rms_tar_dval_offset[lane]) { 
                continue;
            }
        } else {
            target_delta_dval = pi[lane].dval() - sys_ddm.icr_pi_target_dval[lane];
            if (abs(target_delta_dval) < AVAL2DVAL(0.001f)) { 
                continue;
            }
        }
        // float step = (target_delta > 0 ? -1 : 1) * 0.001f;
        int16_t step_dval = (target_delta_dval > 0 ? -1 : 1);
#ifdef DEBUG
        // utils::debug::printf("lane=%d, oa=%d, step=%d mv \n", lane, (int)(oa[lane].aval() * 1000), (int)(step * 1000));
#endif            
        // oa[lane].aval(oa[lane].aval() + step);
        oa[lane].dval(oa[lane].dval() + step_dval);
    }
}

#endif

#ifdef HAS_SOA_PW_CTRL_LOOP

void soa_pw_ctrl_loop() {
    app::vio::AIN soa_vol(app::vio::AIN::ID::SOA_VOL_ADC);
    app::vio::AIN soa_curr_adc(app::vio::AIN::ID::SOA_CURR_ADC);
    app::vio::AIN soa_pw_adc(app::vio::AIN::ID::SOA_PW_ADC);  
    app::vio::AOUT soa_curr_dac(app::vio::AOUT::ID::SOA_DAC); 
    app::vio::AOUT soa_pw_dac(app::vio::AOUT::ID::SOA_PW_DAC);

    // float soa_pw_target = soa_curr_adc.aval() * 0.3f + soa_vol.aval() + 0.25; 
    float soa_pw_target = soa_curr_dac.aval() * 0.3f + soa_vol.aval() + 0.25; 
    float deta = soa_pw_target - soa_pw_adc.aval();
    if(fabs(deta) < 0.05f) { //0.2~0.3
        return;
    }
    // float step = deta > 0? 0.02: -0.02;
    // soa_pw_dac.aval(soa_pw_dac.aval() + step);
    soa_pw_dac.aval(soa_pw_target);

}

#endif // HAS_SOA_PW_CTRL_LOOP

void check_alarm_siop(int16_t siop_0p01_dbm) { // unit: 0.01dbm
    if (isnan(sys_ddm.ddm_other_inram.siop_low_alarm)) { // if siop alarm threshold does not exist in config table
        return;
    }
    int16_t lowAlarmTh, highAlarmTh, lowWarningTh, highWarningTh;

    highAlarmTh = (int16_t)(sys_ddm.ddm_other_inram.siop_high_alarm * 100.0f);  //unit: 0.01dbm
    highWarningTh = (int16_t)(sys_ddm.ddm_other_inram.siop_high_warning * 100.0f);
    lowWarningTh = (int16_t)(sys_ddm.ddm_other_inram.siop_low_alarm * 100.0f);
    lowAlarmTh = (int16_t)(sys_ddm.ddm_other_inram.siop_low_alarm * 100.0f);

    handle_alarm_warning_int(siop_0p01_dbm, highAlarmTh, highWarningTh, lowWarningTh, lowAlarmTh,
                             0x9096, 3, 2, 1, 0,
                             0x9097, 3, 2, 1, 0);
}

void register_scan_fill() { // MSA registers need to scan fill value, such as power/Temp AD
    uint32_t ret;
    uint16_t temporary;
    static uint64_t lastTime = 0;
    static uint64_t lastTime1 = 0;
    float outputDBM;
    float outputMW;
    // vcc
    sys_msa.internal_write(0xB030, (uint16_t)(sys_ddm.getDDMVcc() * 1000.0f)); 
    if (task_fsm.is_faws_type_A_state()) {
        // Module Temperature
        static uint64_t last_time_check_alarm_module_temperature_a = 0;
        float period = (float)sys_msa.internal_read(0xd81B)/1000.0f;
        app::msa::call_every(&last_time_check_alarm_module_temperature_a, (float)sys_msa.internal_read(0xd81B)/1000.0f, check_alarm_module_temperature_a); 
    }

    if(task_fsm.is_faws_type_B_state() && !task_fsm.is_Fault()) {   
        // Module rx_power
        check_alarm_module_rx_power_b(); 
        // Laser RX POWER
        check_alarm_laser_rx_power_b();
        // BIAS Voltage 
        check_alarm_modulator_bias_b(); 
        // Laser TX/RX Temperature
        if (!itla.read_is_untrusted()) {
            uint32_t uInt32Value = itla.read(oc::itla::ITLA::CMD_CTEMP_R);
            if (itla.check_resp_valid(uInt32Value)) {
                uint16_t uInt16Value = uInt32Value & 0xffff;
                check_alarm_laser_tx_temperature_b(uInt16Value);
                check_alarm_laser_rx_temperature_b(uInt16Value);
            }
        }
        // Laser TEC DIODE CURRENT
        check_alarm_laser_rx_bias_current_b();
        // Laser Temperature
        itla.getCaseTemperatures();
        // sys_ddm.checkLaserTemperature(((int16_t)sys_msa.internal_read(0x904A)) / 256.0f); // monitor laser case temperature instead of laser TEC temperature B340
    
    } else {
        float floatValue = sys_ddm.DDMRxPower();
        sys_msa.internal_write(0xB4E0, (int16_t)(floatValue * 100));         // DDM RX Power, LSB=0.01dbm
        sys_msa.internal_write(0xB4F0, (int16_t)(floatValue * 100));  // average
        sys_msa.internal_write(0xB500, (int16_t)(floatValue * 100));  // minimum
        sys_msa.internal_write(0xB510, (int16_t)(floatValue * 100));  // maximum
        uint16_t uInt16Value = (uint16_t)(app::ddm::DDM::dbm2mw(floatValue) * 10000); // dbm -> 0.1uw
        sys_msa.internal_write(0xB350, (uint16_t)(uInt16Value));             // DDM RX Power, LSB = 0.1uw
    }

    if (task_fsm.is_faws_type_C_state()) {
        check_alarm_laser_tx_power_c();
    }

    //SIOP
    if (task_fsm.is_txOffOrAbove()) {
        // sys_msa.internal_write(0xB5CF, (int16_t)(sys_ddm.siopCal() * 100.0f));
        int16_t siop_0p01_dbm = (int16_t)(sys_ddm.siopCalTotal() * 100.0f); //unit: 0.01dbm
        sys_msa.internal_write(0xB5CF, siop_0p01_dbm);
        if (task_fsm.is_Ready()) {
            check_alarm_siop(siop_0p01_dbm);
        }
    } else {
        sys_msa.internal_write(0xB5CF, -40 * 100);
    }
    // Module TX/RX POWER
    // if (task_fsm.is_txOffOrAbove()) {
    //     // check_alarm_laser_tx_power_c(); //
        
    // }
    // BIAS Voltage by imc
    // if (task_fsm.is_TxOff() || task_fsm.is_Ready()) {
    //     check_alarm_modulator_bias_b();
    // }
    // ITLA 
//     if (task_fsm.is_txOffOrAbove()) {
//         // TX/RX Temperature
//         if (!itla.read_is_untrusted()) {
//             uint32_t uInt32Value = itla.read(oc::itla::ITLA::CMD_CTEMP_R);
//             if (uInt32Value == ITLA_RETURN_ERROR) {
// #ifdef DEBUG
//                 utils::debug::printf("CMD_CTEMP_R error \n");
// #endif
//             } else {
//                 uint16_t uInt16Value = uInt32Value & 0xffff;
//                 check_alarm_laser_tx_temperature_b(uInt16Value);
//                 check_alarm_laser_rx_temperature_b(uInt16Value);
//             }
//         }
//         // TEC DIODE CURRENT
//         check_alarm_laser_rx_bias_current_b();
//         // Laser Temperature
//         itla.getCaseTemperatures();
//         sys_ddm.checkLaserTemperature(((int16_t)sys_msa.internal_read(0x904A)) / 256.0f); // monitor laser case temperature instead of laser TEC temperature B340
//     }
}

void handle_alarm_warning_int(int16_t current_value, int16_t high_alarm, int16_t high_warn, int16_t low_warn, int16_t low_alarm,
                              uint16_t status_addr, uint8_t status_bit_high_alarm, uint8_t status_bit_high_warn, uint8_t status_bit_low_warn, uint8_t status_bit_low_alarm,
                              uint16_t latch_addr, uint8_t latch_bit_high_alarm, uint8_t latch_bit_high_warn, uint8_t latch_bit_low_warn, uint8_t latch_bit_low_alarm) {
    if (current_value > high_alarm) {
        MSA::set_status_latch_bit(status_addr, status_bit_high_alarm, latch_addr, latch_bit_high_alarm, 1, false);
    } else {
        MSA::internal_write_bit(status_addr, status_bit_high_alarm, 0);
        if (current_value > high_warn) {
            MSA::set_status_latch_bit(status_addr, status_bit_high_warn, latch_addr, latch_bit_high_warn, 1, false);
        } else {
            MSA::internal_write_bit(status_addr, status_bit_high_warn, 0);
        }
    }

    if (current_value < low_alarm) {
        MSA::set_status_latch_bit(status_addr, status_bit_low_alarm, latch_addr, latch_bit_low_alarm, 1, false);
    } else {
        MSA::internal_write_bit(status_addr, status_bit_low_alarm, 0);
        if (current_value < low_warn) {
            MSA::set_status_latch_bit(status_addr, status_bit_low_warn, latch_addr, latch_bit_low_warn, 1, false);
        } else {
            MSA::internal_write_bit(status_addr, status_bit_low_warn, 0);
        }
    }
}

/*
void handle_alarm_warning_uint(uint16_t current_value, uint16_t high_alarm, uint16_t high_warn, uint16_t low_warn, uint16_t low_alarm,
                               uint16_t status_addr, uint8_t status_bit_high_alarm, uint8_t status_bit_high_warn, uint8_t status_bit_low_warn, uint8_t status_bit_low_alarm,
                               uint16_t latch_addr, uint8_t latch_bit_high_alarm, uint8_t latch_bit_high_warn, uint8_t latch_bit_low_warn, uint8_t latch_bit_low_alarm) {
    if (current_value > high_alarm) {
        MSA::set_status_latch_bit(status_addr, status_bit_high_alarm, latch_addr, latch_bit_high_alarm, 1, false);
    } else {
        MSA::internal_write_bit(status_addr, status_bit_high_alarm, 0);
        if (current_value > high_warn) {
            MSA::set_status_latch_bit(status_addr, status_bit_high_warn, latch_addr, latch_bit_high_warn, 1, false);
        } else {
            MSA::internal_write_bit(status_addr, status_bit_high_warn, 0);
        }
    }

    if (current_value < low_alarm) {
        MSA::set_status_latch_bit(status_addr, status_bit_low_alarm, latch_addr, latch_bit_low_alarm, 1, false);
    } else {
        MSA::internal_write_bit(status_addr, status_bit_low_alarm, 0);
        if (current_value < low_warn) {
            MSA::set_status_latch_bit(status_addr, status_bit_low_warn, latch_addr, latch_bit_low_warn, 1, false);
        } else {
            MSA::internal_write_bit(status_addr, status_bit_low_warn, 0);
        }
    }
}
*/

void handle_alarm_warning_uint_high(uint16_t current_value, uint16_t high_alarm, uint16_t high_warn, uint16_t low_warn, uint16_t low_alarm,
                               uint16_t status_addr, uint8_t status_bit_high_alarm, uint8_t status_bit_high_warn, uint8_t status_bit_low_warn, uint8_t status_bit_low_alarm,
                               uint16_t latch_addr, uint8_t latch_bit_high_alarm, uint8_t latch_bit_high_warn, uint8_t latch_bit_low_warn, uint8_t latch_bit_low_alarm) {
    if (current_value > high_alarm) {
        MSA::set_status_latch_bit(status_addr, status_bit_high_alarm, latch_addr, latch_bit_high_alarm, 1, false);
    } else {
        MSA::internal_write_bit(status_addr, status_bit_high_alarm, 0);
        if (current_value > high_warn) {
            MSA::set_status_latch_bit(status_addr, status_bit_high_warn, latch_addr, latch_bit_high_warn, 1, false);
        } else {
            MSA::internal_write_bit(status_addr, status_bit_high_warn, 0);
        }
    }
}

void handle_alarm_warning_uint_low(uint16_t current_value, uint16_t high_alarm, uint16_t high_warn, uint16_t low_warn, uint16_t low_alarm,
                               uint16_t status_addr, uint8_t status_bit_high_alarm, uint8_t status_bit_high_warn, uint8_t status_bit_low_warn, uint8_t status_bit_low_alarm,
                               uint16_t latch_addr, uint8_t latch_bit_high_alarm, uint8_t latch_bit_high_warn, uint8_t latch_bit_low_warn, uint8_t latch_bit_low_alarm) {
    if (current_value < low_alarm) {
        MSA::set_status_latch_bit(status_addr, status_bit_low_alarm, latch_addr, latch_bit_low_alarm, 1, false);
    } else {
        MSA::internal_write_bit(status_addr, status_bit_low_alarm, 0);
        if (current_value < low_warn) {
            MSA::set_status_latch_bit(status_addr, status_bit_low_warn, latch_addr, latch_bit_low_warn, 1, false);
        } else {
            MSA::internal_write_bit(status_addr, status_bit_low_warn, 0);
        }
    }
}

void handle_alarm_warning_uint(uint16_t current_value, uint16_t high_alarm, uint16_t high_warn, uint16_t low_warn, uint16_t low_alarm,
                               uint16_t status_addr, uint8_t status_bit_high_alarm, uint8_t status_bit_high_warn, uint8_t status_bit_low_warn, uint8_t status_bit_low_alarm,
                               uint16_t latch_addr, uint8_t latch_bit_high_alarm, uint8_t latch_bit_high_warn, uint8_t latch_bit_low_warn, uint8_t latch_bit_low_alarm) {
    handle_alarm_warning_uint_high(current_value, high_alarm, high_warn, low_warn, low_alarm,
        status_addr, status_bit_high_alarm, status_bit_high_warn, status_bit_low_warn, status_bit_low_alarm,
        latch_addr, latch_bit_high_alarm, latch_bit_high_warn, latch_bit_low_warn, latch_bit_low_alarm);
    handle_alarm_warning_uint_low(current_value, high_alarm, high_warn, low_warn, low_alarm,
        status_addr, status_bit_high_alarm, status_bit_high_warn, status_bit_low_warn, status_bit_low_alarm,
        latch_addr, latch_bit_high_alarm, latch_bit_high_warn, latch_bit_low_warn, latch_bit_low_alarm);
}
//TX Power TX_MPD
void check_alarm_laser_tx_power_c() {
    int16_t lowAlarmTh, highAlarmTh, lowWarningTh, highWarningTh;
    int16_t int16Value;

    highAlarmTh = (int16_t)MSA::read_nvr_word(0x80b0);
    highWarningTh = (int16_t)MSA::read_nvr_word(0x80b2);
    lowWarningTh = (int16_t)MSA::read_nvr_word(0x80b4);
    lowAlarmTh = (int16_t)MSA::read_nvr_word(0x80b6);

    int16Value = (int16_t)(sys_ddm.getDDMTxPower() * 100);
    handle_alarm_warning_int(int16Value, highAlarmTh, highWarningTh, lowWarningTh, lowAlarmTh,
                             0xB180, 11, 10, 9, 8,
                             0xB1B0, 11, 10, 9, 8);
}

void check_alarm_laser_tx_temperature_b(uint16_t uInt16Value) {
    int16_t lowAlarmTh, highAlarmTh, lowWarningTh, highWarningTh;
    int16_t int16Value;
    // uint32_t uInt32Value;

    highAlarmTh = (int16_t)MSA::read_nvr_word(0x80b8); // LSB = 1/256 C
    highWarningTh = (int16_t)MSA::read_nvr_word(0x80ba);
    lowWarningTh = (int16_t)MSA::read_nvr_word(0x80bc);
    lowAlarmTh = (int16_t)MSA::read_nvr_word(0x80be);

    int16Value = (((int16_t)uInt16Value) * 256) / 100;
    if (int16Value == 0)
        return;                                 // workaround, read B340 is 0 at low temperature test enviroment reported by pinfan ?
    sys_msa.internal_write(0xB340, int16Value); // LSB = 1/256 C
    sys_msa.internal_write(0xB380, int16Value); // RX Laser temp AD resolution 1/256 Celsius degree
    // #if HAS_LOGGER
    // if(int16Value > highAlarmTh) {
    //     logger.log_HTP(utils::log::HTP_ID::HTP_ITLA_TEC, (float)int16Value/256.f); //too many log
    // }
    // #endif
    handle_alarm_warning_int(int16Value, highAlarmTh, highWarningTh, lowWarningTh, lowAlarmTh,
                             0xB180, 7, 6, 5, 4,
                             0xB1B0, 7, 6, 5, 4);
}

void check_alarm_laser_rx_power_b() {
    int16_t lowAlarmTh, highAlarmTh, lowWarningTh, highWarningTh;
    int16_t int16Value;
    uint32_t uInt32Value;

    if (itla.read_is_untrusted()) {
        return;
    }

    highAlarmTh = (int16_t)MSA::read_nvr_word(0x80d0);
    highWarningTh = (int16_t)MSA::read_nvr_word(0x80d2);
    lowWarningTh = (int16_t)MSA::read_nvr_word(0x80d4);
    lowAlarmTh = (int16_t)MSA::read_nvr_word(0x80d6);

    uInt32Value = itla.read(oc::itla::ITLA::CMD_OOP_R);
    if (uInt32Value == ITLA_RETURN_ERROR) {
#ifdef DEBUG
        utils::debug::printf("CMD_OOP_R error \n");
#endif
        return;
    }
    int16Value = uInt32Value & 0xFFFF;
    sys_msa.internal_write(0xB390, int16Value); // resolution 0.01dbm

    handle_alarm_warning_int(int16Value, highAlarmTh, highWarningTh, lowWarningTh, lowAlarmTh,
                             0xB190, 11, 10, 9, 8,
                             0xB1C0, 11, 10, 9, 8);
}

void check_alarm_modulator_bias_b() {
    uint16_t lowAlarmTh, highAlarmTh, lowWarningTh, highWarningTh;
    uint16_t uint16Value, uint16ValueMax = 0, uint16ValueMin = 0xffff;

    highAlarmTh = MSA::read_nvr_word(0x80e0); // unit: 0.1mv
    highWarningTh = MSA::read_nvr_word(0x80e2);
    lowWarningTh = MSA::read_nvr_word(0x80e4);
    lowAlarmTh = MSA::read_nvr_word(0x80e6);
    if (highAlarmTh == 0) {
        highAlarmTh = 41000; // default value
    }
    if (highWarningTh == 0) {
        highWarningTh = 40000;
    }
    if (lowWarningTh == 0) {
        lowWarningTh = 6000;
    }
    if (lowAlarmTh == 0) {
        lowAlarmTh = 5000;
    }

    for (uint8_t i = 0; i < 4; i++) {
        uint16Value = sys_msa.internal_read(0xB3A0 + i * 0x10); // 0xB3A0(XI), 0xB3B0(XQ), 0xB3C0(YI), 0xB3D0(YQ)
        if (uint16Value > uint16ValueMax) {
            uint16ValueMax = uint16Value; // unit: 2mv
        }
        if (uint16Value < uint16ValueMin) {
            uint16ValueMin = uint16Value; // unit: 2mv
        }
    }
    
    handle_alarm_warning_uint_high(uint16ValueMax * 20, highAlarmTh, highWarningTh, lowWarningTh, lowAlarmTh,
                            0xB190, 3, 2, 1, 0,
                            0xB1C0, 3, 2, 1, 0);

    handle_alarm_warning_uint_low(uint16ValueMin * 20, highAlarmTh, highWarningTh, lowWarningTh, lowAlarmTh,
                            0xB190, 3, 2, 1, 0,
                            0xB1C0, 3, 2, 1, 0);
}

void check_alarm_laser_rx_temperature_b(uint16_t uInt16Value) {
    int16_t lowAlarmTh, highAlarmTh, lowWarningTh, highWarningTh;
    int16_t int16Value;

    highAlarmTh = (int16_t)MSA::read_nvr_word(0x80d8); // LSB = 1/256 C
    highWarningTh = (int16_t)MSA::read_nvr_word(0x80da);
    lowWarningTh = (int16_t)MSA::read_nvr_word(0x80dc);
    lowAlarmTh = (int16_t)MSA::read_nvr_word(0x80de);

    int16Value = (((int16_t)uInt16Value) * 256) / 100;
    if (int16Value == 0)
        return;                                 // workaround, read B340 is 0 at low temperature test enviroment reported by pinfan ?
    sys_msa.internal_write(0xB340, int16Value); // LSB = 1/256 C
    sys_msa.internal_write(0xB380, int16Value); // RX Laser temp AD resolution 1/256 Celsius degree

    handle_alarm_warning_int(int16Value, highAlarmTh, highWarningTh, lowWarningTh, lowAlarmTh,
                             0xB190, 7, 6, 5, 4,
                             0xB1C0, 7, 6, 5, 4);
}
//TEC DIODE CURRENT
void check_alarm_laser_rx_bias_current_b() {
    uint16_t lowAlarmTh, highAlarmTh, lowWarningTh, highWarningTh;

    if (itla.read_is_untrusted()) {
        return;
    }

    highAlarmTh = MSA::read_nvr_word(0x80A8); // unit 0.1ma
    highWarningTh = MSA::read_nvr_word(0x80AA);
    lowWarningTh = MSA::read_nvr_word(0x80AC);
    lowAlarmTh = MSA::read_nvr_word(0x80AE);

    uint32_t uInt32Value;
    uint8_t count = itla.read(oc::itla::ITLA::CMD_CURRENTS_R);

    uInt32Value = itla.read(0xB); // unit: 0.1ma ?
    if (uInt32Value == ITLA_RETURN_ERROR) {
#ifdef DEBUG
        utils::debug::printf("CMD_CURRENTS_R tec error \n");
#endif
        return;
    }
    int16_t current_tec = (int16_t)(uInt32Value & 0xffff);

    uInt32Value = itla.read(0xB); // unit: 0.1ma
    if (uInt32Value == ITLA_RETURN_ERROR) {
#ifdef DEBUG
        utils::debug::printf("CMD_CURRENTS_R error \n");
#endif
        return;
    }
    uint16_t current_diode = uInt32Value & 0xffff; // unit: 0.1ma
    uint16_t current_diode_01ma = current_diode;

    sys_msa.internal_write(0X9049, current_tec);
    sys_msa.internal_write(0xB360, current_diode);
    sys_msa.internal_write(0xB370, current_diode);

    handle_alarm_warning_uint(current_diode_01ma, highAlarmTh, highWarningTh, lowWarningTh, lowAlarmTh,
                              0xB190, 15, 14, 13, 12,
                              0xB1C0, 15, 14, 13, 12);
}

//RxPower
void check_alarm_module_rx_power_b() {
    uint16_t lowAlarmTh, highAlarmTh, lowWarningTh, highWarningTh;
    uint16_t uInt16Value;
    uint32_t uInt32Value;
    float floatValue;

    highAlarmTh = MSA::read_nvr_word(0x80c0); // LSB = 0.1uw
    highWarningTh = MSA::read_nvr_word(0x80c2);
    lowWarningTh = MSA::read_nvr_word(0x80c4);
    lowAlarmTh = MSA::read_nvr_word(0x80c6);

    floatValue = sys_ddm.DDMRxPower();
    sys_msa.internal_write(0xB4E0, (int16_t)(floatValue * 100));         // DDM RX Power, LSB=0.01dbm
    uInt16Value = (uint16_t)(app::ddm::DDM::dbm2mw(floatValue) * 10000); // dbm -> 0.1uw
    sys_msa.internal_write(0xB350, (uint16_t)(uInt16Value));             // DDM RX Power, LSB = 0.1uw

    handle_alarm_warning_uint(uInt16Value, highAlarmTh, highWarningTh, lowWarningTh, lowAlarmTh,
                              0xB180, 3, 2, 1, 0,
                              0xB1B0, 3, 2, 1, 0);
}

#ifdef STRESS_TEST
void fill_ph_dac() {
    app::vio::AOUT xi(app::vio::AOUT::ID::PH_XI_DAC);
    sys_msa.internal_write(0xB3A0, (uint16_t)(xi.aval() * 1000 / 2.0f));
    app::vio::AOUT xq(app::vio::AOUT::ID::PH_XQ_DAC);
    sys_msa.internal_write(0xB3B0, (uint16_t)(xq.aval() * 1000 / 2.0f));
    app::vio::AOUT yi(app::vio::AOUT::ID::PH_YI_DAC);
    sys_msa.internal_write(0xB3C0, (uint16_t)(yi.aval() * 1000 / 2.0f));
    app::vio::AOUT yq(app::vio::AOUT::ID::PH_YQ_DAC);
    sys_msa.internal_write(0xB3D0, (uint16_t)(yq.aval() * 1000 / 2.0f));
    app::vio::AOUT xp(app::vio::AOUT::ID::PH_XP_DAC);
    sys_msa.internal_write(0xB3E0, (uint16_t)(xp.aval() * 1000 / 2.0f));
    app::vio::AOUT yp(app::vio::AOUT::ID::PH_YP_DAC);
    sys_msa.internal_write(0xB3F0, (uint16_t)(yp.aval() * 1000 / 2.0f));
}
#endif

void move_msa_from_abc(uint16_t start_addr, uint16_t end_addr, uint8_t step) {
    uint32_t temp;
    for (uint16_t addr = start_addr; addr <= end_addr; addr += step) {
        if ((temp = imc_abc_mcu.read_msa(addr)) != IMC_READ_MSA_ERR) {
            sys_msa.internal_write(addr, temp);
            utils::rtos::delay(2);
        }
    }
}

void monitor_components_main() {
    app::vio::AOUT tx_voa(app::vio::AOUT::ID::TX_VOA_DAC); // main mcu side
    sys_msa.internal_write(0x9201, (uint16_t)(tx_voa.aval() * 1000));

    app::vio::AOUT rx_voa(app::vio::AOUT::ID::RX_VOA_DAC); // AD5592-U59 side
    sys_msa.internal_write(0x9202, (uint16_t)(rx_voa.aval() * 1000));
    
    // if (app::msa::MSA::DISABLE_SIOP_CTRL_LOOP()) { //ICR monitor moved to icr_pi_ctrl_loop()
        app::vio::AIN pi[4] = {
            app::vio::AIN(app::vio::AIN::ID::PI_XI), 
            app::vio::AIN(app::vio::AIN::ID::PI_XQ), 
            app::vio::AIN(app::vio::AIN::ID::PI_YI), 
            app::vio::AIN(app::vio::AIN::ID::PI_YQ)
        };
        app::vio::AOUT oa[4] = {
            app::vio::AOUT(app::vio::AOUT::ID::OA_XI),
            app::vio::AOUT(app::vio::AOUT::ID::OA_XQ),
            app::vio::AOUT(app::vio::AOUT::ID::OA_YI),
            app::vio::AOUT(app::vio::AOUT::ID::OA_YQ)
        };
        app::vio::AIN ga[4] = {
            app::vio::AIN(app::vio::AIN::ID::GA_XI), 
            app::vio::AIN(app::vio::AIN::ID::GA_XQ), 
            app::vio::AIN(app::vio::AIN::ID::GA_YI), 
            app::vio::AIN(app::vio::AIN::ID::GA_YQ)
        };
        for(uint8_t lane = 0; lane<4; lane ++) {
            sys_msa.internal_write(0x9203 + lane, (uint16_t)(pi[lane].aval() * 1000));
            sys_msa.internal_write(0x9207 + lane, (uint16_t)(ga[lane].aval() * 1000));
            sys_msa.internal_write(0x920B + lane, (uint16_t)(oa[lane].aval() * 1000));
        }
    // }

    app::vio::AIN soa_curr(app::vio::AIN::ID::SOA_CURR_ADC);
    sys_msa.internal_write(0x920F, (uint16_t)(soa_curr.aval() * 1000));
    app::vio::AIN soa_vol(app::vio::AIN::ID::SOA_VOL_ADC);
    sys_msa.internal_write(0x9210, (uint16_t)(soa_vol.aval() * 1000));
    
    app::vio::AIN tec_vol(app::vio::AIN::VTEC); // AD5592-U59
    sys_msa.internal_write(0x9211, (uint16_t)(tec_vol.aval() * 1000)); 
    app::vio::AIN tec_curr(app::vio::AIN::ITEC); // AD5592-U59
    sys_msa.internal_write(0x9212, (uint16_t)(tec_curr.aval() * 1000));

    app::vio::AIN drb(app::vio::AIN::DRV_4V_ADC); // main mcu side
    sys_msa.internal_write(0x9213, (uint16_t)(drb.aval() * 1000)); 

    app::vio::AIN mcu1_temp(app::vio::AIN::MCU1INTERNAL_TEMP_SNS); // main mcu side
    sys_msa.internal_write(0x9220, (uint16_t)(mcu1_temp.aval() * 256)); 

    // sys_msa.internal_write(0x9221,  (uint16_t)(ad5592_u28.temperature()*256)); //incorrect val
    sys_msa.internal_write(0x9221, (uint16_t)(ad5592_u59.temperature()*256));

    sys_msa.internal_write(0x9222, (uint16_t)(ltc3884.temperature()*256));
}

void monitor_components_abc() {
    move_msa_from_abc(0xB3A0, 0xB3F0, 0x10); // 0xB3A0, 0xB3B0, 0xB3C0, 0xB3D0, 0xB3E0, 0xB3F0
    move_msa_from_abc(0x9214, 0x921E, 1);    // 
    move_msa_from_abc(0x922A, 0x922A, 1);
    move_msa_from_abc(0x9302, 0x9304, 1);
    if(!sys_msa.check_abc_isReady_en) {
        sys_msa.flag_AbcLock = sys_msa.internal_read(0x921c) == 0x3f;
    }   
}

void monitor_components_dsp() {
    sys_ddm.GetLineIngressDspStatus();
    sys_ddm.GetLineIngressAgcStatus();
    sys_ddm.GetPrbsSyncStatus();
}


#if 0
void adjust_macom_cdm_drv_gain() {
    int16_t idx, diff, delta;
    if (sys_ddm.ddm_other_inram.PeakingDetector[0] == 0xffff || sys_ddm.ddm_other_inram.PeakingDetector[1] == 0xffff || sys_ddm.ddm_other_inram.PeakingDetector[2] == 0xffff || sys_ddm.ddm_other_inram.PeakingDetector[3] == 0xffff) {
        return;
    }
    utils::imc::IMC_CDM_DRV imc_cdm_drv;
    imc_cdm_drv.drv_type(); // recognize driver type
    if (oc::cdm::CDM::MACOM_DRV == oc_cdm.drvType) {
        float temperature = sys_msa.internal_read(0xB02F) / 256.0f;

        for (idx = 0; idx < 4; idx++) {
            diff = sys_ddm.ddm_other_inram.PeakingDetector[idx] - imc_cdm_drv.peak_detector(idx);
            delta = temperature > 30 ? diff * 10 / 60 : diff * 20 / 30;
#ifdef DEBUG
            utils::debug::printf("exec gain, idx=%d, temperature=%10.3f, current_pi=%d, target_pi=%d, diff=%d, delta=%d, new=%d\n", idx, temperature, imc_cdm_drv.peak_detector(idx), sys_ddm.ddm_other_inram.PeakingDetector[idx], diff, delta, sys_ddm.ddm_other_inram.Gain[idx] + delta);
#endif
            imc_cdm_drv.gain(idx, sys_ddm.ddm_other_inram.Gain[idx] + delta);
        }
    }
}
#endif

void check_alarm_module_temperature_a() {
    int16_t lowAlarmTh, highAlarmTh, lowWarningTh, highWarningTh;
    int16_t int16Value;

    highAlarmTh = (int16_t)MSA::read_nvr_word(0x8080); // LSB = 1/256 C
    highWarningTh = (int16_t)MSA::read_nvr_word(0x8082);
    lowWarningTh = (int16_t)MSA::read_nvr_word(0x8084);
    lowAlarmTh = (int16_t)MSA::read_nvr_word(0x8086);

    // int16Value = (int16_t)(sys_ddm.getDDMCaseTemperature() * 256.0f);
    float case_temp = sys_ddm.getDDMCaseTemperature();
    int16Value = (int16_t)(case_temp * 256.0f);
    sys_msa.internal_write(0xB02F, int16Value);

    if (!task_fsm.is_Fault()) {
        sys_ddm.checkCaseTemperature(case_temp);
    }
    if(!task_fsm.is_Fault()) {
        sys_ddm.checkCaseOverTemperature(case_temp, sys_ddm.ddm_common_inram.module_case_overtemp);
    }
    sys_ddm.refresh_module_alarm_temp_time();
    handle_alarm_warning_int(int16Value, highAlarmTh, highWarningTh, lowWarningTh, lowAlarmTh,
                             0xB01F, 11, 10, 9, 8,
                             0xB025, 11, 10, 9, 8);
}

void faws_type_a_scan() {
    uint16_t lowAlarmTh, highAlarmTh, lowWarningTh, highWarningTh;
    uint16_t uInt16Value;

    app::vio::AIN pcb_bot_temp(app::vio::AIN::ID::PCB_TEMP_ADC);
    sys_msa.internal_write(0x9047, pcb_bot_temp.aval() * 256);       

    app::vio::AIN cdm_temp(app::vio::AIN::ID::MOD_THERM_ADC);
    sys_msa.internal_write(0x9048, cdm_temp.aval() * 256);       

    uInt16Value = (uint16_t)(sys_ddm.getDDMVcc() * 10000.0f); // unit: 0.1mv

    highAlarmTh = MSA::read_nvr_word(0x8088); // unit: 0.1mv
    highWarningTh = MSA::read_nvr_word(0x808a);
    lowWarningTh = MSA::read_nvr_word(0x808c);
    lowAlarmTh = MSA::read_nvr_word(0x808e);

    // handle_alarm_warning_uint(uInt16Value, highAlarmTh, highWarningTh, lowWarningTh, lowAlarmTh,
    //   0xB01F, 7, 6, 5, 4,
    //   0xB025, 7, 6, 5, 4
    // );

    if ((uInt16Value > highAlarmTh) && (!sys_msa.dis_vcc_detect)){ /* Disable vcc high-alarm while turn on en_5v_tx*/
        MSA::set_status_latch_bit(0xB01F, 7, 0xB025, 7, 1, false);
        // if vcc > 3.6v or vcc < 3v enter fault
        // if (uInt16Value > 34000) // just for test for 3.6v will bring a reset by host
        static uint8_t count = 0;
        if (uInt16Value > 36000) {

            count ++;
            if(count > 2 && !task_fsm.is_Fault()) {
                count = 0;
                #if HAS_LOGGER
                logger.log_AIN((uint8_t)app::vio::AIN::ID::MCU1INTERNAL_IOVDD0, ((float)uInt16Value)/10000.0f);
                logger.log_FAULT(utils::log::FAULT_POWER_SUPPLY, 0);
                #endif
                app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_POWER_SUPPLY, 0xB024, app::msa::FAULT_POWER_SUPPLY, 1, false);
                utils::debug::write_log("vccHigh,%d,%d", uInt16Value, highAlarmTh);
                task_fsm.goto_fault();
            }

        } else {
            MSA::internal_write_bit(0xB01E, app::msa::FAULT_POWER_SUPPLY, 0);
        }
    } else {
        MSA::internal_write_bit(0xB01F, 7, 0);
        if (uInt16Value > highWarningTh) {
            MSA::set_status_latch_bit(0xB01F, 6, 0xB025, 6, 1, false);
        } else {
            MSA::internal_write_bit(0xB01F, 6, 0);
        }
    }

    if (uInt16Value < lowAlarmTh) {
        // the vcc may be less than normal voltage during highpwrup
        if (task_fsm.is_txOffOrAbove()||task_fsm.is_LowPwr()) {
            MSA::set_status_latch_bit(0xB01F, 4, 0xB025, 4, 1, false);
            // MSA::set_status_latch_bit(0xB01E, 5, 0xB024, 5, 1, false); // Power Supply Fault
        }
    } else {
        MSA::internal_write_bit(0xB01F, 4, 0);
        if (uInt16Value < lowWarningTh) {
            MSA::set_status_latch_bit(0xB01F, 5, 0xB025, 5, 1, false);
        } else {
            MSA::internal_write_bit(0xB01F, 5, 0);
        }
    }

    if (uInt16Value <= highAlarmTh && uInt16Value >= lowAlarmTh) {
        MSA::internal_write_bit(0xB01E, app::msa::FAULT_POWER_SUPPLY, 0);
    }
}

void fill_b600() {
    if (!ec::dsp::dsp_is_ready())
        return;
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
        HOST_FAULT_STATUS hostFaultStatus;
        HOST_FAULT_STATUS hostFaultLatch;
        canopus::IPHI_GetHostEgressLaneStatus_rsp_t _poll_slow_buf;
        canopus::IPHI_GetHostEgressLaneStatus_rsp_t *rsp; //  = (const IPHI_GetHostEgressLaneStatus_rsp_t*)&_rsp;
        for (uint8_t lane = 0; lane < 8; lane++) { //dsp lane, not serdes lane
            uint8_t conn_lane = sys_ddm.host_egress_dsp2con[lane]; //corresponding connector lane
            if (sys_ddm.host_egress_lane_use_flag[lane]) {
                hostFaultStatus.word = sys_msa.internal_read(0xB600 + conn_lane);
                hostFaultLatch.word = sys_msa.internal_read(0xB610 + conn_lane);
                rsp = dsp_canopus.GetHostEgressLaneStatus(lane, (canopus::IPHI_GetHostEgressLaneStatus_rsp_t *)&_poll_slow_buf);
                if (rsp != NULL) {
                    if (0 == rsp->is_clk_locked && 0 == hostFaultStatus.bit.txHostLOL) {
                        hostFaultLatch.bit.txHostLOL = 1;
                    }
                    hostFaultStatus.bit.txHostLOL = rsp->is_clk_locked ? 0 : 1;

                    if (0 == rsp->has_signal && 0 == hostFaultStatus.bit.txHostLOS) {
                        hostFaultLatch.bit.txHostLOS = 1;
                    }
                    hostFaultStatus.bit.txHostLOS = rsp->has_signal ? 0 : 1;

                    sys_msa.internal_write(0xB600 + conn_lane, hostFaultStatus.word);
                    sys_msa.internal_write(0xB610 + conn_lane, hostFaultLatch.word); // lacth reg

                    // sys_msa.internal_write(0x90C0 + lane, rsp->agc_gain);
                }
            }
        }
    } else /*DENEB DSP*/{  
    }

}

void faws_type_b_scan() {

    if (itla.check_resp_valid(sys_msa.itlaStatusF)) {
        MSA::set_status_latch_bit(0xB1A0, 15, 0xB1D0, 15, sys_msa.itlaStatusF >> 9 & 1, false); // Lane TEC Fault
        MSA::set_status_latch_bit(0xB1A0, 1, 0xB1D0, 1, sys_msa.itlaStatusF >> 9 & 1, false);   // Lane RX TEC Fault
    }
    MSA::set_status_latch_bit(0xB1A0, 4, 0xB1D0, 4, sys_msa.rxLosStaus ? 1 : 0, false); // Lane RX_LOS
    MSA::set_status_latch_bit(0xB1A0, 3, 0xB1D0, 3, sys_msa.rxLolStaus ? 1 : 0, false); // Lane RX_LOL
    
    MSA::set_status_latch_bit(0xB01D, 5, 0xB023, 5, sys_msa.rxLosStaus ? 1 : 0, true); // Lane RX_LOS
    MSA::set_status_latch_bit(0xB01D, 4, 0xB023, 4, sys_msa.rxLolStaus ? 1 : 0, true); // Lane RX_LOL
    
    if((sys_msa.rxLosStaus ? 1 : 0) != sys_msa.val_b01d.bit.rxLOS_RO) { // 0->1 or 1->0
        sys_msa.val_b023.bit.rxLOSLatch_RO = 1;
    }
    sys_msa.val_b01d.bit.rxLOS_RO = sys_msa.rxLosStaus ? 1 : 0;
    
    if((sys_msa.rxLolStaus ? 1 : 0) != sys_msa.val_b01d.bit.rxNetworkLOL_RO) { // 0->1 or 1->0
        sys_msa.val_b023.bit.rxNetworkLOLLatch_RO = 1;
    }
    sys_msa.val_b01d.bit.rxNetworkLOL_RO = sys_msa.rxLolStaus ? 1 : 0;    

    sys_msa.internal_bits_write(0x9009, 0b11 << 2, sys_msa.rxLosStaus ? 0: 0b11 << 2); // set bit 3-2, has no RXLOS
    #if 0
    // MODULE_GENERAL_STATUS
    B01DVAL moduleGeneralStatus;
    B023VAL moduleGeneralStatusLatch;
    moduleGeneralStatus.word = sys_msa.internal_read(0xB01D);
    moduleGeneralStatusLatch.word = sys_msa.internal_read(0xB023);

    moduleGeneralStatus.bit.outOfAlignment_RO = 0;
    if (sys_msa.rxLosStaus) {
        if (0 == moduleGeneralStatus.bit.rxNetworkLOL_RO) {
            moduleGeneralStatusLatch.bit.rxNetworkLOLLatch_RO = 1;
            if (sys_msa.rxSquelchOnLOL) {
                for (auto i = 0; i < 4; i++) {
                    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
                        dsp_canopus.SetHostIngressLaneMute(i, 1);
                    } else /*DENEB DSP*/{ 
                        dsp_deneb.SetHostIngressLaneMute(i, 1);
                    }
                }
            }
            sys_msa.rxSquelchOnLOLStatus = true;
        }
    } else {
        sys_msa.internal_bits_write(0x9009, 0b11 << 2, 0b11 << 2); // set bit 3-2, has no RXLOS
        if (1 == moduleGeneralStatus.bit.rxNetworkLOL_RO) {
            moduleGeneralStatusLatch.bit.rxNetworkLOLLatch_RO = 1;
            if (sys_msa.rxSquelchOnLOLStatus) {
                for (auto i = 0; i < 4; i++) {
                    
                    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
                        dsp_canopus.SetHostIngressLaneMute(i, 0);
                    } else /*DENEB DSP*/{ 
                        dsp_deneb.SetHostIngressLaneMute(i, 0);
                    }
                }
                sys_msa.rxSquelchOnLOLStatus = false;
            }
        }
    }

    moduleGeneralStatus.bit.rxLOS_RO = sys_msa.rxLosStaus ? 1 : 0;
    moduleGeneralStatus.bit.rxNetworkLOL_RO = sys_msa.rxLolStaus ? 1 : 0;

    sys_msa.internal_write(0xB01D, moduleGeneralStatus.word);      //update local msa table value
    sys_msa.internal_write(0xB023, moduleGeneralStatusLatch.word); //update local msa table value, lacth reg
    #endif                                                               //end of MODULE_GENERAL_STATUS
    sys_msa.internal_write_latch(0x97DE, (sys_msa.rxLosStaus << 1) | sys_msa.rxLolStaus);
}

void faws_type_c_scan() {
    if (itla.check_resp_valid(sys_msa.itlaStatusF)) {
        MSA::set_status_latch_bit(0xB1A0, 14, 0xB1D0, 14, sys_msa.itlaStatusF >> 10 & 1, false); // Lane Wavelength Unlocked Fault
    }

#if 0 // wait for inphi reply
    if(0){
        hostLaneTxOtnStatus.bit.otnOTUAIS = 1;
        hostLaneTxOtnStatusLatch.bit.otnOTUAIS = 1;
    }else{
        hostLaneTxOtnStatus.bit.otnOTUAIS = 0;
        hostLaneTxOtnStatusLatch.bit.otnOTUAIS = 0;
    }
#endif

#if 0 //inphi said unknown
        if(0){
            hostLaneTxAlignStatus.bit.lossOfAlignment = 1;
            hostLaneTxAlignStatusLatch.bit.lossOfAlignment = 1;
        }else{
            hostLaneTxAlignStatus.bit.lossOfAlignment = 0;
            hostLaneTxAlignStatusLatch.bit.lossOfAlignment = 0;
        }
#endif
}

//Host Lane Fault Status Summary B01B
uint16_t host_lane_fault_status_summary() {
    uint16_t hostLaneFaultStatusSum = 0;

    for (int i = 0; i < 8; i++) { //connector lane
        uint16_t hostLaneFaultStatusLatch = sys_msa.internal_read(0xB610 + i);
        uint16_t hostLaneFaultStatusEnable = sys_msa.internal_read(0xB620 + i);
        if (hostLaneFaultStatusLatch & hostLaneFaultStatusEnable) {
            hostLaneFaultStatusSum |= 1 << i;
        }
    }
    sys_msa.internal_write(0xB01B, hostLaneFaultStatusSum);
    return hostLaneFaultStatusSum;
}

//Network Lane Fault Status Summary B01A
uint16_t network_lane_fault_status_summary() {
    uint16_t networkLaneFaultStatusSum = 0;
    uint16_t networkLaneFaultStatusLatch = sys_msa.internal_read(0xB1D0);
    uint16_t networkLaneFaultStatusEnable = sys_msa.internal_read(0xB200);
    if (networkLaneFaultStatusLatch & networkLaneFaultStatusEnable) {
        networkLaneFaultStatusSum = 1;
    }

    sys_msa.internal_write(0xB01A, networkLaneFaultStatusSum);
    return networkLaneFaultStatusSum;
}

//Network Lane Alarm Warning1 B019
uint16_t network_lane_alrm_warning1_summary() {
    uint16_t networkLaneAlrmWarning1Sum = 0;
    uint16_t networkLaneAlrmWarning1Latch = sys_msa.internal_read(0xB1B0);
    uint16_t networkLaneAlrmWarning1Enable = sys_msa.internal_read(0xB1E0);
    if (networkLaneAlrmWarning1Latch & networkLaneAlrmWarning1Enable) {
        networkLaneAlrmWarning1Sum = 1;
    }

    sys_msa.internal_write(0xB019, networkLaneAlrmWarning1Sum);
    return networkLaneAlrmWarning1Sum;
}

//Network Lane Alarm Warning2 B01C
uint16_t network_lane_alrm_warning2_summary() {
    uint16_t networkLaneAlrmWarning2Sum = 0;

    uint16_t networkLaneAlrmWarning2Latch = sys_msa.internal_read(0xB1C0);
    uint16_t networkLaneAlrmWarning2Enable = sys_msa.internal_read(0xB1F0);
    if (networkLaneAlrmWarning2Latch & networkLaneAlrmWarning2Enable) {
        networkLaneAlrmWarning2Sum = 1;
    }

    sys_msa.internal_write(0xB01C, networkLaneAlrmWarning2Sum);
    return networkLaneAlrmWarning2Sum;
}

//Network/Host Alarm Status Summary
uint16_t network_host_alarm_status_summary() {
    B017VAL b017val;
    b017val.word = 0;

    uint16_t hostLaneTxOtnStatusSum = 0;
    for (int i = 0; i < 8; i++) { //QPSK Lane 10
        uint16_t hostLaneTxOtnStatusLatch = sys_msa.internal_read(0xB710 + i);
        uint16_t hostLaneTxOtnStatusEnable = sys_msa.internal_read(0xB720 + i);
        if (hostLaneTxOtnStatusLatch & hostLaneTxOtnStatusEnable) {
            hostLaneTxOtnStatusSum |= 1 << i;
        }
    }
    if (hostLaneTxOtnStatusSum) {
        b017val.bit.hostTxOtnStatusSum_RO = 1;
    }

    uint16_t hostLaneTxAlignStatusSum = 0;
    for (int i = 0; i < 8; i++) { //QPSK Lane 10
        uint16_t hostLaneTxAlignStatusLatch = sys_msa.internal_read(0xB660 + i);
        uint16_t hostLaneTxAlignStatusEnable = sys_msa.internal_read(0xB670 + i);
        if (hostLaneTxAlignStatusLatch & hostLaneTxAlignStatusEnable) {
            hostLaneTxAlignStatusSum |= 1 << i;
        }
    }
    if (hostLaneTxAlignStatusSum) {
        b017val.bit.hostTxAlignStatusSum_RO = 1;
    }

    uint16_t hostLaneRxAlignStatusSum = 0;
    for (int i = 0; i < 8; i++) { //QPSK Lane 10
        uint16_t hostLaneRxAlignStatusLatch = sys_msa.internal_read(0xB6A0 + i);
        uint16_t hostLaneRxAlignStatusEnable = sys_msa.internal_read(0xB6B0 + i);
        if (hostLaneRxAlignStatusLatch & hostLaneRxAlignStatusEnable) {
            hostLaneRxAlignStatusSum |= 1 << i;
        }
    }
    if (hostLaneRxAlignStatusSum) {
        b017val.bit.hostRxAlignStatusSum_RO = 1;
    }

    uint16_t networkLaneRxOtnStatusSum = 0;
    uint16_t networkLaneRxOtnStatusLatch = sys_msa.internal_read(0xB590);
    uint16_t networkLaneRxOtnStatusEnable = sys_msa.internal_read(0xB5A0);
    if (networkLaneRxOtnStatusLatch & networkLaneRxOtnStatusEnable) {
        networkLaneRxOtnStatusSum = 1;
    }

    if (networkLaneRxOtnStatusSum) {
        b017val.bit.networkRxOtnStatusSum_RO = 1;
    }

    uint16_t networkLaneRxAlignmentStatusSum = 0;
    uint16_t networkLaneRxAlignmentStatusLatch = sys_msa.internal_read(0xB260);
    uint16_t networkLaneRxAlignmentStatusEnable = sys_msa.internal_read(0xB270);
    if (networkLaneRxAlignmentStatusLatch & networkLaneRxAlignmentStatusEnable) {
        networkLaneRxAlignmentStatusSum = 1;
    }
    if (networkLaneRxAlignmentStatusSum) {
        b017val.bit.networkRxAlignStatusSum_RO = 1;
    }

    uint16_t networkLaneTxAlignmentStatusSum = 0;
    uint16_t networkLaneTxAlignmentStatusLatch = sys_msa.internal_read(0xB200);
    uint16_t networkLaneTxAlignmentStatusEnable = sys_msa.internal_read(0xB230);
    if (networkLaneTxAlignmentStatusLatch & networkLaneTxAlignmentStatusEnable) {
        networkLaneTxAlignmentStatusSum = 1;
    }

    if (networkLaneTxAlignmentStatusSum) {
        b017val.bit.networkTxAlignStatusSum_RO = 1;
    }

    sys_msa.internal_write(0xB017, b017val.word);

    return b017val.word;
}

uint16_t glb_alrm_summary() {
    B010VAL b010Val;
    B029VAL b029Val;
    B018VAL b018val;
    uint16_t int16, tmp;
    uint8_t has_alm = 0;

    b010Val.word = 0;
    b029Val.word = 0;
    b018val.word = 0;

    if (host_lane_fault_status_summary()) {
        b018val.bit.hostLaneFaultStatusSum_RO = 1;
    }

    if (network_lane_fault_status_summary()) {
        b018val.bit.networkLaneFaultStatusSum_RO = 1;
    }

    if (network_lane_alrm_warning1_summary()) {
        b018val.bit.networkLaneAlrmWarning1Sum_RO = 1;
    }

    uint16_t moduleAlarmWarning2Latch = sys_msa.internal_read(0xB026);
    uint16_t moduleAlarmWarning2Enable = sys_msa.internal_read(0xB02C);
    if (moduleAlarmWarning2Latch & moduleAlarmWarning2Enable) {
        b018val.bit.moduleAlrmWarning2Sum_RO = 1;
    }

    uint16_t moduleAlarmWarning1Latch = sys_msa.internal_read(0xB025);
    uint16_t moduleAlarmWarning1Enable = sys_msa.internal_read(0xB02B);
    if (moduleAlarmWarning1Latch & moduleAlarmWarning1Enable) {
        b018val.bit.moduleAlrmWarning1Sum_RO = 1;
    }

    // uint16_t moduleGeneralStatusLatch = sys_msa.internal_read(0xB023);
    uint16_t moduleGeneralStatusLatch = sys_msa.val_b023.word;
    uint16_t moduleGeneralStatusEnable = sys_msa.internal_read(0xB029);
    if (moduleGeneralStatusLatch & moduleGeneralStatusEnable) {
        b018val.bit.moduleGeneralStaSum_RO = 1;
    }

    uint16_t moduleStateLatch = sys_msa.internal_read(0xB022);
    uint16_t moduleStateEnable = sys_msa.internal_read(0xB028);
    if (moduleStateLatch & moduleStateEnable) {
        b018val.bit.moduleStateSum_RO = 1;
    }

    if (network_lane_alrm_warning2_summary()) {
        b018val.bit.networkLaneAlrmWarning2Sum_RO = 1;
    }

    if (network_host_alarm_status_summary()) {
        b018val.bit.networkHostAlrmSum_RO = 1;
    }

    uint16_t modExtendFuncStateLatch = sys_msa.internal_read(0xB054);
    uint16_t modExtendFuncStateEnable = sys_msa.internal_read(0xB057);
    if (modExtendFuncStateLatch & modExtendFuncStateEnable) {
        b018val.bit.modExtendFuncStatusSum_RO = 1;
    }

    // moduleFaultSum_RO
    uint16_t moduleFaultLatch = sys_msa.internal_read(0xB024);
    uint16_t moduleFaultEnable = sys_msa.internal_read(0xB02A);
    if (moduleFaultLatch & moduleFaultEnable) {
        b018val.bit.moduleFaultSum_RO = 1;
    }

    // softGlbAlrmTestSta_RO
    b010Val.word = sys_msa.internal_read(0xB010);
    if (b010Val.bit.softGlbAlrmTest_RW) {
        b018val.bit.softGlbAlrmTestSta_RO = 1;
    }

    // SIOP alarm enable & latch
    if (sys_msa.ENABLE_SIOP_B018_ALRM() & sys_msa.internal_read(0x9097)) {
        b018val.bit.vendorSpecificFaws_RO = 1;
    }

    app::vio::DIO glb_alrm(app::vio::DIO::ID::GLB_ALRM_N);
    b029Val.word = sys_msa.internal_read(0xB029);
    has_alm = sys_msa.INIT_DONE && b029Val.bit.glbAlrmMatsterEn_RW && (b018val.word & (~(1 << 15)));
    if (has_alm) {
        glb_alrm.state(app::vio::DIO::State::LOW);
    } else {
        glb_alrm.state(app::vio::DIO::State::HIGH);
    }
    b018val.bit.glbAlrmAssertStatusSum_RO = has_alm ? 1 : 0;

    sys_msa.internal_write(0xB018, b018val.word);

    return b018val.word;
}

void POLLING::spin() {

#ifdef DEBUG
    utils::debug::Profiling p;
#endif
    utils::rtos::thread::threadStartReleaseMutex();
    while (true) {
        #if TIMING_DEBUG
        uint64_t ticks_start = sys_hrc.current();
        #endif
        _breath_ticks ++;
        if (app::msa::MSA::DISABLE_POLLING()) {
        // if (1) {
            utils::rtos::delay(5);
            continue;
        }

#ifdef STRESS_TEST
#warning "stress-test"
        // fill_ph_dac();
        // imc_abc.stage_get_all();
        // itla.read(oc::itla::ITLA::CMD_STATUS_F);
        // sys_msa.prgAlrm_process();
        if(itla.is_power_on()) {
            itla.refreshRegister();
        }
        continue;
#endif

#ifdef DEBUG
        p.start();
#endif

        // // check whether the ADCSEQ channels is erased
        // if ((pADI_ADC->ADCSEQ & 0x1FFFFFFF) != SEQUENCE_CHANNELS_2 && (pADI_ADC->ADCSEQ & 0x1FFFFFFF) != SEQUENCE_CHANNELS_1) {
        //     sys_msa.internal_write(0x90B9, 0xF002);
        //     AdcSeqCfg(ADCSEQ_EN, SEQUENCE_CHANNELS_1, 255); // 0-254:delay, 255:halt after a sequence compelete
        //     pADI_ADC->ADCCNVC = 0x1E0032;                   // 0x2800c8, 0x28: acquisition time 2us(=0x28/20), 1.5us(=0x1e/20), 0.5us(=0xa/20), 0xc8: 100ksps(=20/0xc8), 0x32: 400k, 0x19: 800k
        //     AdcGo(ADCCON_C_TYPE_CONT);
        //     pADI_ADC->ADCSEQ |= (ADCSEQ_EN | ADCSEQ_ST); // Enable and start Sequencer
        // }

        if ((sys_msa.msm_cur_state >= utils::cfpmsa::fsm::module_state::ms_TxOff) &&
            (sys_msa.msm_cur_state <= utils::cfpmsa::fsm::module_state::ms_TxTurnOff)) { //faws type b, faws type c
            // sys_msa.itlaStatusF = itla.read(0x20);
            // sys_msa.itlaStatusW = itla.read(0x21);
            uint32_t uInt32Value = itla.read(oc::itla::ITLA::CMD_STATUS_F);
            if (uInt32Value == ITLA_RETURN_ERROR) {
#ifdef DEBUG
                utils::debug::printf("CMD_STATUS_F error \n");
#endif
            } else {
                sys_msa.itlaStatusF = uInt32Value;
            }
        }

        register_scan_fill();

        switch (sys_msa.msm_cur_state) {
        case utils::cfpmsa::fsm::module_state::ms_LowPower:
            faws_type_a_scan();
            break;
        case utils::cfpmsa::fsm::module_state::ms_HighPowerUp:
            faws_type_a_scan();
            break;
        case utils::cfpmsa::fsm::module_state::ms_TxOff:
            faws_type_a_scan();
            faws_type_b_scan();
            break;
        case utils::cfpmsa::fsm::module_state::ms_TxTurnOn:
            faws_type_a_scan();
            faws_type_b_scan();
            break;
        case utils::cfpmsa::fsm::module_state::ms_Ready:
            faws_type_a_scan();
            faws_type_b_scan();
            faws_type_c_scan();
            break;
        case utils::cfpmsa::fsm::module_state::ms_TxTurnOff:
            faws_type_a_scan();
            faws_type_b_scan();
            break;
        case utils::cfpmsa::fsm::module_state::ms_HighPowerDown:
            faws_type_a_scan();
            break;
        case utils::cfpmsa::fsm::module_state::ms_Fault:
            faws_type_a_scan();
            faws_type_b_scan();
            faws_type_c_scan();
            break;
        }

        if (sys_msa.INIT_DONE) {
            glb_alrm_summary();
            sys_msa.prgAlrm_process();
        }

#ifdef DEBUG
        static uint64_t polling_last_time = 0;
        static uint32_t polling_count = 0;
        app::msa::print_loop_time(&polling_last_time, &polling_count, "polling", 10);

        p.end(100, 0x9ce0, 0x9ce1); // 150 ~190ms
#endif
        #if TIMING_DEBUG
        poll_ticks_used = sys_hrc.current() - ticks_start;
        #endif
    }
}

POLLING::POLLING() : utils::ActiveObject{"POLLING", osPriorityBelowNormal, POLLING_STACKSIZE} {
}

uint32_t POLLING_SLOW::total_seconds_hitless __attribute__((section(".state_hitless"))); //hitless, as operation time

POLLING_SLOW::POLLING_SLOW() : utils::ActiveObject{"POLLSLOW", osPriorityBelowNormal, POLLING_SLOW_STACKSIZE} {
    total_seconds = 0;
    #if HAS_MODULE_HITLESS
    if (a_cfp2::hitless_flag) {
        return;
    }
    #endif
    total_seconds_hitless = 0;
}

void POLLING_SLOW::spin() {

#ifdef DEBUG
    utils::debug::Profiling p;
#endif
    utils::rtos::thread::threadStartReleaseMutex();
    while (true) {
        #if TIMING_DEBUG
        uint64_t ticks_start = sys_hrc.current();
        #endif
        _breath_ticks ++;
        if (app::msa::MSA::DISABLE_POLLING()) {
        // if (1) {
            utils::rtos::delay(5);
            continue;
        }

#ifdef STRESS_TEST
#warning "stress-test"
        // if (ec::dsp::dsp_is_ready()) {
        //     // IPHI_GetLineOpticalChannelMonitorsAll_rsp_t _pm_buf;
        //     // IPHI_GetLineOpticalChannelMonitorsAll_rsp_t *rsp; //  = &_pm_buf;
        //     // rsp = dsp_canopus.GetLineOpticalChannelMonitorsAll((IPHI_GetLineOpticalChannelMonitorsAll_rsp_t*)&_pm_buf);
        //     canopus::IPHI_GetTemperature_rsp_t _poll_slow_buf;
        //     canopus::IPHI_GetTemperature_rsp_t *rsp;
        //     rsp = dsp_canopus.GetTemperature(CANOPUS_IPHI_TEMPERATURE_SENSOR_ID_HRX_2, CANOPUS_IPHI_TEMPERATURE_SENSOR_ID_LRX, CANOPUS_IPHI_TEMPERATURE_SENSOR_ID_LTX_V, CANOPUS_IPHI_TEMPERATURE_SENSOR_ID_HTX_TOP_0, (canopus::IPHI_GetTemperature_rsp_t *)&_poll_slow_buf); // 2,8,10,11
        // }
        if(itla.is_power_on()) {
            itla.refreshRegister();
        }
        continue;
#endif

#ifdef DEBUG
        p.start();
#endif
        if (task_fsm.is_txOffOrAbove()) {
            if (!app::msa::MSA::DISABLE_MONITOR_COMPONENTS()) {

                static uint64_t last_time_monitor_components_main = 0;
                app::msa::call_every(&last_time_monitor_components_main, 1.0f, monitor_components_main);
                
                if(!sys_msa.dis_abc_polling) {
                    static uint64_t last_time_monitor_components_abc = 0;
                    app::msa::call_every(&last_time_monitor_components_abc, 3.0f, monitor_components_abc);
                }
            }
        }

        if (ec::dsp::dsp_is_ready() && task_fsm.is_txOffOrAbove()) { // dsp ready, faws type b&c
            static uint64_t last_time_getDSPTemperature = 0;
            if (!app::msa::MSA::DISABLE_DSP_TEMP()) {
                app::msa::call_every(&last_time_getDSPTemperature, 0.5f, sys_ddm.getDSPTemperature);
            }

            static uint64_t last_time_getOtnAlarms = 0;
            if (!app::msa::MSA::DISABLE_OTN_ALARMS()) {
                app::msa::call_every(&last_time_getOtnAlarms, 0.01f, sys_ddm.getAllAlarms);
            }

            static uint64_t last_time_get_dsp_ism_status = 0;
            app::msa::call_every(&last_time_get_dsp_ism_status, 1.0f, sys_ddm.get_dsp_ism_status);

            #if 1
            static uint64_t last_time_monitor_components_dsp = 0;
            app::msa::call_every(&last_time_monitor_components_dsp, 1.0f, monitor_components_dsp);
            #endif
        }


        if (task_fsm.is_txOffOrAbove()) {
            static uint64_t last_time_fill_b600 = 0;
            app::msa::call_every(&last_time_fill_b600, 0.01f, fill_b600);
        }

        static uint64_t last_time_avs = 0;
        app::msa::call_every(&last_time_avs, sys_ddm.avs_cycle, ec::dsp::avs);

#if SIOP_CTRL_LOOP_EN
        if (task_fsm.is_txOffOrAbove() && !app::msa::MSA::DISABLE_SIOP_CTRL_LOOP()) {
            static uint64_t last_time_siop_ctrl_loop = 0;
            app::msa::call_every(&last_time_siop_ctrl_loop, (float)(sys_msa.internal_read(0xd813))/1000.0f, siop_ctrl_loop);
        }
#endif

#if HAS_SOA_PW_CTRL_LOOP
        if (task_fsm.is_txOffOrAbove() && !app::msa::MSA::DISABLE_SOA_PW_CTRL()) {
            static uint64_t last_time_soa_pw_ctrl_loop = 0;
            app::msa::call_every(&last_time_soa_pw_ctrl_loop, 1.0f, soa_pw_ctrl_loop);
        }
#endif

#if HAS_ODCC
        static uint64_t last_time_getModuleOperationTime = 0;
        app::msa::call_every(&last_time_getModuleOperationTime, 2.0f, sys_odcc.refresh_module_operation_time);
#endif

#if REDEFINE_9008
    if(itla.is_power_on() && sys_msa.check_itla_isReady_en) {
        static uint64_t last_time_check_itla_ready = 0;
        app::msa::call_every(&last_time_check_itla_ready, 1.0f, sys_msa.check_itla_is_ready);
    }

    if(sys_msa.check_abc_isReady_en) {
        static uint64_t last_time_check_abc_ready = 0;
        app::msa::call_every(&last_time_check_abc_ready, 1.0f, sys_msa.check_abc_is_ready);
    }
#endif

    static uint64_t last_time_update_count = 0;
    app::msa::call_every(&last_time_update_count, 1.0f, update_time_count);

#if defined (DEBUG_RTOS) && 0     
        static uint64_t last_time_print_rtostask = 0;
        app::msa::call_every(&last_time_print_rtostask, 2.0f, app::debug::DDB::print_RtosTask_status);
#endif

#ifdef DEBUG
        static uint64_t polling_slow_last_time = 0;
        static uint32_t polling_slow_count = 0;
        app::msa::print_loop_time(&polling_slow_last_time, &polling_slow_count, "poll_slow", 10);

        p.end(100, 0x9ce2, 0x9ce3); //10 ~ 300ms, mean value 200ms
#endif

        #if TIMING_DEBUG
        pollslow_ticks_used = sys_hrc.current() - ticks_start;
        #endif
    }
}

#ifdef DEBUG
void print_loop_time(uint64_t *last_time, uint32_t *count, const char *str, uint16_t print_interval) {
    uint64_t current = sys_hrc.current();
    float loop_time = (current - *last_time) / (float)(utils::clock::hrc::TICKS_PER_S);
    if (loop_time >= print_interval) {
        utils::debug::printf("%s, %10.5f s \n", str, loop_time / (*count == 0 ? 1 : *count));
        *count = 0;
        *last_time = sys_hrc.current();
    }
    *count = *count + 1;
}
#endif

void update_time_count() {
    task_polling_slow.total_seconds ++;
    task_polling_slow.total_seconds_hitless ++;
    #if HAS_ODCC
    if (task_polling_slow.total_seconds_hitless >= 24 * 3600) {
        task_polling_slow.total_seconds_hitless = 0;
        pin_dip.update_operation_time();
    }
    #endif   
}

void call_every(uint64_t *last_time, float interval_seconds, void (*func)()) {
    uint64_t current;
    current = sys_hrc.current();
    if (current - *last_time > (uint64_t)(interval_seconds * utils::clock::hrc::TICKS_PER_S)) {
        (*func)();
        *last_time = sys_hrc.current();
    }
}

} // namespace msa
} // namespace app