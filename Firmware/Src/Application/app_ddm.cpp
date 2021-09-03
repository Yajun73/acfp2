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
DDM registers:
TX Power: 0xb4a0
RX Power: 0xb4e0
siop: 	0xb5ce old
siop: 	0xb5cf new (FW 0.2.d.2a or above)
case temp: 0xb02f
vcc: 0xb030
DSP Junction Temperature: 0xb5cd
DSP Junction Avg Temperature: 0xb5e0
*/

/**
 * @brief ddm
 *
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
#include "app_msa.h"
#include "app_dip.h"
#include "app_pm.h"
#include "app_polling.h"
#include "ec_dsp.h"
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
#include "util_abc.h"
#include "bd_ad5668.h"
#endif

namespace app {
namespace ddm {

#if 0
DDM_COMMON_V1 *ddm_mcu_flash_common_ptr = (DDM_COMMON_V1*)mcu::flash::FLASH::CONFIG_TABLE_COMMON_ADDR_ON_MCU; // mcu_flash_cfg
DDM_OTHER_V1 *ddm_mcu_flash_other_ptr = (DDM_OTHER_V1*)mcu::flash::FLASH::CONFIG_TABLE_OTHER_ADDR_ON_MCU; // mcu_flash_cfg
#endif
DDM_COMMON_V1 ddm_common_v1_default ={

    .crc32_common = 0,
    .cfg_version = 0,
    .dsp_mode = 0,
    .dsp_type = 0,
    //TX MPD linefit coeffs
    .txK = 0.001312422,
    .txB = -80.26842851,
    //RX MPD linefit coeffs
    .rxK = 0.001522726,
    .rxB = -83.8309616,
    //TxRx Power Power Temp Compesation
    .tx_pwr_c_casetemp = {0,35,70},
    .tx_pwr_c_en = 0,
    .tx_pwr_c_realpower = {-6.5f,-7.1f,-7.2f},
    .rx_pwr_c_en = 0,
    .rx_pwr_c_ddmpower = {-6.5f,-7.1f,-7.2f},
    //VCC linefit coeffs
    .vccK = 0.0000757,
    .vccB = 0.0888635,
    //Tx VOA Att sweep
    .txVoa_vmin = 0,
    .txVoa_v = {1,2,2.5,3,5},
    .txVoa_vmax = 7,
    .txVoa_amin = 0,
    .txVoa_a = {0,1,2,3,4},
    .txVoa_amax = 0,
    .vb_k = 1.0, //vb_x_k,vb_y_k
    .vb_b = 0.0, //vb_x_b,vb_y_b
    //Temperature protect
    .temp_protect_en = 1,
    .max_dsp_junction_temp = 100,
    .max_laser_case_temp = 82,
    .max_module_case_temp = 77,
    //SetHostIngressFilterCoefficients_NRZ
    .nrz_low_eye = 0,
    .nrz_high_eye = 0,
    .nrz_host_ingress_filter_coefficients = {0},
    //SetHostIngressFilterCoefficients_PAM4
    .pam4_low_eye = 0,
    .pam4_high_eye = 0,
    .pam4_host_ingress_filter_coefficients = {0},
    //EQ compensation
    .eq_balance ={{0,0,0}},

};

DDM_OTHER_V1 ddm_other_v1_default = {
    .crc32_other = 0,
    //SetHostBallMap
    .hrx_mapping = {0},
    .htx_mapping = {0},
    //SetTransceiverMode
    .path = 0,
    .line_fec = 0,
    .pilot_symbol_separation = 0,
    .line_shaping = 0,
    .line_modulation = 0,
    .bcd_mode = 0,
    .ltx_osr = 0,
    .lrx_osr = 0,
    .reference_clock = 0,
    .signal_type = {0},
    .line_mapping = {0},
    .host_modulation = 0,
    //SetHostEgressLanePolarity
    .host_engress_lane_polarity = 0,
    //SetHostIngressLanePolarity
    .host_ingress_lane_polarity = 0,
    //Rx los threshold
    .rxLosSrc = 0,
    .rxLosAssert = 0,   // dbm
    .rxLosDeassert = 0, // dbm
    //case temp
    .temp_K = 0,
    .temp_B = 0,
    //SetLineEgressHighSrPulseShaping
    .roll_off_factor = 0,
    .pulse_shaping_filter = 0,
    //SetLineEgressHighSrLaneAmplitude, SetLineEgressLowSrLaneAttenuation
    .lane_amp_atte = 0,
    //SetLineEgressHighSrLaneSkew, SetLineEgressLowSrLaneSkew
    .lane_skew = {0},
    //SetLineEgressHighSrPreEmphasis, SetLineEgressLowSrFilterCoefficients
    .high_low_sr_pre_emphasis_coeffs = {0},
    //SetLineIngressSkew
    .polarization_h_skew = 0,
    .polarization_v_skew = 0,
    //SetLineIngressAgcConfig
    .signal_reference = 0,
    //CDM Driver
    .Gain = {0},
    .PeakingDetector = {0},
    .PeakControl = 0,
    .VDR_bias_vol = 0,
    .tecTargetTemp = 0,
    .vga = 0,
    .TxPowerTargetDefault = 0,
    .default_ph_xi_dac = 0,
    .default_ph_xq_dac = 0,
    .default_ph_xp_dac = 0,
    .default_ph_yi_dac = 0,
    .default_ph_yq_dac = 0,
    .default_ph_yp_dac = 0,
    .tia_oa_xi = 0,
    .tia_oa_xq = 0,
    .tia_oa_yi = 0,
    .tia_oa_yq = 0,
    .tia_peaking_xi = 0,
    .tia_peaking_xq = 0,
    .tia_peaking_yi = 0,
    .tia_peaking_yq = 0,
    .avs_ratio = 0,
    //Siop polynomial fit coeff
    .gc_x6Param = 0,
    .gc_x5Param = 0,
    .gc_x4Param = 0, 
    .gc_x3Param = 0,
    .gc_x2Param = 0,
    .gc_x1Param = 0,  
    .gc_x0Param = 0,
    //RX VOA loop
    .rxvoa_att = {0},    
    .rxvoa_vol = {0},
    .rxvoa_siop_target = 0,
    .siop_high_alarm = 0,
    .siop_high_warning = 0,
    .siop_low_warning = 0,
    .siop_low_alarm = 0,
    //Trace Tone ctrl
    .trace_tone_enable = 0,
    .mi_mode_sel = 0,
    .mi_loop_enable = 0,
    .mi_target = 0,
    .mi_target_error = 0,
    .mi_coeff_k_5 = 0,
    .mi_coeff_b_5 = 0,
    .mi_coeff_k_10 = 0,
    .mi_coeff_b_10 = 0,
    //OSNR Monitor by MSE
    .num_calib = 0,
    .osnr_calib = {{0,{0}}},
    //SOA
    .soa_default_current = 400,

};


float DDM::get_voa_by_target(float x_dbm) {
#if 0
    auto output = txPowerTargetDefaultVoa_K * (x_dbm - txPowerTarget_static) + txPowerTargetDefaultVoa;
    if (output < 0.0f) {
        output = 0.0f;
    } else if (output > 7.0f) {
        output = 7.0f;
    }
    return output;
#endif
    return 3.5f;
}

float DDM::getDDMTxPower() {
    app::vio::AIN tx_adc(app::vio::AIN::ID::TX_MPD_DC_ADC);
    auto dbm = ddm_common_inram.txK * tx_adc.dval() + ddm_common_inram.txB;
    if (task_fsm.is_TxTurnOnOrAbove_MSA()) {
        sys_msa.internal_write(0xB4A0, (int16_t)(dbm * 100));
        sys_msa.internal_write(0xB330, (int16_t)(dbm * 100));
    } else {
        sys_msa.internal_write(0xB4A0, -40 * 100);
        sys_msa.internal_write(0xB330, -40 * 100);
    }
    return dbm; // unit:dbm
}

float DDM::getDDMRxPower() {
    app::vio::AIN rx_adc(app::vio::AIN::ID::RX_MPD_ADC);
    float dbm = ddm_common_inram.rxK * rx_adc.dval() + ddm_common_inram.rxB; //  unit: dbm
    if (dbm < ddm_other_inram.rxLosAssert - 2) {
        return -40.0f;
    }
    return dbm;
}

float DDM::getDDMVcc() {
    app::vio::AIN mon_3v3(app::vio::AIN::ID::MCU1INTERNAL_IOVDD0);
    return (float)(ddm_common_inram.vccK * float(mon_3v3.dval()) + ddm_common_inram.vccB); // unit: V
}

float DDM::getDDMCaseTemperature() {
    float temperature, floatValue;
    // if (0 == tempSrc) { // Case Temp
    app::vio::AIN case_temp(app::vio::AIN::ID::CASE_THM_ADC);   //CASE_THM_ADC as temperatur source
    temperature = case_temp.aval();
    // } else if (1 == tempSrc) { // PCB Temp
    //     app::vio::AIN pcb_temp(app::vio::AIN::ID::PCB_TEMP_ADC);
    //     temperature = pcb_temp.aval();
    // }

    if (task_fsm.is_txOffOrAbove()) {
        floatValue = ddm_other_inram.temp_K * temperature + ddm_other_inram.temp_B;
    } else {
        floatValue = 1.0f * temperature + 0.0;
    }
    return floatValue;

}

void DDM::checkCaseTemperature(float temp) {
    static uint8_t retry_time = 0;
    if (sys_ddm.ddm_common_inram.temp_protect_en != 1)
        return;
    if (temp > sys_ddm.ddm_common_inram.max_module_case_temp) {
        retry_time++;
    #if HAS_LOGGER
        logger.log_HTP(app::msa::FAULT_CASE_TEMP, retry_time, temp);
    #endif
        if (retry_time > 3) {
            utils::debug::write_log("case temp ot,%d,%d", (int)(temp), (int)sys_ddm.ddm_common_inram.max_module_case_temp);
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_CASE_TEMP, 0xB024, app::msa::FAULT_CASE_TEMP, 1, false);
            task_fsm.goto_fault();
        }
    } else {
        retry_time = 0;
    }
}

void DDM::checkLaserTemperature(float temp) {
    static uint8_t retry_time = 0;
    if (sys_ddm.ddm_common_inram.temp_protect_en != 1)
        return;
    if (temp > sys_ddm.ddm_common_inram.max_laser_case_temp) {
        retry_time++;
    #if HAS_LOGGER
        logger.log_HTP(app::msa::FAULT_LASER_TEMP, retry_time, temp);
    #endif
        if (retry_time > 3) {
            utils::debug::write_log("laser temp ot,%d,%d", (int)(temp), (int)sys_ddm.ddm_common_inram.max_laser_case_temp);
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_LASER_TEMP, 0xB024, app::msa::FAULT_LASER_TEMP, 1, false);
            task_fsm.goto_fault();
        }
    } else {
        retry_time = 0;
    }
}

float DDM::getSignFloat(int32_t n, uint8_t width, uint8_t precision) {
    if (n >= (1 << (width - 1))) {
        n -= (1 << width);
    }    
    return (float)(n) / (1 << precision);
}

void DDM::getDSPTemperature() {
    if (!dsp_canopus.isReady())
        return;

    IPHI_GetTemperature_rsp_t _poll_slow_buf;
    IPHI_GetTemperature_rsp_t *rsp;
    rsp = dsp_canopus.GetTemperature(CANOPUS_IPHI_TEMPERATURE_SENSOR_ID_HRX_2, CANOPUS_IPHI_TEMPERATURE_SENSOR_ID_LRX, CANOPUS_IPHI_TEMPERATURE_SENSOR_ID_LTX_V, CANOPUS_IPHI_TEMPERATURE_SENSOR_ID_HTX_TOP_0, (IPHI_GetTemperature_rsp_t *)&_poll_slow_buf); // 2,8,10,11
    if (rsp == NULL) {
        return;
    }
#if MIS_TOBE_DECIDED
    sys_msa.internal_write(0x900E, (int16_t)(rsp->temperature_id_0 / 4.f * 256.f));
    sys_msa.internal_write(0x900F, (int16_t)(rsp->temperature_id_1 / 4.f * 256.f));
    sys_msa.internal_write(0x9010, (int16_t)(rsp->temperature_id_2 / 4.f * 256.f));
    sys_msa.internal_write(0x9011, (int16_t)(rsp->temperature_id_3 / 4.f * 256.f));

    sys_msa.internal_write(0x9090, (int16_t)(rsp->temperature_id_0 * 256 / 4));
    sys_msa.internal_write(0x9091, (int16_t)(rsp->temperature_id_1 * 256 / 4));
    sys_msa.internal_write(0x9092, (int16_t)(rsp->temperature_id_2 * 256 / 4));
    sys_msa.internal_write(0x9093, (int16_t)(rsp->temperature_id_3 * 256 / 4));
#endif
    static uint8_t retry_time = 0;
    if (sys_ddm.ddm_common_inram.temp_protect_en != 1) {
        return;
    }
    
    float temp = app::ddm::DDM::getSignFloat(rsp->temperature_id_1, 11, 2); // use temperature_id_1 LRX
    if (temp > sys_ddm.ddm_common_inram.max_dsp_junction_temp) {
        retry_time++;
    #if HAS_LOGGER
        logger.log_HTP(app::msa::FAULT_DSP_JUN_TEMP, retry_time, temp);
    #endif
        if (retry_time > 3) {
            utils::debug::write_log("dsp junc,%x,%d,%d", rsp->temperature_id_1, (int)(temp * 100), (int)sys_ddm.ddm_common_inram.max_dsp_junction_temp * 100);
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_DSP_JUN_TEMP, 0xB024, app::msa::FAULT_DSP_JUN_TEMP, 1, false);
            task_fsm.goto_fault();
        }
    } else {
        retry_time = 0;
    }
}

void DDM::getOtnAlarms() {
    if (!dsp_canopus.isReady())
        return;
    // if (sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR)
    //     return;
#if MIS_TOBE_DECIDED
    typedef union {
        IPHI_GetOtnOhpAlarms_rsp_t IPHI_GetOtnOhpAlarms_t;
        IPHI_GetOtnAlarms_rsp_t IPHI_GetOtnAlarms_t;
        IPHI_GetOtnGmpAlarms_rsp_t IPHI_GetOtnGmpAlarms_t;
        IPHI_GetFlexOAlarms_rsp_t IPHI_GetFlexOAlarms_t;
    } OTN_ALARMS_T;

    OTN_ALARMS_T _poll_slow_buf;
    IPHI_GetOtnAlarms_rsp_t *otn_alarms_rsp;
    IPHI_GetFlexOAlarms_rsp_t *flexo_alarms_rsp;
    IPHI_GetOtnOhpAlarms_rsp_t *otn_ohp_alarms_rsp;
    IPHI_GetOtnGmpAlarms_rsp_t *otn_gmp_alarms_rsp;

    OTN_ALARMS_T _poll_slow_buf_x;
    IPHI_GetOtnAlarms_rsp_t *otn_alarms_rsp_x;

    uint8_t framers[] = {sys_ddm.dsp_use_channel_1, sys_ddm.dsp_use_channel_2};
    for (int i = 0; i < 2; i++) {
        uint8_t dual = sys_ddm.ddm_other_inram.htx_mapping[framers[i]];

        // OTUn and OTUCn both have ingress alarms
        if (CANOPUS_IPHI_SIGNAL_TYPE_ST_OTL == sys_msa.read(0x9000) || CANOPUS_IPHI_SIGNAL_TYPE_ST_FLEXO == sys_msa.read(0x9000)) {
            if (i == 0) {
                otn_alarms_rsp_x = dsp_canopus.GetOtnAlarms(framers[i], CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, (IPHI_GetOtnAlarms_rsp_t *)&_poll_slow_buf_x); // RX
                sys_msa.internal_write_bit(0x9080 + i, 0, otn_alarms_rsp_x->otu_dlom ? 1 : 0);  // 0x9080, 0x9081
                sys_msa.internal_write_bit(0x9080 + i, 1, otn_alarms_rsp_x->otu_dlof ? 1 : 0);
                sys_msa.internal_write_bit(0x9080 + i, 2, otn_alarms_rsp_x->otu_dlol ? 1 : 0);
            } else {
                otn_alarms_rsp = dsp_canopus.GetOtnAlarms(framers[i], CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, (IPHI_GetOtnAlarms_rsp_t *)&_poll_slow_buf); // RX
                sys_msa.internal_write_bit(0x9080 + i, 0, otn_alarms_rsp->otu_dlom ? 1 : 0);
                sys_msa.internal_write_bit(0x9080 + i, 1, otn_alarms_rsp->otu_dlof ? 1 : 0);
                sys_msa.internal_write_bit(0x9080 + i, 2, otn_alarms_rsp->otu_dlol ? 1 : 0);
                if ((sys_msa.read(0xb580) & (1 << 15)) ^ (((otn_alarms_rsp->otu_dlof || otn_alarms_rsp_x->otu_dlof) ? 1 : 0) << 15)) {
                    if (otn_alarms_rsp->otu_dlof || otn_alarms_rsp_x->otu_dlof) {
                        sys_msa.internal_write_bit(0xb590, 15, 1);
                        sys_msa.internal_write_bit(0xb5B0, 15, 1);
                    }
                }
                sys_msa.internal_write_bit(0xb580, 15, (otn_alarms_rsp->otu_dlof || otn_alarms_rsp_x->otu_dlof) ? 1 : 0);

                if ((sys_msa.read(0xb580) & (1 << 13)) ^ (((otn_alarms_rsp->otu_dlom || otn_alarms_rsp_x->otu_dlom) ? 1 : 0) << 13)) {
                    if (otn_alarms_rsp->otu_dlom || otn_alarms_rsp_x->otu_dlom) {
                        sys_msa.internal_write_bit(0xb590, 13, 1);
                        sys_msa.internal_write_bit(0xb5B0, 13, 1);
                    }
                }
                sys_msa.internal_write_bit(0xb580, 13, (otn_alarms_rsp->otu_dlom || otn_alarms_rsp_x->otu_dlom) ? 1 : 0);
            }
#ifdef HAS_DSP_DELAY
            utils::rtos::delay(10);
#endif            
        }

        if (CANOPUS_IPHI_SIGNAL_TYPE_ST_OTL == sys_msa.read(0x9000)) {
            otn_alarms_rsp = dsp_canopus.GetOtnAlarms(framers[i], CANOPUS_IPHI_DIRECTION_DIRECTION__EGRESS, (IPHI_GetOtnAlarms_rsp_t *)&_poll_slow_buf); // TX first
            if (otn_alarms_rsp != NULL) {
                sys_msa.internal_write(0x9080 + i, 0);
                sys_msa.internal_write_bit(0x9080 + i, 8, otn_alarms_rsp->otu_dlom ? 1 : 0);
                sys_msa.internal_write_bit(0x9080 + i, 9, otn_alarms_rsp->otu_dlof ? 1 : 0);
                sys_msa.internal_write_bit(0x9080 + i, 10, otn_alarms_rsp->otu_dlol ? 1 : 0);

                if ((sys_msa.read(0xb700 + 2 * dual) & (1 << 15)) ^ ((otn_alarms_rsp->otu_dlof ? 1 : 0) << 15)) {
                    if (otn_alarms_rsp->otu_dlof) {
                        sys_msa.internal_write_bit(0xb710 + 2 * dual, 15, 1); 
                        sys_msa.internal_write_bit(0xb710 + 2 * dual + 1, 15, 1);
                        sys_msa.internal_write_bit(0xb730 + 2 * dual, 15, 1);
                        sys_msa.internal_write_bit(0xb730 + 2 * dual + 1, 15, 1);
                    }
                }
                if ((sys_msa.read(0xb700 + 2 * dual) & (1 << 13)) ^ ((otn_alarms_rsp->otu_dlom ? 1 : 0) << 13)) {
                    if (otn_alarms_rsp->otu_dlom) {
                        sys_msa.internal_write_bit(0xb710 + 2 * dual, 13, 1);
                        sys_msa.internal_write_bit(0xb710 + 2 * dual + 1, 13, 1);
                        sys_msa.internal_write_bit(0xb730 + 2 * dual, 13, 1);
                        sys_msa.internal_write_bit(0xb730 + 2 * dual + 1, 13, 1);
                    }
                }
                sys_msa.internal_write_bit(0xb700 + 2 * dual, 15, otn_alarms_rsp->otu_dlof ? 1 : 0);
                sys_msa.internal_write_bit(0xb700 + 2 * dual + 1, 15, otn_alarms_rsp->otu_dlof ? 1 : 0);
                sys_msa.internal_write_bit(0xb700 + 2 * dual, 13, otn_alarms_rsp->otu_dlom ? 1 : 0);
                sys_msa.internal_write_bit(0xb700 + 2 * dual + 1, 13, otn_alarms_rsp->otu_dlom ? 1 : 0);

#ifdef HAS_DSP_DELAY
                utils::rtos::delay(10);
#endif
            }
        } else if (CANOPUS_IPHI_SIGNAL_TYPE_ST_FLEXO == sys_msa.read(0x9000)) {
            // GetFlexOAlarms just report egress alarm
            flexo_alarms_rsp = dsp_canopus.GetFlexOAlarms(framers[i], (IPHI_GetFlexOAlarms_rsp_t *)&_poll_slow_buf);
            if (flexo_alarms_rsp != NULL) {
                sys_msa.internal_write(0x9080 + i, 0);
                sys_msa.internal_write_bit(0x9080 + i, 12, flexo_alarms_rsp->flexo_dlom ? 1 : 0);
                sys_msa.internal_write_bit(0x9080 + i, 11, flexo_alarms_rsp->flexo_dloflom ? 1 : 0);
                sys_msa.internal_write_bit(0x9080 + i, 13, flexo_alarms_rsp->flexo_dlol ? 1 : 0);
                sys_msa.internal_write_bit(0x9080 + i, 5, flexo_alarms_rsp->flexo_drdi ? 1 : 0);
                sys_msa.internal_write_bit(0x9080 + i, 4, flexo_alarms_rsp->flexo_dgidm ? 1 : 0);
                sys_msa.internal_write_bit(0x9080 + i, 3, flexo_alarms_rsp->flexo_dpmm ? 1 : 0);

                if ((sys_msa.read(0xb700 + 2 * dual) & (1 << 15)) ^ ((flexo_alarms_rsp->flexo_dloflom ? 1 : 0) << 15)) {
                    if (flexo_alarms_rsp->flexo_dloflom) {
                        sys_msa.internal_write_bit(0xb710 + 2 * dual, 15, 1);
                        sys_msa.internal_write_bit(0xb710 + 2 * dual + 1, 15, 1);
                        sys_msa.internal_write_bit(0xb730 + 2 * dual, 15, 1);
                        sys_msa.internal_write_bit(0xb730 + 2 * dual + 1, 15, 1);
                    }
                }
                if ((sys_msa.read(0xb700 + 2 * dual) & (1 << 13)) ^ ((flexo_alarms_rsp->flexo_dlom ? 1 : 0) << 13)) {
                    if (flexo_alarms_rsp->flexo_dlom) {
                        sys_msa.internal_write_bit(0xb710 + 2 * dual, 13, 1);
                        sys_msa.internal_write_bit(0xb710 + 2 * dual + 1, 13, 1);
                        sys_msa.internal_write_bit(0xb730 + 2 * dual, 13, 1);
                        sys_msa.internal_write_bit(0xb730 + 2 * dual + 1, 13, 1);
                    }
                }
                sys_msa.internal_write_bit(0xb700 + 2 * dual, 15, flexo_alarms_rsp->flexo_dloflom ? 1 : 0);
                sys_msa.internal_write_bit(0xb700 + 2 * dual + 1, 15, flexo_alarms_rsp->flexo_dloflom ? 1 : 0);
                sys_msa.internal_write_bit(0xb700 + 2 * dual, 13, flexo_alarms_rsp->flexo_dlom ? 1 : 0);
                sys_msa.internal_write_bit(0xb700 + 2 * dual + 1, 13, flexo_alarms_rsp->flexo_dlom ? 1 : 0);

#ifdef HAS_DSP_DELAY
                utils::rtos::delay(10);
#endif
            }
        }

        // otn_ohp_alarms_rsp = dsp_canopus.GetOtnOhpAlarms(framers[i], 0, (IPHI_GetOtnOhpAlarms_rsp_t *)&_poll_slow_buf); // Host Mapping
        otn_ohp_alarms_rsp = dsp_canopus.GetOtnOhpAlarms(framers[i], CANOPUS_IPHI_OH_MAP_LEVEL_FRAMER_OH_SEL_HOST, (IPHI_GetOtnOhpAlarms_rsp_t *)&_poll_slow_buf); // Host Mapping
        if (otn_ohp_alarms_rsp != NULL) {
            // ch1: 0x9083,0x9084,0x9085,0x9086,0x9087  ch2: 0x9088,0x9089,0x908A,0x908B,0x908C
            sys_msa.internal_bits_write(0x9083 + 5 * i, 0xff << 8, otn_ohp_alarms_rsp->ddeg_bus << 8);
            sys_msa.internal_bits_write(0x9083 + 5 * i, 0xff << 0, otn_ohp_alarms_rsp->dtim_bus << 0);
            sys_msa.internal_bits_write(0x9084 + 5 * i, 0xff << 8, otn_ohp_alarms_rsp->diae_bus << 8);
            sys_msa.internal_bits_write(0x9084 + 5 * i, 0xff << 0, otn_ohp_alarms_rsp->dbiae_bus << 0);
            sys_msa.internal_bits_write(0x9085 + 5 * i, 0xff << 8, otn_ohp_alarms_rsp->dbdi_bus << 8);
            sys_msa.internal_bits_write(0x9085 + 5 * i, 0xff << 0, otn_ohp_alarms_rsp->dltc_bus << 0);
            sys_msa.internal_bits_write(0x9086 + 5 * i, 0xff << 8, otn_ohp_alarms_rsp->dais_bus << 8);
            sys_msa.internal_bits_write(0x9086 + 5 * i, 0xff << 0, otn_ohp_alarms_rsp->doci_bus << 0);
            sys_msa.internal_bits_write(0x9087 + 5 * i, 0xff << 8, otn_ohp_alarms_rsp->dlck_bus << 8);
            sys_msa.internal_write_bit(0x9087 + 5 * i, 0, otn_ohp_alarms_rsp->dcsf ? 1 : 0);
            sys_msa.internal_write_bit(0x9087 + 5 * i, 1, otn_ohp_alarms_rsp->dplm ? 1 : 0);
            sys_msa.internal_write_bit(0x9087 + 5 * i, 2, otn_ohp_alarms_rsp->dmsim ? 1 : 0);

            if ((sys_msa.read(0xb700 + 2 * dual) & (1 << 11)) ^ (((otn_ohp_alarms_rsp->diae_bus & 0x80) ? 1 : 0) << 11)) {
                if ((otn_ohp_alarms_rsp->diae_bus & 0x80)) {
                    sys_msa.internal_write_bit(0xb710 + 2 * dual, 11, 1);
                    sys_msa.internal_write_bit(0xb710 + 2 * dual + 1, 11, 1);
                    sys_msa.internal_write_bit(0xb730 + 2 * dual, 11, 1);
                    sys_msa.internal_write_bit(0xb730 + 2 * dual + 1, 11, 1);
                }
            }
            sys_msa.internal_write_bit(0xb700 + 2 * dual, 11, (otn_ohp_alarms_rsp->diae_bus & 0x80) ? 1 : 0);
            sys_msa.internal_write_bit(0xb700 + 2 * dual + 1, 11, (otn_ohp_alarms_rsp->diae_bus & 0x80) ? 1 : 0);

            if ((sys_msa.read(0xb700 + 2 * dual) & (1 << 10)) ^ (((otn_ohp_alarms_rsp->dbdi_bus & 0x80) ? 1 : 0) << 10)) {
                if ((otn_ohp_alarms_rsp->dbdi_bus & 0x80)) {
                    sys_msa.internal_write_bit(0xb710 + 2 * dual, 10, 1);
                    sys_msa.internal_write_bit(0xb710 + 2 * dual + 1, 10, 1);
                    sys_msa.internal_write_bit(0xb730 + 2 * dual, 10, 1);
                    sys_msa.internal_write_bit(0xb730 + 2 * dual + 1, 10, 1);

                }
            }
            sys_msa.internal_write_bit(0xb700 + 2 * dual, 10, (otn_ohp_alarms_rsp->dbdi_bus & 0x80) ? 1 : 0);
            sys_msa.internal_write_bit(0xb700 + 2 * dual + 1, 10, (otn_ohp_alarms_rsp->dbdi_bus & 0x80) ? 1 : 0);

            if ((sys_msa.read(0xb700 + 2 * dual) & (1 << 9)) ^ (((otn_ohp_alarms_rsp->dais_bus & 0x80) ? 1 : 0) << 9)) {
                if ((otn_ohp_alarms_rsp->dais_bus & 0x80)) {
                    sys_msa.internal_write_bit(0xb710 + 2 * dual, 9, 1);
                    sys_msa.internal_write_bit(0xb710 + 2 * dual + 1, 9, 1);
                    sys_msa.internal_write_bit(0xb730 + 2 * dual, 9, 1);
                    sys_msa.internal_write_bit(0xb730 + 2 * dual + 1, 9, 1);
                }
            }
            sys_msa.internal_write_bit(0xb700 + 2 * dual, 9, (otn_ohp_alarms_rsp->dais_bus & 0x80) ? 1 : 0);
            sys_msa.internal_write_bit(0xb700 + 2 * dual + 1, 9, (otn_ohp_alarms_rsp->dais_bus & 0x80) ? 1 : 0);

            if ((sys_msa.read(0xb700 + 2 * dual) & (1 << 8)) ^ (((otn_ohp_alarms_rsp->dais_bus & 0x40) ? 1 : 0) << 8)) {
                if ((otn_ohp_alarms_rsp->dais_bus & 0x40)) {
                    sys_msa.internal_write_bit(0xb710 + 2 * dual, 8, 1);
                    sys_msa.internal_write_bit(0xb710 + 2 * dual + 1, 8, 1);
                    sys_msa.internal_write_bit(0xb730 + 2 * dual, 8, 1);
                    sys_msa.internal_write_bit(0xb730 + 2 * dual + 1, 8, 1);
                }
            }
            sys_msa.internal_write_bit(0xb700 + 2 * dual, 8, (otn_ohp_alarms_rsp->dais_bus & 0x40) ? 1 : 0);
            sys_msa.internal_write_bit(0xb700 + 2 * dual + 1, 8, (otn_ohp_alarms_rsp->dais_bus & 0x40) ? 1 : 0);

#ifdef HAS_DSP_DELAY
            utils::rtos::delay(10);
#endif
        }

        // otn_ohp_alarms_rsp = dsp_canopus.GetOtnOhpAlarms(framers[i], 3, (IPHI_GetOtnOhpAlarms_rsp_t *)&_poll_slow_buf); // Network Mapping
        otn_ohp_alarms_rsp = dsp_canopus.GetOtnOhpAlarms(framers[i], CANOPUS_IPHI_OH_MAP_LEVEL_FRAMER_OH_SEL_LINE, (IPHI_GetOtnOhpAlarms_rsp_t *)&_poll_slow_buf); // Network Mapping
        if (otn_ohp_alarms_rsp != NULL) {
            // ch1: 0x9280,0x9281,0x9282,0x9283,0x9284  ch2: 0x9285,0x9286,0x9287,0x9288,0x9289
            sys_msa.internal_bits_write(0x9280 + 5 * i, 0xff << 8, otn_ohp_alarms_rsp->ddeg_bus << 8);
            sys_msa.internal_bits_write(0x9280 + 5 * i, 0xff << 0, otn_ohp_alarms_rsp->dtim_bus << 0);
            sys_msa.internal_bits_write(0x9281 + 5 * i, 0xff << 8, otn_ohp_alarms_rsp->diae_bus << 8);
            sys_msa.internal_bits_write(0x9281 + 5 * i, 0xff << 0, otn_ohp_alarms_rsp->dbiae_bus << 0);
            sys_msa.internal_bits_write(0x9282 + 5 * i, 0xff << 8, otn_ohp_alarms_rsp->dbdi_bus << 8);
            sys_msa.internal_bits_write(0x9282 + 5 * i, 0xff << 0, otn_ohp_alarms_rsp->dltc_bus << 0);
            sys_msa.internal_bits_write(0x9283 + 5 * i, 0xff << 8, otn_ohp_alarms_rsp->dais_bus << 8);
            sys_msa.internal_bits_write(0x9283 + 5 * i, 0xff << 0, otn_ohp_alarms_rsp->doci_bus << 0);
            sys_msa.internal_bits_write(0x9284 + 5 * i, 0xff << 8, otn_ohp_alarms_rsp->dlck_bus << 8);
            sys_msa.internal_write_bit(0x9284 + 5 * i, 0, otn_ohp_alarms_rsp->dcsf ? 1 : 0);
            sys_msa.internal_write_bit(0x9284 + 5 * i, 1, otn_ohp_alarms_rsp->dplm ? 1 : 0);
            sys_msa.internal_write_bit(0x9284 + 5 * i, 2, otn_ohp_alarms_rsp->dmsim ? 1 : 0);
            if ((sys_msa.read(0xb580) & (1 << 11)) ^ (((otn_ohp_alarms_rsp->diae_bus & 0x80) ? 1 : 0) << 11)) {
                if (otn_ohp_alarms_rsp->diae_bus & 0x80) {
                    sys_msa.internal_write_bit(0xb590, 11, 1);
                    sys_msa.internal_write_bit(0xb5B0, 11, 1);
                }
            }
            sys_msa.internal_write_bit(0xb580, 11, (otn_ohp_alarms_rsp->diae_bus & 0x80) ? 1 : 0);
            if ((sys_msa.read(0xb580) & (1 << 10)) ^ (((otn_ohp_alarms_rsp->dbdi_bus & 0x80) ? 1 : 0) << 10)) {
                if (otn_ohp_alarms_rsp->dbdi_bus & 0x80) {
                    sys_msa.internal_write_bit(0xb590, 10, 1);
                    sys_msa.internal_write_bit(0xb5B0, 10, 1);
                }
            }
            sys_msa.internal_write_bit(0xb580, 10, (otn_ohp_alarms_rsp->dbdi_bus & 0x80) ? 1 : 0);
            if ((sys_msa.read(0xb580) & (1 << 9)) ^ (((otn_ohp_alarms_rsp->dais_bus & 0x80) ? 1 : 0) << 9)) {
                if (otn_ohp_alarms_rsp->dais_bus & 0x80) {
                    sys_msa.internal_write_bit(0xb590, 9, 1);
                    sys_msa.internal_write_bit(0xb5B0, 9, 1);
                }
            }
            sys_msa.internal_write_bit(0xb580, 9, (otn_ohp_alarms_rsp->dais_bus & 0x80) ? 1 : 0);
            if ((sys_msa.read(0xb580) & (1 << 8)) ^ (((otn_ohp_alarms_rsp->dais_bus & 0x40) ? 1 : 0) << 8)) {
                if (otn_ohp_alarms_rsp->dais_bus & 0x40) {
                    sys_msa.internal_write_bit(0xb590, 8, 1);
                    sys_msa.internal_write_bit(0xb5B0, 8, 1);
                }
            }
            sys_msa.internal_write_bit(0xb580, 8, (otn_ohp_alarms_rsp->dais_bus & 0x40) ? 1 : 0);

#ifdef HAS_DSP_DELAY
            utils::rtos::delay(10);
#endif
        }

        otn_gmp_alarms_rsp = dsp_canopus.GetOtnGmpAlarms(framers[i], (IPHI_GetOtnGmpAlarms_rsp_t *)&_poll_slow_buf);
        if (otn_gmp_alarms_rsp != NULL) {
            sys_msa.internal_write_bit(0x9082, 0 + 8 * i, otn_gmp_alarms_rsp->gmp_map2_dloomfi ? 1 : 0);
            sys_msa.internal_write_bit(0x9082, 1 + 8 * i, otn_gmp_alarms_rsp->gmp_map1_dloomfi ? 1 : 0);
            sys_msa.internal_write_bit(0x9082, 2 + 8 * i, otn_gmp_alarms_rsp->gmp_host_dloomfi ? 1 : 0);
            sys_msa.internal_write_bit(0x9082, 3 + 8 * i, otn_gmp_alarms_rsp->odu_map2_dloflom ? 1 : 0);
            sys_msa.internal_write_bit(0x9082, 4 + 8 * i, otn_gmp_alarms_rsp->odu_map1_dloflom ? 1 : 0);

#ifdef HAS_DSP_DELAY
            utils::rtos::delay(10);
#endif
        }
    }
#endif  // end of MIS_TOBE_DECIDED
}

#if HAS_ETHERNET
void DDM::getEthernetAlarms() {
    IPHI_GetEthernetAlarms_rsp_t _poll_slow_buf;
    IPHI_GetEthernetAlarms_rsp_t *ethernet_alarms_rsp;
    if (!dsp_canopus.isReady()) {
        return;
    }
#if MIS_TOBE_DECIDED
    uint8_t signal_type = app::msa::MSA::detect_signal_type();
    if (   signal_type == CANOPUS_IPHI_SIGNAL_TYPE_ST_100GEBA 
        || signal_type == CANOPUS_IPHI_SIGNAL_TYPE_ST_100GEBJSR 
        || signal_type == CANOPUS_IPHI_SIGNAL_TYPE_ST_100GEBJLR) {
        for (int i = 0; i < 4; i++) {
            if ((ec::dsp::dsp_mode::CANOPUS_MODE_200G_QPSK == sys_ddm.ddm_common_inram.dsp_mode) 
                || (ec::dsp::dsp_mode::CANOPUS_MODE_200G_16QAM_PS == sys_ddm.ddm_common_inram.dsp_mode)) {
                if (i != sys_ddm.dsp_use_channel_1 && i != sys_ddm.dsp_use_channel_2) {
                    continue;
                }
            }
            ethernet_alarms_rsp = dsp_canopus.GetEthernetAlarms(i, 1, (IPHI_GetEthernetAlarms_rsp_t *)&_poll_slow_buf); // Ingress
            if (ethernet_alarms_rsp != NULL) {
                sys_msa.internal_write_bit(0x90BA + i, 0, ethernet_alarms_rsp->pcs_align_status_n ? 1 : 0); // 0x90BA,0x90BB,0x90BC,0x90BD
                sys_msa.internal_write_bit(0x90BA + i, 1, ethernet_alarms_rsp->pcs_lf_detected ? 1 : 0);
                sys_msa.internal_write_bit(0x90BA + i, 2, ethernet_alarms_rsp->pcs_rf_detected ? 1 : 0);
                sys_msa.internal_write_bit(0x90BA + i, 3, ethernet_alarms_rsp->pcs_hi_ber ? 1 : 0);
                sys_msa.internal_write_bit(0x90BA + i, 4, ethernet_alarms_rsp->pcs_hi_ser ? 1 : 0);
            }
            ethernet_alarms_rsp = dsp_canopus.GetEthernetAlarms(i, 2, (IPHI_GetEthernetAlarms_rsp_t *)&_poll_slow_buf); // Engress
            if (ethernet_alarms_rsp != NULL) {
                sys_msa.internal_write_bit(0x90BA + i, 5, ethernet_alarms_rsp->pcs_align_status_n ? 1 : 0);
                sys_msa.internal_write_bit(0x90BA + i, 6, ethernet_alarms_rsp->pcs_lf_detected ? 1 : 0);
                sys_msa.internal_write_bit(0x90BA + i, 7, ethernet_alarms_rsp->pcs_rf_detected ? 1 : 0);
                sys_msa.internal_write_bit(0x90BA + i, 8, ethernet_alarms_rsp->pcs_hi_ber ? 1 : 0);
                sys_msa.internal_write_bit(0x90BA + i, 9, ethernet_alarms_rsp->pcs_hi_ser ? 1 : 0);
            }
        }
    }

    if (signal_type == CANOPUS_IPHI_SIGNAL_TYPE_ST_400GE) {
        ethernet_alarms_rsp = dsp_canopus.GetEthernetAlarms(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_X00GE, 1, (IPHI_GetEthernetAlarms_rsp_t *)&_poll_slow_buf); // Ingress
        if (ethernet_alarms_rsp != NULL) {
            sys_msa.internal_write_bit(0x90BA, 0, ethernet_alarms_rsp->pcs_align_status_n ? 1 : 0);
            sys_msa.internal_write_bit(0x90BA, 1, ethernet_alarms_rsp->pcs_lf_detected ? 1 : 0);
            sys_msa.internal_write_bit(0x90BA, 2, ethernet_alarms_rsp->pcs_rf_detected ? 1 : 0);
            sys_msa.internal_write_bit(0x90BA, 3, ethernet_alarms_rsp->pcs_hi_ber ? 1 : 0);
            sys_msa.internal_write_bit(0x90BA, 4, ethernet_alarms_rsp->pcs_hi_ser ? 1 : 0);
        }
        ethernet_alarms_rsp = dsp_canopus.GetEthernetAlarms(CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_X00GE, 2, (IPHI_GetEthernetAlarms_rsp_t *)&_poll_slow_buf); // Engress
        if (ethernet_alarms_rsp != NULL) {
            sys_msa.internal_write_bit(0x90BA, 5, ethernet_alarms_rsp->pcs_align_status_n ? 1 : 0);
            sys_msa.internal_write_bit(0x90BA, 6, ethernet_alarms_rsp->pcs_lf_detected ? 1 : 0);
            sys_msa.internal_write_bit(0x90BA, 7, ethernet_alarms_rsp->pcs_rf_detected ? 1 : 0);
            sys_msa.internal_write_bit(0x90BA, 8, ethernet_alarms_rsp->pcs_hi_ber ? 1 : 0);
            sys_msa.internal_write_bit(0x90BA, 9, ethernet_alarms_rsp->pcs_hi_ser ? 1 : 0);
        }
    } 
#endif   
}
#endif

void DDM::get_dsp_ism_status() {
    uint32_t value;
    IPHI_ReadRegister_rsp_t _poll_slow_buf;
    IPHI_ReadRegister_rsp_t *rsp;
    if (!dsp_canopus.isReady()) {
        return;
    }
    if(sys_ddm.ddm_common_inram.dsp_type == DSP_TYPE_CANOPUS) {
        rsp = dsp_canopus.ReadRegister(0x800002d0, (IPHI_ReadRegister_rsp_t *)&_poll_slow_buf);
        value = rsp->value;

#ifdef HAS_DSP_DELAY
        utils::rtos::delay(10);
#endif
        rsp = dsp_canopus.ReadRegister(value | 0x10000000, (IPHI_ReadRegister_rsp_t *)&_poll_slow_buf); // get dsp ism status
        sys_msa.internal_write(0x9007, rsp->value);
        if (rsp->value == 0xff) {
            sys_msa.internal_bits_write(0x9009, 0b11 << 4, 0b11 << 4); // set bit 5-4 DSP lock status
        } else {
            sys_msa.internal_bits_write(0x9009, 0b11 << 4, 0 << 4); // clear bit 5-4 DSP lock status
        }
    } else if(sys_ddm.ddm_common_inram.dsp_type == DSP_TYPE_DENEB) {
    }
#ifdef HAS_DSP_DELAY
    utils::rtos::delay(10);
#endif

#ifdef DEBUG
    // utils::debug::printf("get_dsp_ism_status=%x\n", rsp->value);
#endif
}

float DDM::siopCal() {
    app::vio::AIN tia_gain_xi(app::vio::AIN::ID::GA_XI);
    uint16_t tiaGainXI = tia_gain_xi.dval();
    float siopDbm = 0.0;
    float vol = tia_gain_xi.aval(); //(tiaGainXI / 4095.0) * 3.0;
    if (tiaGainXI < 0xfff) {
        siopDbm = ddm_other_inram.gc_x6Param * pow((double)vol, 6.0) +
                  ddm_other_inram.gc_x5Param * pow((double)vol, 5.0) +
                  ddm_other_inram.gc_x4Param * pow((double)vol, 4.0) +
                  ddm_other_inram.gc_x3Param * pow((double)vol, 3.0) +
                  ddm_other_inram.gc_x2Param * pow((double)vol, 2.0) +
                  ddm_other_inram.gc_x1Param * pow((double)vol, 1.0) +
                  ddm_other_inram.gc_x0Param ;
        // utils::debug::printf("tiaGainXI=%x, siopDbm=%10.4f, vol=%10.4f\n", tiaGainXI, siopDbm, vol);
    } else {
        return -40;
    }

#if SIOP_CTRL_LOOP_EN
    app::msa::siop_check_VOA_flag(siopDbm);
#endif    
    return siopDbm;
}

float DDM::siopCalTotal() {
#if SIOP_CTRL_LOOP_EN
    float ret = siopCal();
    app::vio::AIN GA_XI(app::vio::AIN::ID::GA_XI);
    float rx_power = getDDMRxPower();
    if (rx_power < -29.0f) {
        return -30;
    }
    if (GA_XI.aval() < 0.2f) {
        return 0;
    } else if (GA_XI.aval() > 1.6f) {
        if (ret - rx_power > 2) {
            return rx_power;
        }
    }
    ret += sys_ddm.siopCal_delta;
    // if (ret < -29.0f) {
    //     ret = -32.0f;
    // } else if (ret > 5.0f) {
    //     ret = 7.0f;
    // }
    return ret;
#else 
    return siopCal();
#endif
}

//direction:0 array increase, 1:decrease
template <typename T, typename U>
T DDM::linear_n(U *x, T *y, U input_x, uint16_t len, uint16_t max_len, uint8_t direction) {  
    if(len > max_len) return -1;
    T output;
    int i;
    if(direction == 1) /*dicrease*/{
        if (input_x < x[len-1]) //min: x[len-1]
            output = y[len-1] + (y[len-1] - y[len-2]) * (input_x - x[len-1]) / (x[len-1] - x[len-2]); //method 2
        else if (input_x > x[0]) // max: x[0]
            output = y[0] + (y[0] - y[1]) * (input_x - x[0]) / (x[0] - x[1]); //method 2
        else {
            for (i = 0; i < len-1; i++) {
                if (x[i] >= input_x && x[i + 1] <= input_x) {
                    output = y[i + 1] + (y[i] - y[i + 1]) * (input_x - x[i + 1]) / (x[i] - x[i + 1]);
                    break;
                }
            }
        }
    } else /*increase*/{
        if (input_x > x[len-1]) //max:x[len-1]
            output = y[len-1] + (y[len-1] - y[len-2]) * (input_x - x[len-1]) / (x[len-1] - x[len-2]); //method 2
        else if (input_x < x[0]) // min: x[0]
            output = y[0] + (y[1] - y[0]) * (input_x - x[0]) / (x[1] - x[0]); //method 2
        else {
            for (i = 0; i < len-1; i++) {
                if (x[i + 1] >= input_x && x[i] <= input_x) {
                    output = y[i] + (y[i + 1] - y[i]) * (input_x - x[i]) / (x[i + 1] - x[i]);
                    break;
                }
            }
        }        
    }

    return output;
}

