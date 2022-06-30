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
#include "util_log.h"
#include <arm_math.h>

namespace utils {
namespace ctrl {

/* APC CTRL LOOP*/
void APC::active(bool state) {
    if (state == active()) { 
        return;
    }
    if (state && sys_msa.is_TX_DISs()) { 
        return;
    }
    _stage = COARSE_STAGE;
    period(state ? COARSE_TUNE_PERIOD : period());
    // period(COARSE_TUNE_PERIOD);
    #if REDEFINE_9008
    sys_msa.flag_ApcLock = false;
    #else
    app::msa::MSA::internal_write_bit(0x9008, app::msa::Bit_9008_ApcLock, 0);  
    #endif  
    app::msa::MSA::internal_write_bit(0xD802, 0, state ? 1 : 0);
    #if HAS_LOGGER
    logger.log_CTRL(utils::log::CTRL_ID::APC, utils::log::CTRL_INFO::SERVICE, state ? 1 : 0);
    #endif
    _last_y = y();
    if(_target < -20.0f) {
        ultra_low_output_flag = true;
        apc_soa._dac_soa.aval(0.1); //fixed 0.1 A for ultra low TXpower
        apc_soa.active(false);
    } else {
        if(ultra_low_output_flag) {
            apc_soa._dac_soa.aval(sys_ddm.get_soa_by_frequency(sys_ddm.itla_thz)); 
            ultra_low_output_flag = false; 
        }
        apc_soa.active(state);
    }
    utils::PID::active(state);

    #ifdef DEBUG
    _start_ticks = sys_hrc.current();
    #endif
}

void APC::target(float value) {

    //initialize output-y()
    // float delta = sys_ddm.ddm_other_inram.TxPowerTargetDefault > value ? 
    //                 sys_ddm.ddm_other_inram.TxPowerTargetDefault - value : 0;
    // float att_target = APC_SOA::DEFAULT_ATT_TARGET + delta;
    float total_power_target = sys_ddm.ddm_other_inram.TxPowerTargetDefault;
    if(value < sys_ddm.ddm_other_inram.TxPowerTargetDefault) {
        total_power_target = sys_ddm.ddm_other_inram.TxPowerTargetDefault + APC_SOA::DEFAULT_ATT_TARGET;
    } else {
        total_power_target = value + APC_SOA::DEFAULT_ATT_TARGET;
    }
    if(ec::dsp::dsp_mode::CANOPUS_MODE_200G_QPSK == sys_ddm.ddm_common_inram.dsp_mode) {
        total_power_target += 1.2; //increase total power target in 200gqpsk to avoid too low soa current
    }
    apc_soa.target(total_power_target);
    float att_target = total_power_target - value;
    utils::rtos::delay(10);
    // float output = sys_ddm.get_voa_by_target(value);
    float voa_output = sys_ddm.get_voa_by_att(att_target);
    // _dac.aval(output); 
    if (!sys_msa.is_TX_DISs()) _dac.aval(voa_output);  
    //set target-x()   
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
    app::msa::MSA::internal_write_float(0x9224, diff, pdBIG_ENDIAN); //monitor
    app::msa::MSA::internal_write_float(0x9226, pid_out, pdBIG_ENDIAN); //monitor
    if (FINE_STAGE == _stage) {
        if (fabs(diff) > 0.3f || pid_out > 0.08) {
            _stage_cnt++;
            if (_stage_cnt >= 10) {
                _stage = COARSE_STAGE;
                period(COARSE_TUNE_PERIOD);
                #if !REDEFINE_9008
                app::msa::MSA::internal_write_bit(0x9008, app::msa::Bit_9008_ApcLock, 0);  
                #endif  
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
        if (fabs(diff) <= 0.3f && pid_out < 0.08) {
            _stage_cnt++;
            if (_stage_cnt >= 40) {
                _stage = FINE_STAGE;
                period(FINE_TUNE_PERIOD);
                #if !REDEFINE_9008
                app::msa::MSA::internal_write_bit(0x9008, app::msa::Bit_9008_ApcLock, 1);  
                #endif     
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
    #if REDEFINE_9008
    sys_msa.flag_ApcLock = _stage == FINE_STAGE;
    #endif
    // auto output = y() - pid_out;
    _last_y = _last_y -pid_out;
    if (_last_y < 0.0f) {
        _last_y = 0.0f;
    } else if (_last_y > 7.0f) {
        _last_y = 7.0f;
    }
    // app::msa::MSA::internal_write(0x9308, (uint16_t)(output*1000)); //monitor
    if (active() && !sys_msa.is_TX_DISs()) {
        _dac.aval(_last_y); 
    }    
}
float APC::y(void) {
    _curr_y = _dac.aval();
    return _dac.aval();
}

void APC::spin(void) {

    while (true) {
        utils::rtos::delay(_period);
        _breath_ticks ++;
        // utils::rtos::delay_until(_period); //delay_until() cause Task switching error
        // service();
        service_incremental();
    }
}

bool APC::isSteady() {
    return _stage == FINE_STAGE;
}

APC::APC()
    : utils::ActiveObject{"APC", osPriorityAboveNormal, APC_STACKSIZE},
      PID(),
      _adc{app::vio::AIN::ID::TX_MPD_DC_ADC},
      _dac{app::vio::AOUT::ID::TX_VOA_DAC} {
#if HAS_MODULE_HITLESS
    if (a_cfp2::hitless_flag) return;
#endif
    _period = COARSE_TUNE_PERIOD;
    y(0.0f);
    // gain(0.05, 0.03, 0.0);
    gain(0.025, 0.015, 0.0);
    // gain(0.002, 0.08, 0.0);
    integral_range(-100.0, 100.0);
    _stage = COARSE_STAGE;
    ultra_low_output_flag = false;
}

/* APC SOA CTRL LOOP*/
void APC_SOA::active(bool state) {
    if (state == active()) { 
        return;
    }
    if (state && sys_msa.is_TX_DISs()) { 
        return;
    }
    _stage = COARSE_STAGE;
    app::msa::MSA::internal_write_bit(0xD802, 1, state ? 1 : 0);
    #if HAS_LOGGER
    logger.log_CTRL(utils::log::CTRL_ID::APC_SOA, utils::log::CTRL_INFO::SERVICE, state ? 1 : 0);
    #endif
    // period(state ? COARSE_TUNE_PERIOD : FINE_TUNE_PERIOD);
    period(state ? COARSE_TUNE_PERIOD : period());
    // period(COARSE_TUNE_PERIOD);
    _last_y = y();
    utils::PID::active(state);
}

//VOA_ATT Target
void APC_SOA::target(float value) {
    //initialize output-y()
    #if 0
    float output = sys_ddm.get_soa_by_frequency(sys_ddm.itla_thz); 
    output = output > 0.1? output * 0.8: output;    // avoid tx-power overshoot
    if (!sys_msa.is_TX_DISs()) _dac_soa.aval(output);
    #endif
    // if (!sys_msa.is_TX_DISs()) _dac_soa.aval(_dac_soa.aval());
    //set target-x()     
    utils::PID::target(value);
}

//VOA_ATT detect
float APC_SOA::x(void) {

    float voa_att = sys_ddm.linear_n(   sys_ddm.txVoa_vol, 
                                        sys_ddm.txVoa_att, 
                                        _dac_voa.aval(), 
                                        7, 
                                        7, 
                                        X_INCREASE);
    // _curr_dac_voa = _dac_voa.aval();
    app::vio::AIN tx_adc(app::vio::AIN::ID::TX_MPD_DC_ADC);
    float tx_power_dbm = (float) (sys_ddm.ddm_common_inram.txK * tx_adc.dval() + sys_ddm.ddm_common_inram.txB);
    return voa_att + tx_power_dbm; //tx total power

}

void APC_SOA::y(float pid_out) {
    static int i;
    float output;
    float diff = target() - x();
    app::msa::MSA::internal_write_float(0x9228, diff, pdBIG_ENDIAN); //monitor
    if (FINE_STAGE == _stage) /*FINE_STAGE*/{
        if (fabs(diff) > 0.1f) {
            _stage_cnt++;
            if (_stage_cnt >= 4) {
                _stage = COARSE_STAGE;
                period(COARSE_TUNE_PERIOD);
                // app::msa::MSA::internal_write_bit(0x9008, app::msa::Bit_9008_ApcLock, 0);
                _stage_cnt = 0;
            } 
        } else {
            _stage_cnt = 0;
        }
        // auto fine_step = pid_out > 0 ? 0.001f : -0.001f;
        float fine_step = 0.0f;
#if 0
        output = y() + fine_step;
        if (output < 0.0f) {
            output = 0.0f;
        } else if (output > 0.6f) {
            output = 0.6f;
        }
        // app::msa::MSA::internal_write(0x9308, (uint16_t)(output*1000)); //monitor
        if (active() && !sys_msa.is_TX_DISs()) {
            _dac_soa.aval(output); 
        }
#endif
    } else /*COARSE_STAGE*/{
        if (fabs(diff) <= 0.1f) {
            _stage_cnt++;
            if (_stage_cnt >= 4) {
                _stage = FINE_STAGE;
                period(FINE_TUNE_PERIOD);                
                // app::msa::MSA::internal_write_bit(0x9008, app::msa::Bit_9008_ApcLock, 1);    
                _stage_cnt = 0;
            }
        } else {
            _stage_cnt = 0;
        }
        // output = y() + pid_out; 
        _last_y = _last_y + pid_out; 
        if (_last_y < 0.05f) {
            _last_y = 0.05f;
        } else if (_last_y > 0.5f) {
            _last_y = 0.5f;
        }
        // app::msa::MSA::internal_write(0x9308, (uint16_t)(output*1000)); //monitor
        if (active() && !sys_msa.is_TX_DISs()) {
            _dac_soa.aval(_last_y); 
        }               
    } 
   
}

float APC_SOA::y(void) {
    _curr_y = _dac_soa.aval();
    return _curr_y;
}

void APC_SOA::spin(void) {

    while (true) {
        utils::rtos::delay(_period);
        _breath_ticks ++;
        service_incremental();
    }
}

bool APC_SOA::isSteady() {
    return _stage == FINE_STAGE;
}

APC_SOA::APC_SOA()
    : utils::ActiveObject{"APC_SOA", osPriorityAboveNormal, APC_SOA_STACKSIZE},
      PID(),
      _dac_voa{app::vio::AOUT::ID::TX_VOA_DAC},
      _dac_soa{app::vio::AOUT::ID::SOA_DAC} {
    // gain(0.05, 0.03, 0.0);
    // gain(0.02, 0.01, 0.0);
    gain(0.01, 0.005, 0.0);
#if HAS_MODULE_HITLESS
    if (a_cfp2::hitless_flag) return;
#endif
    _period = COARSE_TUNE_PERIOD; 
    y(0.0f);
    // gain(0.01, 0.005, 0.0);
    // gain(0.002, 0.001, 0.0);
    // gain(0.03, 0.002, 0.0);
    // gain(0.01, 0.001, 0.0);
    
    integral_range(-100.0, 100.0);
    _stage = COARSE_STAGE;
}

}   // namespace ctrl
} // namespace utils