#if HAS_OSNR_CALIBRATION

float DDM::get_min_osnr() {
    float min_osnr = 13.5;
    if (ec::dsp::dsp_mode::CANOPUS_MODE_200G_QPSK == sys_ddm.ddm_common_inram.dsp_mode) {
        min_osnr = 13.5;
    } else if (ec::dsp::dsp_mode::CANOPUS_MODE_200G_16QAM_PS == sys_ddm.ddm_common_inram.dsp_mode) {
        min_osnr = 15.5;
    } else if (ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_SDFEC == sys_ddm.ddm_common_inram.dsp_mode) {
        min_osnr = 21.5;
    } else if (ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_67Gbd == sys_ddm.ddm_common_inram.dsp_mode) {
        min_osnr = 19.7;
    }
    return min_osnr;
}

float DDM::OSNR_calc() {
    if (0xff != app::msa::MSA::read_sub(0x9007, app::msa::MSA::REG_TYPE::VENDOR_PRIVATE)) {
        return 0;
    }
    int16_t ddm_osnr_calibnum = sys_ddm.ddm_other_inram.num_calib;
    if(ddm_osnr_calibnum > DDM_OSNR_CALIBRATE_MAX_NUM || ddm_osnr_calibnum <= 0) return -1;
    float siopValue, mseValue =0, osnr_Value;
    uint8_t times = 5; //Average times for mseValue
    IPHI_GetLineIngressDspStatus_rsp_t line_status_buf;
    IPHI_GetLineIngressDspStatus_rsp_t *line_rsp;
    siopValue = siopCal();
    for(uint8_t i = 0; i < times; i++) {
        line_rsp = dsp_canopus.GetLineIngressDspStatus((IPHI_GetLineIngressDspStatus_rsp_t*)&line_status_buf);
        float mse_hi_dB = 10*log10(((float)(line_rsp->mse_hi))/2048);
        float mse_hq_dB = 10*log10(((float)(line_rsp->mse_hq))/2048);
        float mse_vi_dB = 10*log10(((float)(line_rsp->mse_vi))/2048);
        float mse_vq_dB = 10*log10(((float)(line_rsp->mse_vq))/2048);
        mseValue += ((mse_hi_dB + mse_hq_dB + mse_vi_dB + mse_vq_dB)/4);
    }
    mseValue = mseValue / times;
    float osnr_arr[DDM_OSNR_CALIBRATE_MAX_NUM];
    float siop_arr[DDM_OSNR_CALIBRATE_MAX_NUM];
    for(uint8_t i = 0; i < ddm_osnr_calibnum; i++) {
        // siop_arr[i] =   sys_ddm.ddm_OSNR_SIOP(i);
        // osnr_arr[i] =   sys_ddm.ddm_OSNR_xPARAM(i,4)* pow((double)mseValue, 4.0) +
        //                 sys_ddm.ddm_OSNR_xPARAM(i,3)* pow((double)mseValue, 3.0) +
        //                 sys_ddm.ddm_OSNR_xPARAM(i,2)* pow((double)mseValue, 2.0) +
        //                 sys_ddm.ddm_OSNR_xPARAM(i,1)* pow((double)mseValue, 1.0) +
        //                 sys_ddm.ddm_OSNR_xPARAM(i,0);
        siop_arr[i] =   sys_ddm.ddm_other_inram.osnr_calib[i].siop_re; 
        osnr_arr[i] =   sys_ddm.ddm_other_inram.osnr_calib[i].mse_xparam[0] * pow((double)mseValue, 4.0) +
                        sys_ddm.ddm_other_inram.osnr_calib[i].mse_xparam[1]* pow((double)mseValue, 3.0) +
                        sys_ddm.ddm_other_inram.osnr_calib[i].mse_xparam[2]* pow((double)mseValue, 2.0) +
                        sys_ddm.ddm_other_inram.osnr_calib[i].mse_xparam[3]* pow((double)mseValue, 1.0) +
                        sys_ddm.ddm_other_inram.osnr_calib[i].mse_xparam[4];

    }

    osnr_Value = linear_n(siop_arr, osnr_arr, siopValue, ddm_osnr_calibnum, DDM_OSNR_CALIBRATE_MAX_NUM, 1);
    //ADD osnr range(min and max) 
    if (osnr_Value < get_min_osnr()) osnr_Value = get_min_osnr();
    if (osnr_Value > 35) osnr_Value = 35;
    return osnr_Value;
}
#endif //end of #if HAS_OSNR_CALIBRATION


#if HAS_EQ_BALANCE
void DDM::calc_eq_xy(int32_t frequency, float *y, float *x) {
    float ret_x = 0;
    float ret_y = 0;
    float eq_y[12];
    float eq_x[12];
    int32_t eq_freq[12];
    for (int i =0; i<12; i++){
        eq_y[i] = sys_ddm.ddm_common_inram.eq_balance[i].y;
        eq_x[i] = sys_ddm.ddm_common_inram.eq_balance[i].x;
        eq_freq[i] = sys_ddm.ddm_common_inram.eq_balance[i].frequency;
    }
    ret_x = linear_n(eq_freq, eq_x, frequency, 9, 12, 0);    //increase
    ret_y = linear_n(eq_freq, eq_y, frequency, 9, 12, 0);    //increase

    if (ret_x > 0 && ret_y < 0) {
        ret_x = ret_x - ret_y;
        ret_y = 0;
    } else if (ret_x < 0 && ret_y > 0) {
        ret_y = ret_y - ret_x;
        ret_x = 0;
    } else if (ret_x < 0 && ret_y < 0) {
        if (ret_x > ret_y) {
            ret_x = ret_x - ret_y;
            ret_y = 0;
        } else {
            ret_y = ret_y - ret_x;
            ret_x = 0;
        }
    }
    *y = ret_y / 100.0f;
    *x = ret_x / 100.0f;
#if 0
    int32_t ret_x = 0;
    int32_t ret_y = 0;
    if (frequency < DDM_EQ_FREQUENCY(0)) {
        ret_y = DDM_EQ_Y(0) + (frequency - DDM_EQ_FREQUENCY(0)) * (DDM_EQ_Y(1) - DDM_EQ_Y(0)) / (DDM_EQ_FREQUENCY(1) - DDM_EQ_FREQUENCY(0));
        ret_x = DDM_EQ_X(0) + (frequency - DDM_EQ_FREQUENCY(0)) * (DDM_EQ_X(1) - DDM_EQ_X(0)) / (DDM_EQ_FREQUENCY(1) - DDM_EQ_FREQUENCY(0));
    } else if (frequency > DDM_EQ_FREQUENCY(9)) {
        ret_y = DDM_EQ_Y(8) + (frequency - DDM_EQ_FREQUENCY(8)) * (DDM_EQ_Y(9) - DDM_EQ_Y(8)) / (DDM_EQ_FREQUENCY(9) - DDM_EQ_FREQUENCY(8));
        ret_x = DDM_EQ_X(8) + (frequency - DDM_EQ_FREQUENCY(8)) * (DDM_EQ_X(9) - DDM_EQ_X(8)) / (DDM_EQ_FREQUENCY(9) - DDM_EQ_FREQUENCY(8));
    } else {
        for (int i = 0; i < 10; i++) {
            if (frequency >= DDM_EQ_FREQUENCY(i) && frequency <= DDM_EQ_FREQUENCY(i + 1)) {
                ret_y = DDM_EQ_Y(i) + (frequency - DDM_EQ_FREQUENCY(i)) * (DDM_EQ_Y(i+1) - DDM_EQ_Y(i)) / (DDM_EQ_FREQUENCY(i+1) - DDM_EQ_FREQUENCY(i));
                ret_x = DDM_EQ_X(i) + (frequency - DDM_EQ_FREQUENCY(i)) * (DDM_EQ_X(i+1) - DDM_EQ_X(i)) / (DDM_EQ_FREQUENCY(i+1) - DDM_EQ_FREQUENCY(i));
            }
        }
    }

    if (ret_x > 0 && ret_y < 0) {
        ret_x = ret_x - ret_y;
        ret_y = 0;
    } else if (ret_x < 0 && ret_y > 0) {
        ret_y = ret_y - ret_x;
        ret_x = 0;
    } else if (ret_x < 0 && ret_y < 0) {
        if (ret_x > ret_y) {
            ret_x = ret_x - ret_y;
            ret_y = 0;
        } else {
            ret_y = ret_y - ret_x;
            ret_x = 0;
        }
    }
    *y = (float)(ret_y / 100.0f);
    *x = (float)(ret_x / 100.0f);
#endif
}
#endif

DDM::DDM() {

}
void DDM::initializeAll() {
#if HAS_HARDCODE_HIGH_TERPERATURE_PROTECTION  
    sys_ddm.ddm_common_inram.temp_protect_en = 1;
    sys_ddm.ddm_common_inram.max_dsp_junction_temp = 100;            
    sys_ddm.ddm_common_inram.max_laser_case_temp = 82;            
    sys_ddm.ddm_common_inram.max_module_case_temp = 77;            
#endif

    uint8_t flag;
    s25fl064.read(  bd::flash::S25FL064::NVR_FLAGS_ADDR + bd::flash::S25FL064::NVR_DLD_FLAG, 
                    &flag, 
                    1);
    sys_msa.nvrDownloaded = bd::flash::S25FL064::NVR_DLD_FLAG_VAL == flag;
#if 0
    s25fl064.read(  bd::flash::S25FL064::CFG_FLAGS_ADDR + bd::flash::S25FL064::CFG_DLD_FLAG, 
                    &flag, 
                    1);
    sys_ddm.cfgTableDownloaded = bd::flash::S25FL064::CFG_DLD_FLAG_VAL == flag;
#endif
    s25fl064.read(  bd::flash::S25FL064::CFG_FLAGS_ADDR + bd::flash::S25FL064::CFG_NEW_DLD_FLAG, 
                    &flag, 
                    1);
    sys_ddm.cfgNewTableDownloaded = bd::flash::S25FL064::CFG_DLD_FLAG_VAL == flag;

    s25fl064.read(  bd::flash::S25FL064::CFG_ADDR_COMMON + bd::flash::S25FL064::cfg_version, 
                    (uint8_t *)&sys_ddm.cfg_version, 
                    4);

    if (is_hitless) {
        load_cfg_nvr_to_mcu_rom();
        return;
    }
    
    magic_version = DDM_MAGIC_VERSION;

    initializeCommon();
    initializeOther(true, true);
}


void DDM::load_cfg_nvr_to_mcu_rom() {
    mcu_flash.page_erase(mcu::flash::FLASH::NVR_ADDR_ON_MCU);
    uint64_t temp;
    if (sys_msa.nvrDownloaded) {
        for (int i = 0; i < (mcu::flash::FLASH::NVR_LEN_ON_MCU/8); i++) { // params_size= 8 bytes
            s25fl064.read(bd::flash::S25FL064::NVR_DATA_ADDR + i * 8, (uint8_t *)&temp, 8);
            mcu_flash.write_64Bits_with_check(mcu::flash::FLASH::NVR_ADDR_ON_MCU + i * 8, temp);
            // FeeWr(mcu::flash::FLASH::NVR_ADDR_ON_MCU + i * 8, temp);
            // while (FeeSta() & 0x01);
        }
    }
}

void DDM::initializeCommon() {
#ifdef DEBUG
    utils::debug::printf("DDM::initialize Common\n");
#endif
    load_cfg_nvr_to_mcu_rom();
    load_cfg_common_to_mcu_ram();

#if HAS_HARDCODE_HIGH_TERPERATURE_PROTECTION  
    sys_ddm.ddm_common_inram.temp_protect_en = 1;
    sys_ddm.ddm_common_inram.max_dsp_junction_temp = 100;            
    sys_ddm.ddm_common_inram.max_laser_case_temp = 82;            
    sys_ddm.ddm_common_inram.max_module_case_temp = 77;            
#endif
    
    tx_voa_shutdown = ddm_common_inram.txVoa_vmax == 0xffffffff? 7.0f:ddm_common_inram.txVoa_vmax;
    rxLosEn = true;
    sys_msa.internal_write_bit(0x90B7, 2, dsp_is_S02() ? 1 : 0);
}


uint32_t DDM::getOtherStartAddr() {
    uint32_t startAddr;
    if (ddm_common_inram.dsp_mode < ec::dsp::dsp_mode::MODE_MAX) {
        startAddr = bd::flash::S25FL064::mode2addr[ddm_common_inram.dsp_mode];
        if (startAddr != 0xffff) {   //reserved
            return startAddr;
        }
    } 
    return bd::flash::S25FL064::CFG_ADDR_C_200G_QPSK;
}


void DDM::initializeOther(bool overwrite_all, bool overwrite_900b) {
#ifdef DEBUG
    utils::debug::printf("DDM::initializeOther\n");
#endif
    load_cfg_other_to_mcu_ram();

    //check hrx_mapping, htx_mapping            
    if(!cfg_val_arr_is_valid((uint8_t*)ddm_other_inram.hrx_mapping, 0, 3, IS_INT16, 4)
        || !cfg_val_arr_is_valid((uint8_t*)ddm_other_inram.htx_mapping, 0, 3, IS_INT16, 4)) {
        ddm_other_inram.hrx_mapping[0] = 1;
        ddm_other_inram.hrx_mapping[1] = 0;
        ddm_other_inram.hrx_mapping[2] = 2;
        ddm_other_inram.hrx_mapping[3] = 3;
        ddm_other_inram.htx_mapping[0] = 1;
        ddm_other_inram.htx_mapping[1] = 0;
        ddm_other_inram.htx_mapping[2] = 2;
        ddm_other_inram.htx_mapping[3] = 3;
    }
#if 0
    // check line_mapping(by signal_type)
    for (int i = 0; i < 4; i++) {
        if (ddm_other_inram.signal_type[i]) {
            if (ddm_other_inram.signal_type[i] == CANOPUS_IPHI_SIGNAL_TYPE_ST_OTL) {
                ddm_other_inram.line_mapping[i] = CANOPUS_IPHI_LINE_MAPPING_GMP_CP;
            } else if (ddm_other_inram.signal_type[i] == CANOPUS_IPHI_SIGNAL_TYPE_ST_FLEXO) {
                ddm_other_inram.line_mapping[i] = CANOPUS_IPHI_LINE_MAPPING_GMP_P;
            } 
        }
    }
#endif
    
    if (0xffff == ddm_other_inram.host_ingress_lane_polarity){
        ddm_other_inram.host_ingress_lane_polarity = 0x99;
    }

    //check host_modulation
    if(is_above_200G()) {
        ddm_other_inram.host_modulation = 0;   //only pam4
    } 

    if(CANOPUS_IPHI_HOST_MODULATION_HM_NRZ == ddm_other_inram.host_modulation){
        low_eye = ddm_common_inram.nrz_low_eye;
        high_eye = ddm_common_inram.nrz_high_eye;
        memcpy(host_ingress_filter_coefficients, ddm_common_inram.nrz_host_ingress_filter_coefficients, sizeof(host_ingress_filter_coefficients));
    } else {
        low_eye = ddm_common_inram.pam4_low_eye;
        high_eye = ddm_common_inram.pam4_high_eye;
        memcpy(host_ingress_filter_coefficients, ddm_common_inram.pam4_host_ingress_filter_coefficients, sizeof(host_ingress_filter_coefficients));
    }

    if (ddm_other_inram.tecTargetTemp < 0.01f || ddm_other_inram.tecTargetTemp > 60)
        ddm_other_inram.tecTargetTemp = (float)52.0f;
    for (int i=0; i<4; i++){
        if(0xffff == ddm_other_inram.Gain[i]){
            ddm_other_inram.Gain[i] = 128;
        }
    }
    
    ddm_other_inram.default_ph_xi_dac = ddm_other_inram.default_ph_xi_dac < 0 ? 2.0 : ddm_other_inram.default_ph_xi_dac;
    ddm_other_inram.default_ph_xq_dac = ddm_other_inram.default_ph_xq_dac < 0 ? 2.0 : ddm_other_inram.default_ph_xq_dac;
    ddm_other_inram.default_ph_xp_dac = ddm_other_inram.default_ph_xp_dac < 0 ? 2.0 : ddm_other_inram.default_ph_xp_dac;
    ddm_other_inram.default_ph_yi_dac = ddm_other_inram.default_ph_yi_dac < 0 ? 2.0 : ddm_other_inram.default_ph_yi_dac;
    ddm_other_inram.default_ph_yq_dac = ddm_other_inram.default_ph_yq_dac < 0 ? 2.0 : ddm_other_inram.default_ph_yq_dac;
    ddm_other_inram.default_ph_yp_dac = ddm_other_inram.default_ph_yp_dac < 0 ? 2.0 : ddm_other_inram.default_ph_yp_dac;

    if (ddm_other_inram.avs_ratio == 0 || ddm_other_inram.avs_ratio >= 250) {
        ddm_other_inram.avs_ratio = ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_200G_QPSK ? 35 : 60;
    }

#if TRACE_TONE_EN
    if (ddm_other_inram.mi_mode_sel == 0xffff && ddm_other_inram.mi_target == 0xffff) {
        ddm_other_inram.trace_tone_enable = 0;
        ddm_other_inram.mi_mode_sel = 1;
        ddm_other_inram.trace_tone_enable = 0;
        ddm_other_inram.mi_target = 5;
        ddm_other_inram.mi_target_error = 5;
    }
    if (ddm_other_inram.mi_coeff_b_5 > 1 || ddm_other_inram.mi_coeff_b_5 < 0) {
      
        ddm_other_inram.mi_coeff_k_5 = 0.5471;
        ddm_other_inram.mi_coeff_b_5 = 0.02;
        ddm_other_inram.mi_coeff_k_10 = 0.5339;
        ddm_other_inram.mi_coeff_b_10 = 0.04;
    }
#endif
    rx_voa_turnon_vol = ddm_other_inram.rxvoa_vol[6] ==0xffffffff? 3.3f: ddm_other_inram.rxvoa_vol[6];
    
    los_thres = 5;
    set_host_lane_use_flag();
    txPowerTarget = ddm_other_inram.TxPowerTargetDefault;
    app::msa::MSA::internal_write(0xb410, (int16_t)(txPowerTarget * 100));
    loadRegisterFromConfig(overwrite_all, overwrite_900b); // place at the end
}


void DDM::load_cfg_common_to_mcu_ram() {
    uint64_t temp_8bytes;
    uint16_t temp_2bytes;
    uint8_t temp_1bytes;
    uint16_t struct_len = sizeof(DDM_COMMON_V1);
#ifdef DEBUG
    utils::debug::printf("common params size = %d\n", struct_len);
#endif
    // initialize default value
    memset((void*)&ddm_common_inram, 0, sizeof(DDM_COMMON_V1));
    memcpy((void*)&ddm_common_inram, &ddm_common_v1_default, struct_len);
    // update value if downloaded
    if(sys_ddm.cfgNewTableDownloaded) {
        memset((void*)&ddm_common_inram, 0, sizeof(DDM_COMMON_V1));
        s25fl064.read(bd::flash::S25FL064::CFG_ADDR_COMMON, (uint8_t *)&ddm_common_inram, sizeof(DDM_COMMON_V1));
        #if 0 
        DDM_COMMON_V1 *ddm_common_ram_ptr = &ddm_common_inram;
        int index = 0;
        for (; index < struct_len/8; index++) { // 8bytes
            s25fl064.read(bd::flash::S25FL064::CFG_ADDR_COMMON + index * 8, (uint8_t *)&temp_8bytes, 8); // old is CFG_TABLE_START_ADDR
            memcpy((void*)((char*)ddm_common_ram_ptr + index * 8),(uint8_t *)&temp_8bytes, 8);
            // if (index * 8 > sizeof(DDM_COMMON_V1)) break;
        }
        if(struct_len % 8) {
            int index2 = index * 8;
            for (; index2 < struct_len; index2++) { // 1bytes
                s25fl064.read(bd::flash::S25FL064::CFG_ADDR_COMMON + index2 * 1, (uint8_t *)&temp_1bytes, 1); // old is CFG_TABLE_START_ADDR
                memcpy((void*)((char*)ddm_common_ram_ptr + index2*1),(uint8_t *)&temp_1bytes,1);
                // if (index2 > sizeof(DDM_COMMON_V1)) break;
            }            
        }  
        #endif      
    }
#ifdef DEBUG
    utils::debug::printf("common params load completed\n");
#endif
}

void DDM::store_cfg_common_to_exflash() {
    uint16_t struct_len = sizeof(DDM_COMMON_V1);
#ifdef DEBUG
    utils::debug::printf("common params size = %d\n", struct_len);
#endif
    s25fl064.erase_sector(bd::flash::S25FL064::CFG_ADDR_COMMON / bd::flash::S25FL064::SECTOR_SIZE);
    s25fl064.program(bd::flash::S25FL064::CFG_ADDR_COMMON, sys_msa._cfp_cfg_common_ptr, struct_len);
#ifdef DEBUG
    utils::debug::printf("common params store completed\n");
#endif
}

void DDM::load_cfg_other_to_mcu_ram() {
    uint64_t temp_8bytes;
    uint16_t temp_2bytes;
    uint8_t temp_1bytes;
    uint16_t struct_len = sizeof(DDM_OTHER_V1);
#ifdef DEBUG
    utils::debug::printf("other params size = %d\n", struct_len);
#endif
    // initialize default value
    memset((void*)&ddm_other_inram, 0, sizeof(DDM_OTHER_V1));
    memcpy((void*)&ddm_other_inram, &ddm_other_v1_default, struct_len);
    // update value if downloaded
    if(sys_ddm.cfgNewTableDownloaded) {
        memset((void*)&ddm_other_inram, 0, sizeof(DDM_OTHER_V1));
        uint32_t startAddr = getOtherStartAddr();
        s25fl064.read(startAddr, (uint8_t *)&ddm_other_inram, sizeof(DDM_OTHER_V1));
        #if 0
        DDM_OTHER_V1 *ddm_other_ram_ptr = &ddm_other_inram; 
        int index = 0;
        for (; index < struct_len/8; index++) { // 8bytes
            s25fl064.read(startAddr + index * 8, (uint8_t *)&temp_8bytes, 8); // old is CFG_TABLE_START_ADDR
            memcpy((void*)((char*)ddm_other_ram_ptr + index * 8),(uint8_t *)&temp_8bytes, 8);
            // if (index * 8 > sizeof(DDM_OTHER_V1)) break;
        }
        if(struct_len % 8) {
            int index2 = index * 8;
            for (; index2 < struct_len; index2++) { // 1bytes
                s25fl064.read(startAddr + index2 * 1, (uint8_t *)&temp_1bytes, 1); // old is CFG_TABLE_START_ADDR
                memcpy((void*)((char*)ddm_other_ram_ptr + index2*1),(uint8_t *)&temp_1bytes,1);
                // if (index2 > sizeof(DDM_OTHER_V1)) break;
            }            
        }
        #endif        
    }
#ifdef DEBUG
    utils::debug::printf("other params load completed\n");
#endif
}

void DDM::store_cfg_other_to_exflash() {
    uint16_t struct_len = sizeof(DDM_OTHER_V1);
#ifdef DEBUG
    utils::debug::printf("other params size = %d\n", struct_len);
#endif
    uint32_t startAddr = getOtherStartAddr();
    s25fl064.erase_sector(startAddr / bd::flash::S25FL064::SECTOR_SIZE);
    s25fl064.program(startAddr, sys_msa._cfp_cfg_other_ptr, struct_len);
#ifdef DEBUG
    utils::debug::printf("other params store completed\n");
#endif
}


bool DDM::dsp_is_S02() {
    return sys_ddm.ddm_common_inram.dsp_version_id == 2;
}

uint32_t DDM::ddm_pow10(uint8_t n) {
    uint32_t m = 1;
    for (uint8_t i = 0; i < n; i++) {
        m *= 10;
    }
    return m;
}

template <typename T>
bool DDM::cfg_value_is_valid(uint8_t* val_ptr, T min, T max,  uint8_t data_type) {
    if(IS_DOUBLE == data_type) {
        double temp;
        memcpy((uint8_t*)&temp, val_ptr, sizeof(double));
        if(temp < min || temp > max) return false;
    } else if (IS_FLOAT32 == data_type) {
        float temp;
        memcpy((uint8_t*)&temp, val_ptr, sizeof(float));
        if(temp < min || temp > max) return false;
    } else if (IS_INT16 == data_type) {
        int16_t temp;
        memcpy((uint8_t*)&temp, val_ptr, sizeof(int16_t));
        if(temp < min || temp > max) return false;
    } else if (IS_INT32 == data_type) {
        int32_t temp;
        memcpy((uint8_t*)&temp, val_ptr, sizeof(int32_t));
        if(temp < min || temp > max) return false;
    } else {
        return false;
    }
    return true;
}

template <typename T>
bool DDM::cfg_val_arr_is_valid(uint8_t* val_ptr, T min, T max,  uint8_t data_type, uint8_t arr_len) {
    if(IS_DOUBLE == data_type) {
        double temp;
        for(int i; i < arr_len; i++){
            memcpy((uint8_t*)&temp, val_ptr + i*sizeof(double), sizeof(double));
            if(temp < min || temp > max) return false;
        }
    } else if (IS_FLOAT32 == data_type) {
        float temp;
        for(int i; i < arr_len; i++){
            memcpy((uint8_t*)&temp, val_ptr + i*sizeof(float), sizeof(float));
            if(temp < min || temp > max) return false;
        }
    } else if (IS_INT16 == data_type) {
        int16_t temp;
        for(int i; i < arr_len; i++){
            memcpy((uint8_t*)&temp, val_ptr + i*sizeof(int16_t), sizeof(int16_t));
            if(temp < min || temp > max) return false;
        }
    } else if (IS_INT32 == data_type) {
        int32_t temp;
        for(int i; i < arr_len; i++){
            memcpy((uint8_t*)&temp, val_ptr + i*sizeof(int32_t), sizeof(int32_t));
            if(temp < min || temp > max) return false;
        }
    } else {
        return false;
    }
    return true;
}
void DDM::loadRegisterFromConfig(bool overwrite_all, bool overwrite_900b) {
    if (overwrite_900b) {    
        app::msa::init_900B();
    }
    if (overwrite_all) {
        app::msa::init_9001();
        app::msa::init_9002();
        app::msa::init_9003();
        app::msa::init_9004();
        app::msa::init_9005();
        app::msa::init_9006();
        app::msa::init_9012();
    }
}
#if 0
void DDM::loadRegisterFromConfig(bool overwrite_all) {
    if (overwrite_all) {
        app::msa::init_900B();
        app::msa::init_9006();
        app::msa::init_9005();
        app::msa::init_9000();
        app::msa::init_9020();
        // set_host_lane_use_flag();
    }
    app::msa::MSA::internal_bits_write(0x900b, 0x3 << 5, sys_ddm.ltx_osr << 5);
    app::msa::MSA::internal_bits_write(0x900b, 0x3 << 3, sys_ddm.lrx_osr << 3);

    // should use 0x900b and these registers to configure DSP
    app::msa::MSA::internal_write(0x9013, (uint16_t)sys_ddm.vga);
    app::msa::MSA::internal_write(0x9024, sys_ddm.roll_off_factor[0]);
    app::msa::MSA::internal_write(0x9025, sys_ddm.pulse_shaping_filter[0]);
    app::msa::MSA::internal_write(0x902D, sys_ddm.high_sr_pre_emphasis_enable[0] ? 1 : 0);
    app::msa::MSA::internal_write(0x9028, sys_ddm.high_sr_pre_emphasis_coefficients[0][0]);
    app::msa::MSA::internal_write(0x9029, sys_ddm.high_sr_pre_emphasis_coefficients[0][1]);
    app::msa::MSA::internal_write(0x902A, sys_ddm.high_sr_pre_emphasis_coefficients[0][2]);
    app::msa::MSA::internal_write(0x9026, sys_ddm.high_sr_pre_emphasis_coefficients[0][3]); // on-demand
    app::msa::MSA::internal_write(0x9027, sys_ddm.high_sr_pre_emphasis_coefficients[0][4]); // on-demand
    app::msa::MSA::internal_write(0x902B, sys_ddm.high_sr_pre_emphasis_coefficients[0][5]); // on-demand
    app::msa::MSA::internal_write(0x902C, sys_ddm.high_sr_pre_emphasis_coefficients[0][6]); // on-demand

    app::msa::MSA::internal_write(0xb410, (int16_t)(sys_ddm.txPowerTarget * 100));
    app::msa::MSA::internal_write(0x901D, sys_ddm.avs_step << 8 | sys_ddm.avs_ratio);

    app::msa::MSA::internal_bits_write(0x9014, 0xff << 8, sys_ddm.line_fec << 8);
    app::msa::MSA::internal_bits_write(0x9014, 0xff << 0, sys_ddm.pilot_symbol_separation << 0);

    app::msa::MSA::internal_bits_write(0x9015, 0x3f << 10, sys_ddm.line_shaping << 10);
    app::msa::MSA::internal_bits_write(0x9015, 0x3ff << 0, (sys_ddm.bcd_mode / 100) << 0);

#if TRACE_TONE_EN
    app::msa::MSA::internal_write(0x9072, ((sys_ddm.mi_control_mode_sel & 0x1) << 15) | ((sys_ddm.mi_target & 0xf) << 11) |
                                              ((sys_ddm.trace_tone_enable & 0x1) << 10)); // trace tone enabled by default.
#endif

    app::msa::MSA::internal_write(0x907D, sys_ddm.host_ingress_lane_polarity); // on-demand
}
#endif

bool DDM::set_host_lane_use_flag() {
    for (int i = 0; i < 4; i++) {
        if(0 != sys_ddm.ddm_other_inram.signal_type[i]){
            dsp_used_framer[i] = 1;
            host_ingress_lane_use_flag[ddm_other_inram.htx_mapping[i]*2] = 1;
            host_ingress_lane_use_flag[ddm_other_inram.htx_mapping[i]*2 +1] = 1;
            host_egress_lane_use_flag[ddm_other_inram.hrx_mapping[i]*2] = 1;
            host_egress_lane_use_flag[ddm_other_inram.hrx_mapping[i]*2 +1] = 1;

            // continue;
        } else {
            dsp_used_framer[i] = 0; 
            host_ingress_lane_use_flag[ddm_other_inram.htx_mapping[i]*2] = 0;
            host_ingress_lane_use_flag[ddm_other_inram.htx_mapping[i]*2 +1] = 0;
            host_egress_lane_use_flag[ddm_other_inram.hrx_mapping[i]*2] = 0;
            host_egress_lane_use_flag[ddm_other_inram.hrx_mapping[i]*2 +1] = 0;

        }        
    }
#ifdef DEBUG
    for (int i = 0; i < 8; i++) {
        utils::debug::printf("%d", host_ingress_lane_use_flag[i]);
    }
#endif
    return true;
}

float DDM::dbm2mw(float dbm) {
    return (float)pow(10.0f, (float)dbm / 10.0f);
}

float DDM::mw2dbm(float mw) {
    return (float)(10 * log10(mw));
}

void DDM::changeDoubleWordOrder(uint8_t *src, uint16_t len) {
    uint8_t tempBuf[4] = {0};
    uint16_t i, size;
    size = len / 4;
    for (i = 0; i < size; i++) {
        tempBuf[0] = src[i * 4 + 3];
        tempBuf[1] = src[i * 4 + 2];
        tempBuf[2] = src[i * 4 + 1];
        tempBuf[3] = src[i * 4 + 0];

        src[i * 4 + 0] = tempBuf[0];
        src[i * 4 + 1] = tempBuf[1];
        src[i * 4 + 2] = tempBuf[2];
        src[i * 4 + 3] = tempBuf[3];
    }
}
/*
enum dsp_mode { CANOPUS_MODE_200G_QPSK = 0,
                CANOPUS_MODE_200G_16QAM_PS,
                CANOPUS_MODE_400G_16QAM_SDFEC,
                CANOPUS_MODE_400G_16QAMps_67Gbd,
                CANOPUS_MODE_400G_16QAMps_69Gbd,
                CANOPUS_MODE_400G_16QAM_ZR_400GE, 
                CANOPUS_MODE_400G_16QAM_ZR_4x100GE,
                DENEB_MODE_400G_16QAM_ZR = 16,
                DENEB_MODE_100G_QPSK_OpenZR_Plus,
                DENEB_MODE_200G_QPSK_OpenZR_Plus,
                DENEB_MODE_300G_8QAM_OpenZR_Plus,
                DENEB_MODE_400G_16QAM_OpenZR_Plus,
                DENEB_MODE_100G_QPSK_OpenRoadm,
                DENEB_MODE_200G_16QAM_OpenRoadm,
                DENEB_MODE_200G_QPSK_OpenRoadm,
                DENEB_MODE_300G_8QAM_OpenRoadm,
                DENEB_MODE_400G_16QAM_OpenRoadm,
                MODE_MAX,
                };

*/
bool DDM::is_above_200G() {
    if(ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_SDFEC == ddm_common_inram.dsp_mode
        ||ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_67Gbd == ddm_common_inram.dsp_mode
        ||ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_69Gbd == ddm_common_inram.dsp_mode
        ||ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR_400GE == ddm_common_inram.dsp_mode
        ||ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR_4x100GE == ddm_common_inram.dsp_mode
        ||ec::dsp::dsp_mode::DENEB_MODE_400G_16QAM_ZR == ddm_common_inram.dsp_mode
        ||ec::dsp::dsp_mode::DENEB_MODE_300G_8QAM_OpenZR_Plus == ddm_common_inram.dsp_mode
        ||ec::dsp::dsp_mode::DENEB_MODE_400G_16QAM_OpenZR_Plus == ddm_common_inram.dsp_mode
        ||ec::dsp::dsp_mode::DENEB_MODE_300G_8QAM_OpenRoadm == ddm_common_inram.dsp_mode
        ||ec::dsp::dsp_mode::DENEB_MODE_400G_16QAM_OpenRoadm == ddm_common_inram.dsp_mode
        ) {
        return true;
    }
    return false;
}

} // namespace ddm
} // namespace app
