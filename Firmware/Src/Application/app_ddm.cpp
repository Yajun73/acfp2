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
#include "app_ddm.h"

#if defined(MCU_MAIN) 
#include "app_odcc.h"
#include "app_debug.h"
#include "app_msa.h"
#include "app_odcc.h"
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
#include "util_abc.h"
#include "bd_ad5668.h"
#endif

using namespace ec::dsp;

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
    .tx_pwr_temp_c_en = 0,
    .tx_pwr_offset_temp = {-6.5f,-7.1f,-7.2f},
    .rx_pwr_c_en = 0,
    .rx_pwr_c_ddmpower = {-6.5f,-7.1f,-7.2f},
    //VCC linefit coeffs
    .vccK = 0.9638,
    .vccB = 0.1833,
    //Tx VOA Att sweep
    .txVoa_vmin = 0,
    .txVoa_v = {1,2,2.5,3,5},
    .txVoa_vmax = 7,
    .txVoa_amin = 0,
    .txVoa_a = {0,1,2,3,4},
    .txVoa_amax = 0,
    .vb_k = -0.699257, //vb_x_k,vb_y_k
    .vb_b = 144.7417, //vb_x_b,vb_y_b
    //Temperature protect
    .temp_protect_en = 1,
    .max_dsp_junction_temp = 100,
    .max_laser_case_temp = 82,
    .max_module_case_temp = 77,
    //SetHostIngressFilterCoefficients_NRZ
    .nrz_low_eye = 1000,
    .nrz_high_eye = 2000,
    .nrz_host_ingress_filter_coefficients = {{-50,380,15}},
    //SetHostIngressFilterCoefficients_PAM4
    .pam4_low_eye = 1000,
    .pam4_high_eye = 2000,
    .pam4_host_ingress_filter_coefficients = {{-50,380,15}},
    //EQ compensation
    .num_of_EQ_freq = 0,
    .eq_balance ={{0,0,0}},
    .cdm_type = 0,
    .module_case_overtemp = 75,
    .tx_pwr_chan_c_en = 0,
    .tx_pwr_c_chan = {1,369,777},
    .tx_pwr_offset_chan = {0,0,0},
};

DDM_OTHER_V1 ddm_other_v1_default = {
    .crc32_other = 0,
    //SetHostBallMap
    .hrx_mapping = {0,1,2,3},
    .htx_mapping = {0,1,2,3},
    //SetTransceiverMode
    .path = 0,
    .line_fec = 1,
    .pilot_symbol_separation = 20,
    .line_shaping = 0,
    .line_modulation = 4,
    .bcd_mode = 18000,
    .ltx_osr = 1,
    .lrx_osr = 1,
    .reference_clock = 0,
    .signal_type = {1,0,1,0},
    .line_mapping = {6,0,6,0},
    .host_modulation = 0,
    //SetHostEgressLanePolarity
    .host_engress_lane_polarity = 251,
    //SetHostIngressLanePolarity
    .host_ingress_lane_polarity = 153,
    //Rx los threshold
    .rxLosSrc = 0,
    .rxLosAssert = -32,   // dbm
    .rxLosDeassert = -30, // dbm
    //case temp
    .temp_K = 0.97660628,
    .temp_B = -10.2273,
    //SetLineEgressHighSrPulseShaping
    .roll_off_factor = 2,
    .pulse_shaping_filter = 1,
    //SetLineEgressHighSrLaneAmplitude, SetLineEgressLowSrLaneAttenuation
    .lane_amp_atte = 39321,
    //SetLineEgressHighSrLaneSkew, SetLineEgressLowSrLaneSkew
    .lane_skew = {0,-26,87,123},
    //SetLineEgressHighSrPreEmphasis, SetLineEgressLowSrFilterCoefficients
    .high_low_sr_pre_emphasis_coeffs = {-4,6,-28,120,-28,6,-4},
    //SetLineIngressSkew
    .polarization_h_skew = -6,
    .polarization_v_skew = 14,
    //SetLineIngressAgcConfig
    .signal_reference = 28,
    //CDM Driver
    .Gain = {100,100,100,100},
    .PeakingDetector = {80,80,80,80},
    .PeakControl = 20,
    .VDR_bias_vol = 4.5,
    .tecTargetTemp = 50,
    .vga = 393,
    .TxPowerTargetDefault = -8,
    .default_ph_xi_dac = 2.2,
    .default_ph_xq_dac = 2.2,
    .default_ph_xp_dac = 2.2,
    .default_ph_yi_dac = 2.2,
    .default_ph_yq_dac = 2.2,
    .default_ph_yp_dac = 2.2,
    .tia_oa_xi = 0.8,
    .tia_oa_xq = 0.8,
    .tia_oa_yi = 0.8,
    .tia_oa_yq = 0.8,
    .tia_peaking_xi = 0.4,
    .tia_peaking_xq = 0.4,
    .tia_peaking_yi = 0.4,
    .tia_peaking_yq = 0.4,
    .tia_ga_min = 0.4,
    .tia_ga_max = 2.2,
    .avs_ratio = 35,
    //Siop polynomial fit coeff
    .gc_x6Param = 0,
    .gc_x5Param = 0,
    .gc_x4Param = 12.0171633518973, 
    .gc_x3Param = -59.1949505842963,
    .gc_x2Param = 106.265631436303,
    .gc_x1Param = -100.074526472469,  
    .gc_x0Param = 24.7939559421314,
    //RX VOA loop
    .rxvoa_att = {20.37, 13.21, 8.08, 4.32, 1.78, 0.4, 0},    
    .rxvoa_vol = {0.9, 1.3, 1.7, 2.1 ,2.5, 2.9, 3.3},
    .rxvoa_siop_target = -10,
    .siop_high_alarm = 3,
    .siop_high_warning = 0,
    .siop_low_warning = -25,
    .siop_low_alarm = -30,
    //Trace Tone ctrl
    .trace_tone_enable = 0,
    .mi_mode_sel = 0,
    .mi_loop_enable = 0,
    .mi_target = 5,
    .mi_target_error = 5,
    .mi_coeff_k_5 = 0.2173,
    .mi_coeff_b_5 = 0.0382,
    .mi_coeff_k_10 = 0.236,
    .mi_coeff_b_10 = 0.0734,
    //OSNR Monitor by MSE
    .num_calib = 0,
    .osnr_calib = {{0,{0}}},
    //SOA
    .soa_default_current = 400,
    .soa_fit_coeff_a2 = 4.36484258098549,
    .soa_fit_coeff_a1 = -1685.69395416758,
    .soa_fit_coeff_a0 = 163152.9547,
    .osnr_cali_type = 0,
    .vga_parent = 393,
    .demodCalcFactor_child = 156,
    .demodCalcFactor_parent = 156,

};

const uint16_t BCD_C_200G_QPSK[] = { //unit:10ps/nm   
    240, 300, 400, 600, 720, 800, 1000, 1100, 1300, 1400, 1600, 1800, 
    2000, 2200, 2400, 2600, 2900, 3200, 3500, 3800, 4000,
};

const uint16_t BCD_C_200G_16QAM_PS[] = { //unit:10ps/nm 
    600, 900, 1200, 1440, 1800, 2000, 2400,
};

const uint16_t BCD_C_400G_16QAM_SDFEC[] = { //unit:10ps/nm 
    240, 300, 400, 600, 720, 800, 1000, 1100, 1300, 1400, 1600, 1800, 
    2000, 2200, 2400, 2600, 2900, 3200, 3500, 3800, 4000,
};

const uint16_t BCD_C_400G_16QAMps_67Gbd[] ={//unit:10ps/nm 
    240, 300, 400, 600, 720, 800, 1080, 1300, 1400, 1600, 1800, 
    2000, 2400, 2600, 2900, 3200, 3600,
};
const uint16_t BCD_C_400G_16QAM_ZR_400GE[] = { //unit:10ps/nm 
    240, 480,
};
const uint16_t BCD_C_300G_16QAMps[] ={//unit:10ps/nm 
    240, 300, 400, 600, 720, 800, 1080, 1300, 1400, 1600, 1800, 
    2000, 2400,
};
//for alpha,beta001,beta002
const uint8_t HOST_EG_POLARITY_V1 = 251; //decided by hardware -version 0b11111011
const uint8_t HOST_ING_POLARITY_V1 = 153;//decided by hardware -version 0b10011001
const uint8_t HOST_EG_DSP2CON_V1[8] = {0,1,2,3,5,4,7,6}; //idx: dsp_TXDATA_PIN_NUM, val: con_TX_PIN_NUM
const uint8_t HOST_EG_CON2DSP_V1[8] = {0,1,2,3,5,4,7,6}; //idx: con_TX_PIN_NUM, val: dsp_TXDATA_PIN_NUM
const uint8_t HOST_ING_DSP2CON_V1[8] = {1,0,2,3,4,5,7,6}; //idx: dsp_RXDATA_PIN_NUM, val: con_RX_PIN_NUM
const uint8_t HOST_ING_CON2DSP_V1[8] = {1,0,2,3,4,5,7,6}; //idx: con_RX_PIN_NUM, val: dsp_RXDATA_PIN_NUM

DDM::DDM() {

    initializeAll();

}

void DDM::init_hardware_version_id() {

    #if 0
    if(0xff == mcu_flash.hardware_version_id()) { //first initialize
        app::vio::AIN hw_version_adc(app::vio::AIN::ID::HW_VER_ADC);
        float hw_ver_aval = hw_version_adc.aval();
        if (hw_ver_aval <= 0.15 && hw_ver_aval >=0.05) {
            hw_version_id = 0;
        } else if (hw_ver_aval <= 0.353 && hw_ver_aval >=0.314) {
            hw_version_id = 1;
        }
        mcu_flash.hardware_version_id(hw_version_id);
    }
    hw_version_id = mcu_flash.hardware_version_id();
    #endif
    app::vio::AIN hw_version_adc(app::vio::AIN::ID::HW_VER_ADC);
    float hw_ver_aval = hw_version_adc.aval();
    flag_hwVer3FromBeta01 = 0;
    if (hw_ver_aval >=0.0 && hw_ver_aval < 0.2) {
        hw_version_id = 0;
        dsp_encryption_type = 0;
    } else if (hw_ver_aval >=0.2 && hw_ver_aval < 0.3 ) {
        hw_version_id = 1;
        dsp_encryption_type = 1;
    } else if (hw_ver_aval >=0.3 && hw_ver_aval < 0.4 ) {
        hw_version_id = 1;
        dsp_encryption_type = 0;
    } else if (hw_ver_aval >=0.4 && hw_ver_aval < 0.5 ) {
        hw_version_id = 2;
        dsp_encryption_type = 1;
    } else if (hw_ver_aval >=0.5 && hw_ver_aval < 0.6 ) {
        hw_version_id = 2;
        dsp_encryption_type = 0;
    } else if (hw_ver_aval >=0.6 && hw_ver_aval < 0.7 ) {   //update ABC OPA based on beta002
        hw_version_id = 3;
        dsp_encryption_type = 1;
    } else if (hw_ver_aval >=0.7 && hw_ver_aval < 0.8 ) {   //update ABC OPA based on beta002
        hw_version_id = 3;
        dsp_encryption_type = 0;
    } else if (hw_ver_aval > 2.45 && hw_ver_aval < 2.55 ) { // special hareware, update ABC OPA based on beta001 with encryption
        hw_version_id = 3;
        dsp_encryption_type = 1;
        flag_hwVer3FromBeta01 = 1;
    }
    
    if(hw_version_id != mcu_flash.hardware_version_id()) {
        mcu_flash.hardware_version_id(hw_version_id);
    }
    hw_version_id = mcu_flash.hardware_version_id();

    if(dsp_encryption_type != mcu_flash.dsp_encryption_type()) {
        mcu_flash.dsp_encryption_type(dsp_encryption_type);
    }
    dsp_encryption_type = mcu_flash.dsp_encryption_type();
}

void DDM::initializeAll() {
   
    uint8_t flag;
    s25fl064.read(  bd::flash::S25FL064::NVR_FLAGS_ADDR + bd::flash::S25FL064::NVR_DLD_FLAG, 
                    &flag, 
                    1);
    sys_ddm.nvrDownloaded = bd::flash::S25FL064::NVR_DLD_FLAG_VAL == flag;

    s25fl064.read(  bd::flash::S25FL064::CFG_FLAGS_ADDR + bd::flash::S25FL064::CFG_DLD_FLAG, 
                    &flag, 
                    1);
    sys_ddm.cfgTableDownloaded = bd::flash::S25FL064::CFG_DLD_FLAG_VAL == flag;

    s25fl064.read(  bd::flash::S25FL064::CFG_ADDR_COMMON + bd::flash::S25FL064::cfg_version, 
                    (uint8_t *)&sys_ddm.cfg_version, 
                    4);
       
    load_cfg_nvr_to_mcu_rom();
    memset(reserved, 0, sizeof(reserved));
    #if HAS_MODULE_HITLESS
    if(a_cfp2::hitless_flag) {
        return;
    }
    #endif
    initializeGlobal();
    initializeCommon();
    initializeOther(true, true);

}
void DDM::initializeGlobal() {

    icr_pi_target_dval[4] ={0};
    
    avs_step = 5; // 5mv, avs_ratio in other_params
    avs_cycle = 1.0f;
    avs_boost_pesis_time = 1;
    siopCal_delta = 0;  

    has_rx_los = 0;
    has_rx_los_last = 0;
    has_rx_lof = 0;
    has_rx_lof_los = 0;
    has_rx_lof_los_last = 0;

    hw_version_id  = 0;

    otn_ohp_alm_frm_map[5][4] = {0};    // 5 framer ,4 map_level, 1(available)  0(inavailable)
    //GetOtnAlarms
    otn_alm_frm_dir[4][2] = {0};        // 4 framer ,2 direction ,1(available)  0(inavailable)
    //GetOtnGmpAlarms
    otn_gmp_alm_frm[4] = {0};           // 4 framer, 1(available)  0(inavailable)
    //GetEthernetAlarms
    eth_alm_frm_dir[5][2] = {0};        // 5 framer ,2 direction ,1(available)  0(inavailable)
    //GetFlexOAlarms
    flexo_alm_frm_dir[4][2] = {0};      // 4 framer ,2 direction ,1(available)  0(inavailable)
    //GetFlexEAlarms
    flexe_en[5] = {0};  //enabled in setPcsMode(,1)
    flexe_alm_frm_dir[4][2] = {0};      // 4 framer ,2 direction ,1(available)  0(inavailable)

/*PerformanceMons_PMCycle*/
    //GetErrorCorrectionStatistics
    err_corr_stat_frm_dir[5][2] = {0};  // 5 framer ,2 direction ,1(available)  0(inavailable)
    //GetFawErrorStatistics
    // none input params 
    //GetPcsErrorStatistics
    pcs_err_stat_frm_dir[5][2] = {0};   // 5 framer ,2 direction ,1(available)  0(inavailable)
    //GetEthernetCounters
    eth_cnts_frm_dir[5][2] = {0};       // 5 framer ,2 direction ,1(available)  0(inavailable)
    //GetOtnOhpPmCounters
    otn_ohp_pm_cnt_frm_map[5][4] = {0}; // 5 framer ,4 map_level, 1(available)  0(inavailable)

    prbs_pcs_enable = 0;               //0 DISABLE,  1 PRBS,  2 PCS 
    //GetOtuTestPatternCheckerStatistics, from SetOtuClientTestPatternCheckerConfig
    otu_tpcheck_stat_frm_dir[5][2] = {0};  // 5 framer(A/B/C/D/GE) ,2 direction(I/E) ,1(available)  0(inavailable)
  
    //GetOtuTestPatternCheckerStatistics, from SetOtuServerTestPatternCheckerConfig
    otu_server_tpcheck_stat_frm_dir_odcc[5][2] = {0};  // 5 framer(A/B/C/D/GE) ,2 direction(I/E) ,1(available)  0(inavailable)

    //GetPcsTestPatternCheckerStatistics, from SetPcsTestPatternCheckerConfig
    pcs_tpcheck_stat_frm_dir[5][2] = {0};  // 5 framer(A/B/C/D/GE) ,2 direction(I/E) ,1(available)  0(inavailable)
    pcs_tpcheck_stat_frm_dir_odcc[5][2] ={0};
    //GetCoreCfecTestPatternCheckerStatistics, from SetCoreCfecTestPatternCheckerConfig
    core_cfec_enable = false;
    // none input params 
    //GetCoreOfecTestPatternCheckerStatistics, from SetCoreOfecTestPatternCheckerConfig/LineOfecFramedTestPatternCheckerConfig
    core_ofec_enable = false;
    line_ofec_enable = false;

    #if REDEFINE_9012
    host_egress_lane_polarity_default = HOST_EG_POLARITY_V1; //decided by hardware -version 0b11111011
    host_ingress_lane_polarity_default = HOST_ING_POLARITY_V1;//decided by hardware -version 0b10011001
    memcpy(host_egress_dsp2con, HOST_EG_DSP2CON_V1, sizeof(HOST_EG_DSP2CON_V1));
    memcpy(host_ingress_dsp2con, HOST_ING_DSP2CON_V1, sizeof(HOST_ING_DSP2CON_V1));
    memcpy(host_egress_con2dsp, HOST_EG_CON2DSP_V1, sizeof(HOST_EG_CON2DSP_V1));
    memcpy(host_ingress_con2dsp, HOST_ING_CON2DSP_V1, sizeof(HOST_ING_CON2DSP_V1));
    #endif
    // none input params 
    //GetHostUnframedTestPatternCheckerStatistics  ,from HostUnframedTestPatternCheckerConfig
    host_ufrm_enable = false;
    host_ufrm_tpcheck_stat_hostlane_sel = sys_msa.internal_read(0x9609)&0b111;   //connector lane(serdes lane)
    uint8_t conn_lane_egress = sys_msa.internal_read(0x960A)&0b111;   //connector lane(serdes lane)
    uint8_t dsp_lane_egress = host_egress_con2dsp[conn_lane_egress];
    for (int i =0; i<8; i++) { // dsp lane
        // GetHostEgressLaneStatus
        sys_ddm.host_egress_lane_stat_hostlane[i] = i==dsp_lane_egress? 1:0;
        // GetHostRxStatus
        sys_ddm.host_rx_stat_hostlane[i] = i==dsp_lane_egress? 1:0;
        // GetHostPulseResponse
        sys_ddm.host_pulse_resp_hostlane[i] = i==dsp_lane_egress? 1:0;
    }
    #if HAS_CASETEMP_AVERAGE
    temp_index = 0;
    memset(temperature_case, 0, sizeof(temperature_case));
    #endif
    rxpower_calib_type = RXPOWER_1_ORDER_CALIB; //default as 1-order(linear) 
}

void DDM::initializeCommon() {
#ifdef DEBUG
    utils::debug::printf("DDM::initialize Common\n");
#endif
    load_cfg_common_to_mcu_ram();
    if(-1 == ddm_common_inram.module_case_overtemp) {
        ddm_common_inram.module_case_overtemp = 75;
    }
    tx_voa_shutdown = isnan(ddm_common_inram.txVoa_vmax)? 7.0f:ddm_common_inram.txVoa_vmax;
    rxLosEn = true;
    
    for (int i =0; i < MAX_DDM_EQ_NUM; i++){
        eq_y[i] = sys_ddm.ddm_common_inram.eq_balance[i].y;
        eq_x[i] = sys_ddm.ddm_common_inram.eq_balance[i].x;
        eq_freq[i] = sys_ddm.ddm_common_inram.eq_balance[i].frequency;
    }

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

    //check host_ingress_lane_polarity 
    if (0xffff == ddm_other_inram.host_ingress_lane_polarity){
        ddm_other_inram.host_ingress_lane_polarity = 0x99;
    }

    //check host_modulation
    if(is_above_200G()) {
        ddm_other_inram.host_modulation = 0;   //only pam4
    } 
    //low_eye, high_eye, host_ingress_filter_coefficients
    if(CANOPUS_IPHI_HOST_MODULATION_HM_NRZ == ddm_other_inram.host_modulation){
        low_eye = ddm_common_inram.nrz_low_eye;
        high_eye = ddm_common_inram.nrz_high_eye;
        memcpy(host_ingress_filter_coefficients, ddm_common_inram.nrz_host_ingress_filter_coefficients, sizeof(host_ingress_filter_coefficients));
    } else {
        low_eye = ddm_common_inram.pam4_low_eye;
        high_eye = ddm_common_inram.pam4_high_eye;
        memcpy(host_ingress_filter_coefficients, ddm_common_inram.pam4_host_ingress_filter_coefficients, sizeof(host_ingress_filter_coefficients));
    }
    //tecTargetTemp
    if (ddm_other_inram.tecTargetTemp < 0.01f || ddm_other_inram.tecTargetTemp > 60) {
        ddm_other_inram.tecTargetTemp = (float)52.0f;
    }
    //  cdm Gain 
    for (int i=0; i<4; i++){
        if(0xffff == ddm_other_inram.Gain[i]){
            ddm_other_inram.Gain[i] = 128;
        }
    }
    //cdm default_ph_dac
    ddm_other_inram.default_ph_xi_dac = ddm_other_inram.default_ph_xi_dac < 0 ? 2.0 : ddm_other_inram.default_ph_xi_dac;
    ddm_other_inram.default_ph_xq_dac = ddm_other_inram.default_ph_xq_dac < 0 ? 2.0 : ddm_other_inram.default_ph_xq_dac;
    ddm_other_inram.default_ph_xp_dac = ddm_other_inram.default_ph_xp_dac < 0 ? 2.0 : ddm_other_inram.default_ph_xp_dac;
    ddm_other_inram.default_ph_yi_dac = ddm_other_inram.default_ph_yi_dac < 0 ? 2.0 : ddm_other_inram.default_ph_yi_dac;
    ddm_other_inram.default_ph_yq_dac = ddm_other_inram.default_ph_yq_dac < 0 ? 2.0 : ddm_other_inram.default_ph_yq_dac;
    ddm_other_inram.default_ph_yp_dac = ddm_other_inram.default_ph_yp_dac < 0 ? 2.0 : ddm_other_inram.default_ph_yp_dac;
    // avs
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
    //rx_voa
    rx_voa_turnon_vol = isnan(ddm_other_inram.rxvoa_vol[6])? 3.3f: ddm_other_inram.rxvoa_vol[6];
    //SetLineIngressLosConfig
    los_thres = 5;
    // default itla freq
    itla_thz = 193.6f; 
    //txPowerTarget init, re-writen by 0xb410
    txPowerTarget = ddm_other_inram.TxPowerTargetDefault;
    app::msa::MSA::internal_write(0xb410, (int16_t)(txPowerTarget * 100));
    //txvoa att
    memcpy(txVoa_vol, &ddm_common_inram.txVoa_vmin, 7*sizeof(float));
    memcpy(txVoa_att, &ddm_common_inram.txVoa_amin, 7*sizeof(float));

    icr_pi_target_dval[0] = AVAL2DVAL(ddm_other_inram.tia_peaking_xi);
    icr_pi_target_dval[1] = AVAL2DVAL(ddm_other_inram.tia_peaking_xq);
    icr_pi_target_dval[2] = AVAL2DVAL(ddm_other_inram.tia_peaking_yi);
    icr_pi_target_dval[3] = AVAL2DVAL(ddm_other_inram.tia_peaking_yq);

    // init config-regs
    loadRegisterFromConfig(overwrite_all, overwrite_900b); // place at the end
    // API available flag
    set_host_lane_use_flag();
    get_PM_Framer_flag();
}

void DDM::loadRegisterFromConfig(bool overwrite_all, bool overwrite_900b) {
    if(ddm_common_inram.cdm_type == 1) { // CDM
        app::msa::MSA::internal_write(app::msa::MODULE_MAGIC_WORD_ADDR, app::msa::MODULE_MAGIC_WORD_wCDM);
    } else { // 0xffff or 0, aCDM
        app::msa::MSA::internal_write(app::msa::MODULE_MAGIC_WORD_ADDR, app::msa::MODULE_MAGIC_WORD_wACDM);
    }
    if (overwrite_900b) {    
        app::msa::init_900B();
    }
    if (overwrite_all) {
        // app::msa::init_9000();
        app::msa::init_9001();
        app::msa::init_9002();
        app::msa::init_9003();
        app::msa::init_9004();
        app::msa::init_9005();
        app::msa::init_9006();
        app::msa::init_9012();
        app::msa::init_9015();
        app::msa::init_9017_901A(); //init 0x9017-0x901A, CD_RANGE
        app::msa::init_960B_960F();
        app::msa::init_9024();
        app::msa::init_90E6_90E7();
    }
}

void DDM::load_cfg_nvr_to_mcu_rom() {
    mcu_flash.page_erase(mcu::flash::FLASH::NVR_ADDR_ON_MCU);
    uint64_t temp;
    if (sys_ddm.nvrDownloaded) {
        for (int i = 0; i < (mcu::flash::FLASH::NVR_LEN_ON_MCU/8); i++) { // params_size= 8 bytes
            s25fl064.read(bd::flash::S25FL064::NVR_DATA_ADDR + i * 8, (uint8_t *)&temp, 8);
            mcu_flash.write_64Bits_with_check(mcu::flash::FLASH::NVR_ADDR_ON_MCU + i * 8, temp);
            // FeeWr(mcu::flash::FLASH::NVR_ADDR_ON_MCU + i * 8, temp);
            // while (FeeSta() & 0x01);
        }
    }
}

void DDM::load_cfg_common_to_mcu_ram() {
    uint64_t temp_8bytes;
    uint16_t temp_2bytes;
    uint8_t temp_1bytes;
    uint16_t struct_len = sizeof(DDM_COMMON_V1);
#ifdef DEBUG
    utils::debug::printf("common params size = %d\n", struct_len); //1728
#endif
    // debug_printf("common params size = %d\n", struct_len);
    // initialize default value
    memset((void*)&ddm_common_inram, 0, sizeof(DDM_COMMON_V1));
    memcpy((void*)&ddm_common_inram, &ddm_common_v1_default, struct_len);
    // update value if downloaded
    if(sys_ddm.cfgTableDownloaded) {
        memset((void*)&ddm_common_inram, 0, sizeof(DDM_COMMON_V1));
        s25fl064.read(bd::flash::S25FL064::CFG_ADDR_COMMON, (uint8_t *)&ddm_common_inram, sizeof(DDM_COMMON_V1));
      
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
    s25fl064.program(bd::flash::S25FL064::CFG_ADDR_COMMON, (uint8_t *)&ddm_common_inram, sizeof(DDM_COMMON_V1));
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
    utils::debug::printf("other params size = %d\n", struct_len);   //2652
#endif
    // debug_printf("other params size = %d\n", struct_len);
    // initialize default value
    memset((void*)&ddm_other_inram, 0, sizeof(DDM_OTHER_V1));
    memcpy((void*)&ddm_other_inram, &ddm_other_v1_default, struct_len);
    // update value if downloaded
    if(sys_ddm.cfgTableDownloaded) {
        memset((void*)&ddm_other_inram, 0, sizeof(DDM_OTHER_V1));
        uint32_t startAddr = s25fl064.get_mode_cfg_address((ec::dsp::dsp_mode)ddm_common_inram.dsp_mode);
        s25fl064.read(startAddr, (uint8_t *)&ddm_other_inram, sizeof(DDM_OTHER_V1));     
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
    uint32_t startAddr = s25fl064.get_mode_cfg_address((ec::dsp::dsp_mode)ddm_common_inram.dsp_mode);
    s25fl064.erase_sector(startAddr / bd::flash::S25FL064::SECTOR_SIZE);
    s25fl064.program(startAddr, (uint8_t *)&ddm_other_inram, struct_len);
#ifdef DEBUG
    utils::debug::printf("other params store completed\n");
#endif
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

float DDM::getSignFloat(int32_t n, uint8_t width, uint8_t precision) {
    if (n >= (1 << (width - 1))) {
        n -= (1 << width);
    }    
    return (float)(n) / (1 << precision);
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
        for(int i=0; i < arr_len; i++){

            memcpy((uint8_t*)&temp, val_ptr + i*sizeof(double), sizeof(double));
            if(temp < min || temp > max) return false;
        }
    } else if (IS_FLOAT32 == data_type) {
        float temp;
        for(int i=0; i < arr_len; i++){
            memcpy((uint8_t*)&temp, val_ptr + i*sizeof(float), sizeof(float));
            if(temp < min || temp > max) return false;
        }
    } else if (IS_INT16 == data_type) {
        int16_t temp;
        for(int i=0; i < arr_len; i++){
            memcpy((uint8_t*)&temp, val_ptr + i*sizeof(int16_t), sizeof(int16_t));
            if(temp < min || temp > max) return false;
        }
    } else if (IS_INT32 == data_type) {
        int32_t temp;
        for(int i=0; i < arr_len; i++){
            memcpy((uint8_t*)&temp, val_ptr + i*sizeof(int32_t), sizeof(int32_t));
            if(temp < min || temp > max) return false;
        }
    } else {
        return false;
    }
    return true;
}

//direction: array_x increase(0), decrease(1)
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

#if 0
float DDM::linear_n_int_f(int32_t *x, float *y, int32_t input_x, uint16_t len, uint16_t max_len, uint8_t direction) {  
    if(len > max_len) return -1;
    float output;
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

float DDM::linear_n_f_f(float *x, float *y, float input_x, uint16_t len, uint16_t max_len, uint8_t direction) {  
    if(len > max_len) return -1;
    float output;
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
#endif

bool DDM::set_host_lane_use_flag() {
    for (int i = 0; i < 4; i++) {
        if(0 != sys_ddm.ddm_other_inram.signal_type[i]){
            dsp_used_framer[i] = 1;

            host_ingress_dual_use_flag[ddm_other_inram.htx_mapping[i]] = 1;
            host_ingress_lane_use_flag[ddm_other_inram.htx_mapping[i]*2] = 1;
            host_ingress_lane_use_flag[ddm_other_inram.htx_mapping[i]*2 +1] = 1;

            host_egress_dual_use_flag[ddm_other_inram.hrx_mapping[i]] = 1;
            host_egress_lane_use_flag[ddm_other_inram.hrx_mapping[i]*2] = 1;
            host_egress_lane_use_flag[ddm_other_inram.hrx_mapping[i]*2 +1] = 1;

            // continue;
        } else {
            dsp_used_framer[i] = 0;

            host_ingress_dual_use_flag[ddm_other_inram.htx_mapping[i]] = 0; 
            host_ingress_lane_use_flag[ddm_other_inram.htx_mapping[i]*2] = 0;
            host_ingress_lane_use_flag[ddm_other_inram.htx_mapping[i]*2 +1] = 0;

            host_egress_dual_use_flag[ddm_other_inram.hrx_mapping[i]] = 0;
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

bool DDM::dsp_is_S02() {
    return sys_ddm.ddm_common_inram.dsp_version_id == 2;
}

bool DDM::dsp_is_below_S03() {
    return sys_ddm.ddm_common_inram.dsp_version_id < 3;
}
// uint32_t DDM::ddm_pow10(uint8_t n) {
//     uint32_t m = 1;
//     for (uint8_t i = 0; i < n; i++) {
//         m *= 10;
//     }
//     return m;
// }
bool DDM::is_above_200G() {
    if(ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_SDFEC == ddm_common_inram.dsp_mode
        ||ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_67Gbd == ddm_common_inram.dsp_mode
        ||ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_69Gbd == ddm_common_inram.dsp_mode
        ||ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR_400GE == ddm_common_inram.dsp_mode
        ||ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR_4x100GE == ddm_common_inram.dsp_mode
        ||ec::dsp::dsp_mode::CANOPUS_MODE_300G_16QAMps == ddm_common_inram.dsp_mode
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

bool DDM::is_Canopus_200G_Mode() { //ONLY CANOPUS
    if(     ec::dsp::dsp_mode::CANOPUS_MODE_200G_QPSK == ddm_common_inram.dsp_mode
        ||  ec::dsp::dsp_mode::CANOPUS_MODE_200G_16QAM_PS == ddm_common_inram.dsp_mode
    ) {
        return true;
    }
    return false;
}
bool DDM::is_Canopus_400G_Mode() { //ONLY CANOPUS
    if(     ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_SDFEC == ddm_common_inram.dsp_mode
        ||  ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_67Gbd == ddm_common_inram.dsp_mode
        ||  ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_69Gbd == ddm_common_inram.dsp_mode
        ||  ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR_400GE == ddm_common_inram.dsp_mode
        ||  ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR_4x100GE == ddm_common_inram.dsp_mode
    ) {
        return true;
    }
    return false;
}

bool DDM::is_ZR_Mode() { //ONLY CANOPUS
    if( ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR_400GE == ddm_common_inram.dsp_mode
        ||ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR_4x100GE == ddm_common_inram.dsp_mode
    ) {
        return true;
    }
    return false;
}
bool DDM::is_Canopus_400G_4X100GE() {
    if(     ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_SDFEC == ddm_common_inram.dsp_mode
        ||  ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_67Gbd == ddm_common_inram.dsp_mode
        ||  ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_69Gbd == ddm_common_inram.dsp_mode
    ) {
        for(uint8_t i = 0; i<4; i++) {
            if(sys_ddm.ddm_other_inram.signal_type[i] !=5) {
                return false;
            }
        }
        return true;
    }
    return false;    
}

bool DDM::is_canopus() {
    return DSP_TYPE_CANOPUS == sys_ddm.ddm_common_inram.dsp_type;
}

bool DDM::encrypt_supported() {
    if(s25fl064.dsp_fw_is_encrypt(sys_msa.CURRENT_DSP_IMAGE_ID()) && 
        1 == mcu_flash.dsp_encryption_type()) {
        return true;
    }
    return false;
}
#if 0
bool DDM::has_otn_flexo_signal() {
    for(uint8_t i = 0; i<4; i++) {
        if( sys_ddm.ddm_other_inram.signal_type[i] ==CANOPUS_IPHI_SIGNAL_TYPE_ST_OTL
            || sys_ddm.ddm_other_inram.signal_type[i] ==CANOPUS_IPHI_SIGNAL_TYPE_ST_FLEXO) {
            return true;
        }
    }
    return false;
}
#endif
uint32_t DDM::get_bcd_mode_max() {  //unit: ps/nm, Refer to "Table 4 Supported Line Side Operating Modes – Preliminary" in dsp datasheet
    uint32_t bcd_mode_max = 50000; //init default  /unit: ps/nm
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        if(sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_200G_QPSK ) {
            bcd_mode_max = 40000;
        } else if(sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_200G_16QAM_PS) {
            bcd_mode_max = 140000; //151000
        } else if(sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_SDFEC) {
            bcd_mode_max = 40000;
        } else if(sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_67Gbd
            || sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_69Gbd) {
            bcd_mode_max = 36000;
        } else if(sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR_400GE
            || sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR_4x100GE) {
            bcd_mode_max = 50000;
        } else if(sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_300G_16QAMps) {
            bcd_mode_max = 40000;
        }
    } else /*DENEB DSP*/{ 

    }
    return bcd_mode_max;
}
bool DDM::bcd_is_valid(uint32_t bcd_mode) {
    if(bcd_mode > get_bcd_mode_max()) {
        return false;
    }
    if(sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_67Gbd
        && (bcd_mode >=20020 && bcd_mode <=22660)) {
        return false; 
    }
    return true;
}
//bcd_mode unit: ps/nm, return: normalized_bcd, unit: ps/nm
uint32_t DDM::normalize_bcd(uint32_t bcd_mode) {
    uint16_t bcd_mode_10ps = (uint16_t)(bcd_mode/10);
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        if(sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_200G_QPSK ) {
            uint16_t len_arr = sizeof(BCD_C_200G_QPSK)/sizeof(uint16_t);
            if (bcd_mode_10ps <= BCD_C_200G_QPSK[0]) {
                return 10*(uint32_t)BCD_C_200G_QPSK[0];
            }
            if (bcd_mode_10ps >= BCD_C_200G_QPSK[len_arr-1]) {
                return 10*(uint32_t)BCD_C_200G_QPSK[len_arr-1];
            }
            for (uint8_t i=0; i< len_arr-1; i++) {
                if(bcd_mode_10ps>BCD_C_200G_QPSK[i] && bcd_mode_10ps<=BCD_C_200G_QPSK[i+1]) {
                    return 10*(uint32_t)BCD_C_200G_QPSK[i+1];
                }
            }
        } else if(sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_200G_16QAM_PS) {
            uint16_t len_arr = sizeof(BCD_C_200G_16QAM_PS)/sizeof(uint16_t);
            if (bcd_mode_10ps <= BCD_C_200G_16QAM_PS[0]) {
                return 10*(uint32_t)BCD_C_200G_16QAM_PS[0];
            }
            if (bcd_mode_10ps >= BCD_C_200G_16QAM_PS[len_arr-1]) {
                return 10*(uint32_t)BCD_C_200G_16QAM_PS[len_arr-1];
            }
            for (uint8_t i=0; i< len_arr-1; i++) {
                if(bcd_mode_10ps>BCD_C_200G_16QAM_PS[i] && bcd_mode_10ps<=BCD_C_200G_16QAM_PS[i+1]) {
                    return 10*(uint32_t)BCD_C_200G_16QAM_PS[i+1];
                }
            }
        } else if(sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_SDFEC) {
            uint16_t len_arr = sizeof(BCD_C_400G_16QAM_SDFEC)/sizeof(uint16_t);
            if (bcd_mode_10ps <= BCD_C_400G_16QAM_SDFEC[0]) {
                return 10*(uint32_t)BCD_C_400G_16QAM_SDFEC[0];
            }
            if (bcd_mode_10ps >= BCD_C_400G_16QAM_SDFEC[len_arr-1]) {
                return 10*(uint32_t)BCD_C_400G_16QAM_SDFEC[len_arr-1];
            }
            for (uint8_t i=0; i< len_arr-1; i++) {
                if(bcd_mode_10ps>BCD_C_400G_16QAM_SDFEC[i] && bcd_mode_10ps<=BCD_C_400G_16QAM_SDFEC[i+1]) {
                    return 10*(uint32_t)BCD_C_400G_16QAM_SDFEC[i+1];
                }
            }
        } else if(sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_67Gbd) {
            uint16_t len_arr = sizeof(BCD_C_400G_16QAMps_67Gbd)/sizeof(uint16_t);
            if (bcd_mode_10ps <= BCD_C_400G_16QAMps_67Gbd[0]) {
                return 10*(uint32_t)BCD_C_400G_16QAMps_67Gbd[0];
            }
            if (bcd_mode_10ps >= BCD_C_400G_16QAMps_67Gbd[len_arr-1]) {
                return 10*(uint32_t)BCD_C_400G_16QAMps_67Gbd[len_arr-1];
            }
            for (uint8_t i=0; i< len_arr-1; i++) {
                if(bcd_mode_10ps>BCD_C_400G_16QAMps_67Gbd[i] && bcd_mode_10ps<=BCD_C_400G_16QAMps_67Gbd[i+1]) {
                    return 10*(uint32_t)BCD_C_400G_16QAMps_67Gbd[i+1];
                }
            }
        } else if(sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR_400GE) {
            uint16_t len_arr = sizeof(BCD_C_400G_16QAM_ZR_400GE)/sizeof(uint16_t);
            if (bcd_mode_10ps <= BCD_C_400G_16QAM_ZR_400GE[0]) {
                return 10*(uint32_t)BCD_C_400G_16QAM_ZR_400GE[0];
            }
            if (bcd_mode_10ps >= BCD_C_400G_16QAM_ZR_400GE[len_arr-1]) {
                return 10*(uint32_t)BCD_C_400G_16QAM_ZR_400GE[len_arr-1];
            }
            for (uint8_t i=0; i< len_arr-1; i++) {
                if(bcd_mode_10ps>BCD_C_400G_16QAM_ZR_400GE[i] && bcd_mode_10ps<=BCD_C_400G_16QAM_ZR_400GE[i+1]) {
                    return 10*(uint32_t)BCD_C_400G_16QAM_ZR_400GE[i+1];
                }
            }
        } else if(sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_300G_16QAMps) {
            uint16_t len_arr = sizeof(BCD_C_300G_16QAMps)/sizeof(uint16_t);
            if (bcd_mode_10ps <= BCD_C_300G_16QAMps[0]) {
                return 10*(uint32_t)BCD_C_300G_16QAMps[0];
            }
            if (bcd_mode_10ps >= BCD_C_300G_16QAMps[len_arr-1]) {
                return 10*(uint32_t)BCD_C_300G_16QAMps[len_arr-1];
            }
            for (uint8_t i=0; i< len_arr-1; i++) {
                if(bcd_mode_10ps>BCD_C_300G_16QAMps[i] && bcd_mode_10ps<=BCD_C_300G_16QAMps[i+1]) {
                    return 10*(uint32_t)BCD_C_300G_16QAMps[i+1];
                }
            }
        }
        
    } else /*DENEB DSP*/{ 

    }
    return 40000;  // default  /unit: ps/nm
}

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
    return 4.0f;
}

float DDM::get_voa_by_att(float voa_att) {
    #if 0
    float voa_val = sys_ddm.linear_n(   sys_ddm.ddm_common_inram.txVoa_a,
                                        sys_ddm.ddm_common_inram.txVoa_v, 
                                        voa_att, 
                                        5, 
                                        5, 
                                        X_INCREASE);
    #endif
    float voa_val = sys_ddm.linear_n(   sys_ddm.txVoa_att,
                                        sys_ddm.txVoa_vol, 
                                        voa_att, 
                                        7, 
                                        7, 
                                        X_INCREASE);
    voa_val = voa_val + 0.2;   //add delta?
    if (voa_val < 0.0f) {
        voa_val = 0.0f;
    } else if (voa_val > 7.0f) {
        voa_val = 7.0f;
    } 
    return voa_val;
}

float DDM::get_soa_by_frequency(float freq) {
    float soa_val =     ddm_other_inram.soa_fit_coeff_a2 * pow(freq,2)
                    +   ddm_other_inram.soa_fit_coeff_a1 * pow(freq,1)
                    +   ddm_other_inram.soa_fit_coeff_a0;
    soa_val = soa_val/1000.0f;
    /*
    if (soa_val < 0.0f) {
        soa_val = 0.0f;
    } else if (soa_val > 0.6f) {
        soa_val = 0.6f;
    } 
    */
    soa_val = soa_val *0.8;
    if ((soa_val < 0.0f) || (soa_val > 0.6f))  {
        soa_val = ddm_other_inram.soa_default_current/1000.0f;
    }
    return soa_val;
}

//OSNR_CALIBRATION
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

float DDM::OSNR_calc(uint16_t evm_average) { // evm_average: U16.8 from GetLineOpticalChannelMonitorsAll
    if (0xff != app::msa::MSA::internal_read_sub(0x9007, app::msa::MSA::REG_TYPE::VENDOR_PRIVATE)) {
        return 0;
    }
    int16_t ddm_osnr_calibnum = sys_ddm.ddm_other_inram.num_calib;
    if(ddm_osnr_calibnum > DDM_OSNR_CALIBRATE_MAX_NUM || ddm_osnr_calibnum <= 0) return -1;
    float siopValue, mseValue =0, evmValue=0, osnr_Value;
    // uint8_t times = 5; //Average times for mseValue
    canopus::IPHI_GetLineIngressDspStatus_rsp_t line_status_buf;
    canopus::IPHI_GetLineIngressDspStatus_rsp_t *line_rsp;
    siopValue = siopCal();
    if((1 == sys_ddm.ddm_other_inram.osnr_cali_type) && (1 != sys_ddm.ddm_other_inram.evm_src)) { //using imported EVM 
        evmValue = (float)evm_average/256.0; //U16.8
    }  else {//using GetLineIngressDspStatus
        for(uint8_t i = 0; i < DDM_OSNR_CALIB_SAMPLE_COUNT; i++) {
            line_rsp = dsp_canopus.GetLineIngressDspStatus((canopus::IPHI_GetLineIngressDspStatus_rsp_t*)&line_status_buf);
            if(sys_ddm.ddm_other_inram.osnr_cali_type !=1) { //MSE
                float mse_hi_dB = 10*log10(((float)(line_rsp->mse_hi))/2048);
                float mse_hq_dB = 10*log10(((float)(line_rsp->mse_hq))/2048);
                float mse_vi_dB = 10*log10(((float)(line_rsp->mse_vi))/2048);
                float mse_vq_dB = 10*log10(((float)(line_rsp->mse_vq))/2048);
                mseValue += ((mse_hi_dB + mse_hq_dB + mse_vi_dB + mse_vq_dB)/4);
            } else {    //EVM
                float evm_h = (float)(line_rsp->evm_h)/(1<<11);
                float evm_v = (float)(line_rsp->evm_v)/(1<<11);
                evmValue += ((evm_h + evm_v)/2);
            }
        }
        mseValue /= DDM_OSNR_CALIB_SAMPLE_COUNT;
        evmValue /= DDM_OSNR_CALIB_SAMPLE_COUNT;
    }
    float calib_x = sys_ddm.ddm_other_inram.osnr_cali_type !=1? mseValue: evmValue;
    float osnr_arr[DDM_OSNR_CALIBRATE_MAX_NUM];
    float siop_arr[DDM_OSNR_CALIBRATE_MAX_NUM];
    for(uint8_t i = 0; i < ddm_osnr_calibnum; i++) {

        siop_arr[i] =   sys_ddm.ddm_other_inram.osnr_calib[i].siop_re; 
        osnr_arr[i] =   sys_ddm.ddm_other_inram.osnr_calib[i].mse_xparam[0] * pow((double)calib_x, 4.0) +
                        sys_ddm.ddm_other_inram.osnr_calib[i].mse_xparam[1]* pow((double)calib_x, 3.0) +
                        sys_ddm.ddm_other_inram.osnr_calib[i].mse_xparam[2]* pow((double)calib_x, 2.0) +
                        sys_ddm.ddm_other_inram.osnr_calib[i].mse_xparam[3]* pow((double)calib_x, 1.0) +
                        sys_ddm.ddm_other_inram.osnr_calib[i].mse_xparam[4];

    }

    osnr_Value = linear_n(siop_arr, osnr_arr, siopValue, ddm_osnr_calibnum, DDM_OSNR_CALIBRATE_MAX_NUM, X_DECREASE);
    //ADD osnr range(min and max) 
    if (osnr_Value < get_min_osnr()) osnr_Value = get_min_osnr();
    if (osnr_Value > 35) osnr_Value = 35;
    return osnr_Value;
}

float DDM::OSNR_calc_EVM(uint16_t evm_average) {
    if (0xff != app::msa::MSA::internal_read_sub(0x9007, app::msa::MSA::REG_TYPE::VENDOR_PRIVATE)) {
        return 0;
    }
    int16_t ddm_osnr_calibnum = sys_ddm.ddm_other_inram.num_calib;
    if(ddm_osnr_calibnum > DDM_OSNR_CALIBRATE_MAX_NUM || ddm_osnr_calibnum <= 0) return -1;
    float osnr_Value;
    double evm_Value = (double)evm_average/256.0; //U16.8
    float siopValue = siopCal();
    float osnr_arr[DDM_OSNR_CALIBRATE_MAX_NUM];
    float siop_arr[DDM_OSNR_CALIBRATE_MAX_NUM];
    for(uint8_t i = 0; i < ddm_osnr_calibnum; i++) {

        siop_arr[i] =   sys_ddm.ddm_other_inram.osnr_calib[i].siop_re; 
        osnr_arr[i] =   sys_ddm.ddm_other_inram.osnr_calib[i].mse_xparam[0] * pow(evm_Value, 4.0) +
                        sys_ddm.ddm_other_inram.osnr_calib[i].mse_xparam[1]* pow(evm_Value, 3.0) +
                        sys_ddm.ddm_other_inram.osnr_calib[i].mse_xparam[2]* pow(evm_Value, 2.0) +
                        sys_ddm.ddm_other_inram.osnr_calib[i].mse_xparam[3]* pow(evm_Value, 1.0) +
                        sys_ddm.ddm_other_inram.osnr_calib[i].mse_xparam[4];

    }

    osnr_Value = linear_n(siop_arr, osnr_arr, siopValue, ddm_osnr_calibnum, DDM_OSNR_CALIBRATE_MAX_NUM, X_DECREASE);
    //ADD osnr range(min and max) 
    if (osnr_Value < get_min_osnr()) osnr_Value = get_min_osnr();
    if (osnr_Value > 35) osnr_Value = 35;
    return osnr_Value;
}
// #endif //end of #if HAS_OSNR_CALIBRATION

float DDM::get_ga_average() {
    app::vio::AIN xi(app::vio::AIN::ID::GA_XI);
    app::vio::AIN xq(app::vio::AIN::ID::GA_XQ);
    app::vio::AIN yi(app::vio::AIN::ID::GA_YI);
    app::vio::AIN yq(app::vio::AIN::ID::GA_YQ);
    return  (xi.aval() + xq.aval() + yi.aval() + yq.aval()) / 4.0f;    
}


float DDM::siopCal() {
    app::vio::AIN xi(app::vio::AIN::ID::GA_XI);
    app::vio::AIN xq(app::vio::AIN::ID::GA_XQ);
    app::vio::AIN yi(app::vio::AIN::ID::GA_YI);
    app::vio::AIN yq(app::vio::AIN::ID::GA_YQ);
    uint16_t dval_xi = xi.dval();
    float siopDbm;
    if (dval_xi >= 0xfff) {
        return -40;
    }
    float aval_aver = get_ga_average();
    if (aval_aver < sys_ddm.ddm_other_inram.tia_ga_min) {
        siopDbm = sys_ddm.ddm_other_inram.siop_high_warning;
    } else if (aval_aver > sys_ddm.ddm_other_inram.tia_ga_max) {
        siopDbm = sys_ddm.ddm_other_inram.siop_low_warning;
    } else {
        siopDbm = ddm_other_inram.gc_x6Param * pow((double)aval_aver, 6.0) +
                  ddm_other_inram.gc_x5Param * pow((double)aval_aver, 5.0) +
                  ddm_other_inram.gc_x4Param * pow((double)aval_aver, 4.0) +
                  ddm_other_inram.gc_x3Param * pow((double)aval_aver, 3.0) +
                  ddm_other_inram.gc_x2Param * pow((double)aval_aver, 2.0) +
                  ddm_other_inram.gc_x1Param * pow((double)aval_aver, 1.0) +
                  ddm_other_inram.gc_x0Param ;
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
    float rx_power = DDMRxPower();

    if (rx_power < -34.0f) {
        return -40;
    }
    // if (GA_XI.aval() < 0.2f) {
    //     return 0;
    // } else if (GA_XI.aval() > 1.6f) {
    //     if (ret - rx_power > 2) {
    //         return rx_power;
    //     }
    // }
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

//HAS_EQ_BALANCE
void DDM::calc_eq_xy(int32_t frequency, float *y, float *x) {
    float ret_x = 0;
    float ret_y = 0;

    ret_x = linear_n(eq_freq, eq_x, frequency, sys_ddm.ddm_common_inram.num_of_EQ_freq, MAX_DDM_EQ_NUM, X_INCREASE);    //increase
    ret_y = linear_n(eq_freq, eq_y, frequency, sys_ddm.ddm_common_inram.num_of_EQ_freq, MAX_DDM_EQ_NUM, X_INCREASE);    //increase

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
    *y = ret_y;
    *x = ret_x;
}

float DDM::getDDMTxPower() {
    app::vio::AIN tx_adc(app::vio::AIN::ID::TX_MPD_DC_ADC);
    float dbm = (float) (ddm_common_inram.txK * tx_adc.dval() + ddm_common_inram.txB);
    sys_msa.internal_write(0x922B, (int16_t)(dbm * 100)); //raw data without compensation
    if( 1== sys_ddm.ddm_common_inram.tx_pwr_temp_c_en) {
        float tx_pwr_offset_temp[3] = {0.0};
        float offset_temp_compen =0.0f;
        float tx_pwr_c_casetemp[3] = {0.0};

        for(uint8_t i =0; i<3; i++){
            tx_pwr_offset_temp[i] = sys_ddm.ddm_common_inram.tx_pwr_offset_temp[i] - sys_ddm.ddm_common_inram.tx_pwr_offset_temp[1];
            tx_pwr_c_casetemp[i] = sys_ddm.ddm_common_inram.tx_pwr_c_casetemp[i];
        }
        float case_temp = sys_ddm.getDDMCaseTemperature();
        offset_temp_compen = linear_n(tx_pwr_c_casetemp, tx_pwr_offset_temp, case_temp, 3, 3, X_INCREASE);    //increase
        dbm += offset_temp_compen;
    }
    if( 1== sys_ddm.ddm_common_inram.tx_pwr_chan_c_en) {
        uint16_t tx_pwr_c_chan[3] = {1, 369, 777};
        float tx_pwr_offset_chan[3] = {0.0};
        float offset_chan_compen =0.0f;
        for(uint8_t i =0; i<3; i++){
            tx_pwr_c_chan[i] = sys_ddm.ddm_common_inram.tx_pwr_c_chan[i];
            tx_pwr_offset_chan[i] = sys_ddm.ddm_common_inram.tx_pwr_offset_chan[i];
        }
        uint16_t msa_chan = sys_msa.internal_read(0xb400) &0x3ff;
        offset_chan_compen = linear_n(tx_pwr_c_chan, tx_pwr_offset_chan, msa_chan, 3, 3, X_INCREASE);    //increase
        dbm += offset_chan_compen;
    }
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
    float rx_adc_aval = rx_adc.aval();
    uint16_t rx_adc_dval = rx_adc.dval();
    float dbm = 0.0f;
    if( 1 != ddm_common_inram.rx_4_order_c_en) {
        dbm = (float)(ddm_common_inram.rxK * (double)rx_adc_dval + ddm_common_inram.rxB); //  unit: dbm
    } else {
        if( RXPOWER_1_ORDER_CALIB == rxpower_calib_type) {
            if(rx_adc_aval < ddm_common_inram.rxmpd_aval_th_low) {
                rxpower_calib_type = RXPOWER_4_ORDER_CALIB;
            }
        } else {
            if(rx_adc_aval > ddm_common_inram.rxmpd_aval_th_high) {
                rxpower_calib_type = RXPOWER_1_ORDER_CALIB;
            }
        }
        if(RXPOWER_1_ORDER_CALIB == rxpower_calib_type) {
            dbm = (float)(ddm_common_inram.rxK * (double)rx_adc_dval + ddm_common_inram.rxB);
        } else {
            dbm = (float)(  ddm_common_inram.rx_x4param * pow((double)rx_adc_aval, 4) 
                            + ddm_common_inram.rx_x3param * pow((double)rx_adc_aval, 3)
                            + ddm_common_inram.rx_x2param * pow((double)rx_adc_aval, 2)
                            + ddm_common_inram.rx_x1param * pow((double)rx_adc_aval, 1)
                            + ddm_common_inram.rx_x0param );
        }
    }
    if (dbm < -34.0f) {
        dbm = -40.0f;
        // return -40.0f;
    }
    #if USE_GLOBAL_RXPOWER
    sys_ddm.rx_power_ddm = dbm;
    #endif
    return dbm;
}

float DDM::DDMRxPower() {
    #if USE_GLOBAL_RXPOWER
    if (sys_ddm.rxLosEn && task_fsm.is_txOffOrAbove() && (0 == sys_ddm.ddm_other_inram.rxLosSrc)) { //refresh val in mcu_adc.sequence_isr()
        return sys_ddm.rx_power_ddm;
    }
    #endif
    return getDDMRxPower();
}

float DDM::getDDMVcc() {
    app::vio::AIN mon_3v3(app::vio::AIN::ID::MCU1INTERNAL_IOVDD0);
    // return (float)(ddm_common_inram.vccK * float(mon_3v3.dval()) + ddm_common_inram.vccB); // unit: V
    return (float)(ddm_common_inram.vccK * (double)mon_3v3.aval() + ddm_common_inram.vccB); // unit: V
}

// #if HAS_CASETEMP_AVERAGE
// static uint8_t temp_index = 0;
// static float temperature_case[TEMP_AVER_CNT] = {0.0f};
// #endif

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
#if HAS_CASETEMP_AVERAGE
    // average  
    temperature_case[temp_index++] = floatValue;
    if(temp_index >= TEMP_AVER_CNT) {
        temp_index = 0;
    }

    float sum =0;
    uint8_t count = 0;
    uint8_t avail_count = 0;
    for(count = 0; count < TEMP_AVER_CNT; count++) { 
        if(temperature_case[count] !=0){
            sum +=temperature_case[count];
            avail_count ++;
        }
    }

    if(avail_count !=0) {
        floatValue = sum/avail_count;
    }
#endif
    return floatValue;

}
void DDM::checkCaseOverTemperature(float temp_case, int16_t overtemp_th) {
    if(temp_case >= overtemp_th) { //over temp
        if(sys_msa.overtemp_sec_start == 0) { //initialize
            sys_msa.overtemp_sec_start = sys_hrc.current()/utils::clock::hrc::SEC_TICKS; //record only if first enter
        }
        sys_msa.overtemp_sec_current = sys_hrc.current()/utils::clock::hrc::SEC_TICKS;
        uint16_t sec_count = sys_msa.internal_read(0xd81A)==0? 3600: sys_msa.internal_read(0xd81A);
        uint32_t overtemp_hour_keep_current = (sys_msa.overtemp_sec_current - sys_msa.overtemp_sec_start) /sec_count;
        if(overtemp_hour_keep_current > sys_msa.overtemp_hour_keep_current) {
            sys_msa.overtemp_hour_keep_current = overtemp_hour_keep_current;
            sys_msa.overtemp_hour_keep ++;
            sys_msa.overtemp_hour_accum ++;
            if(sys_msa.overtemp_hour_accum >=sys_msa.internal_read(0xd819)) { //24
                //flash record
                pin_dip.update_module_alarm_temp_time();
                sys_msa.overtemp_hour_accum = 0;
            }
            //elog here
            #if HAS_LOGGER
            logger.log_HTP(utils::log::HTP_ID::HTP_CASE, temp_case, sys_msa.overtemp_hour_keep);
            #endif
        }
        if(sys_msa.overtemp_hour_keep >= sys_msa.internal_read(0xd818)) { //110
        
            if (sys_ddm.ddm_common_inram.temp_protect_en != 1) {
                return;
            }

            #if HAS_LOGGER
            // logger.log_HTP(utils::log::HTP_ID::HTP_CASE, temp_case, sys_msa.overtemp_hour_keep);
            logger.log_FAULT(utils::log::FAULT_CASE_TEMP, 0);
            #endif
            sys_msa.overtemp_hour_keep_current = 0;
            sys_msa.overtemp_hour_keep = 0;
            sys_msa.overtemp_sec_start = 0;
            // utils::debug::write_log("case temp ot,%d,%d", (int)(temp), (int)sys_ddm.ddm_common_inram.max_module_case_temp);
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_CASE_TEMP, 0xB024, app::msa::FAULT_CASE_TEMP, 1, false);
            task_fsm.goto_fault();
        }      

    } else { //interrupt but not terminate time counting when (overtemp_th-2) <= temp_case < overtemp_th
        sys_msa.overtemp_sec_start = 0;
        sys_msa.overtemp_hour_keep_current = 0;
        if (temp_case < (overtemp_th - 2)){  //temp_case < (overtemp_th-2)
            sys_msa.overtemp_hour_keep = 0;  //terminate time counting
        }
    }    
}
//update time in flash
void DDM::update_module_alarm_temp_time() {
    uint16_t alarm_temp_days;
    s25fl064.read(bd::flash::S25FL064::MODULE_STATUS_BASEADDR + bd::flash::S25FL064::MODULE_ALARM_TEMP_DAYS, (uint8_t *)&alarm_temp_days, 2);
    if (alarm_temp_days == 0xffff) {
        alarm_temp_days = 0;
    }
    alarm_temp_days++;
    s25fl064.sector_flags_write(bd::flash::S25FL064::MODULE_ALARM_TEMP_DAYS,
                                (uint8_t *)&alarm_temp_days,
                                2,
                                bd::flash::S25FL064::MODULE_STATUS_BASEADDR,
                                bd::flash::S25FL064::STA_BUF_NUM);
}

//refresh register by reading flash
void DDM::refresh_module_alarm_temp_time() {
    uint16_t alarm_temp_days;
    s25fl064.read(bd::flash::S25FL064::MODULE_STATUS_BASEADDR + bd::flash::S25FL064::MODULE_ALARM_TEMP_DAYS, (uint8_t *)&alarm_temp_days, 2);
    if (alarm_temp_days == 0xffff) {
        alarm_temp_days = 0;
    }
    sys_msa.internal_write(0x90E8, alarm_temp_days);
}

void DDM::checkCaseTemperature(float temp) {
    static uint8_t retry_time = 0;
    if (sys_ddm.ddm_common_inram.temp_protect_en != 1)
        return;
    if (temp > sys_ddm.ddm_common_inram.max_module_case_temp) {
        retry_time++;
        if (retry_time > 20) { //20*0.5s
            #if HAS_LOGGER
            logger.log_HTP(utils::log::HTP_ID::HTP_CASE, temp);
            logger.log_FAULT(utils::log::FAULT_CASE_TEMP, 0);
            #endif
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
        if (retry_time > 3) {
            #if HAS_LOGGER
            logger.log_HTP(utils::log::HTP_ID::HTP_ITLA_CASE, temp);
            logger.log_FAULT(utils::log::FAULT_LASER_TEMP, 0);
            #endif
            utils::debug::write_log("laser temp ot,%d,%d", (int)(temp), (int)sys_ddm.ddm_common_inram.max_laser_case_temp);
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_LASER_TEMP, 0xB024, app::msa::FAULT_LASER_TEMP, 1, false);
            task_fsm.goto_fault();
        }
    } else {
        retry_time = 0;
    }
}


void DDM::getDSPTemperature() {
    if (!ec::dsp::dsp_is_ready())
        return;
    float dsp_temparature_id_0;
    float dsp_temparature_id_1;
    float dsp_temparature_id_2;
    float dsp_temparature_id_3;
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetTemperature_rsp_t buf;
        canopus::IPHI_GetTemperature_rsp_t *rsp;
        rsp = dsp_canopus.GetTemperature(CANOPUS_IPHI_TEMPERATURE_SENSOR_ID_HRX_2, 
                                        CANOPUS_IPHI_TEMPERATURE_SENSOR_ID_LRX, 
                                        CANOPUS_IPHI_TEMPERATURE_SENSOR_ID_LTX_V, 
                                        CANOPUS_IPHI_TEMPERATURE_SENSOR_ID_HTX_TOP_0, 
                                        &buf); // 2,8,10,11
        if (rsp == NULL) return;
        dsp_temparature_id_0 = app::ddm::DDM::getSignFloat(rsp->temperature_id_0, 11, 2);
        dsp_temparature_id_1 = app::ddm::DDM::getSignFloat(rsp->temperature_id_1, 11, 2);
        dsp_temparature_id_2 = app::ddm::DDM::getSignFloat(rsp->temperature_id_2, 11, 2);
        dsp_temparature_id_3 = app::ddm::DDM::getSignFloat(rsp->temperature_id_3, 11, 2);
    } else /*DENEB DSP*/{
        deneb::IPHI_GetTemperature_rsp_t buf;
        deneb::IPHI_GetTemperature_rsp_t *rsp;
        rsp = dsp_deneb.GetTemperature( DENEB_IPHI_TEMPERATURE_SENSOR_ID_HRX_2, 
                                        DENEB_IPHI_TEMPERATURE_SENSOR_ID_LRX, 
                                        DENEB_IPHI_TEMPERATURE_SENSOR_ID_LTX_V, 
                                        DENEB_IPHI_TEMPERATURE_SENSOR_ID_HTX_TOP_0, 
                                        &buf); // 2,8,10,11        
        if (rsp == NULL) return;
        dsp_temparature_id_0 = app::ddm::DDM::getSignFloat(rsp->temperature_id_0, 11, 2);
        dsp_temparature_id_1 = app::ddm::DDM::getSignFloat(rsp->temperature_id_1, 11, 2);
        dsp_temparature_id_2 = app::ddm::DDM::getSignFloat(rsp->temperature_id_2, 11, 2);
        dsp_temparature_id_3 = app::ddm::DDM::getSignFloat(rsp->temperature_id_3, 11, 2);
    }

    sys_msa.internal_write(0x904B, (int16_t)(dsp_temparature_id_0 * 256.f)); //HRX_2
    sys_msa.internal_write(0x904C, (int16_t)(dsp_temparature_id_1 * 256.f)); //LRX
    sys_msa.internal_write(0x904D, (int16_t)(dsp_temparature_id_2 * 256.f)); //LTX_V
    sys_msa.internal_write(0x904E, (int16_t)(dsp_temparature_id_3 * 256.f)); //HTX_TOP_0

#if HAS_ODCC
    sys_msa.internal_write(0x94D7, (int16_t)(dsp_temparature_id_0 * 256.f)); //HRX_2
    sys_msa.internal_write(0x94D8, (int16_t)(dsp_temparature_id_1 * 256.f)); //LRX
    sys_msa.internal_write(0x94D9, (int16_t)(dsp_temparature_id_2 * 256.f)); //LTX_V
    sys_msa.internal_write(0x94DA, (int16_t)(dsp_temparature_id_3 * 256.f)); //HTX_TOP_0
#endif

    static uint8_t retry_time = 0;
    if (sys_ddm.ddm_common_inram.temp_protect_en != 1) {
        return;
    }
    // float temp = app::ddm::DDM::getSignFloat(rsp->temperature_id_1, 11, 2); // use temperature_id_1 LRX
    if (dsp_temparature_id_1 > sys_ddm.ddm_common_inram.max_dsp_junction_temp) { // use temperature_id_1 LRX
        retry_time++;
        if (retry_time > 3) {
            #if HAS_LOGGER
            logger.log_HTP(utils::log::HTP_ID::HTP_DSP, dsp_temparature_id_1);
            logger.log_FAULT(utils::log::FAULT_DSP_JUN_TEMP, 0);
            #endif
            utils::debug::write_log("dsp junc: %d, max:%d", (int)(dsp_temparature_id_1 * 100), (int)sys_ddm.ddm_common_inram.max_dsp_junction_temp * 100);
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_DSP_JUN_TEMP, 0xB024, app::msa::FAULT_DSP_JUN_TEMP, 1, false);
            task_fsm.goto_fault();
        }
    } else {
        retry_time = 0;
    }

}

void DDM::get_dsp_ism_status() {
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    uint32_t value;
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{

        canopus::IPHI_ReadRegister_rsp_t _poll_slow_buf;
        canopus::IPHI_ReadRegister_rsp_t *rsp; 
        rsp = dsp_canopus.ReadRegister(0x800002d0, (canopus::IPHI_ReadRegister_rsp_t *)&_poll_slow_buf);
        value = rsp->value;

        utils::rtos::delay(10); //HAS_DSP_DELAY

        rsp = dsp_canopus.ReadRegister(value | 0x10000000, (canopus::IPHI_ReadRegister_rsp_t *)&_poll_slow_buf); // get dsp ism status
        sys_msa.internal_write(0x9007, rsp->value);
        if (rsp->value == 0xff) {
            sys_msa.internal_bits_write(0x9009, 0b11 << 4, 0b11 << 4); // set bit 5-4 DSP lock status
            sys_msa.rxLolStaus = false;
        } else {
            sys_msa.internal_bits_write(0x9009, 0b11 << 4, 0 << 4); // clear bit 5-4 DSP lock status
            sys_msa.rxLolStaus = true;
        }

#if HAS_ODCC
        canopus::IPHI_GetDisruptionTime_rsp_t _buf, *rsp1; 
        rsp1 = dsp_canopus.GetDisruptionTime(&_buf);
        if (rsp1 != NULL) {
            static uint32_t last_disruption_time = 0;
            if (rsp1->disruption_time_us != last_disruption_time) {
                sys_msa.internal_write_uint32(0x9441, rsp1->disruption_time_us, pdBIG_ENDIAN);  
                last_disruption_time = rsp1->disruption_time_us;
            }
        }
#endif
    } else /*DENEB DSP*/{ 
    }
    utils::rtos::delay(10); //HAS_DSP_DELAY

}

void DDM::get_PM_Framer_flag() {
    //init 0
    
    memset(otn_ohp_alm_frm_map, 0, sizeof(otn_ohp_alm_frm_map));
    memset(otn_alm_frm_dir, 0, sizeof(otn_alm_frm_dir));
    memset(otn_gmp_alm_frm, 0, sizeof(otn_gmp_alm_frm));
    memset(eth_alm_frm_dir, 0, sizeof(eth_alm_frm_dir));
    memset(flexo_alm_frm_dir, 0, sizeof(flexo_alm_frm_dir));
    memset(flexe_alm_frm_dir, 0, sizeof(flexe_alm_frm_dir));
    memset(flexe_en, 0, sizeof(flexe_en));

    memset(err_corr_stat_frm_dir, 0, sizeof(err_corr_stat_frm_dir));
    memset(pcs_err_stat_frm_dir, 0, sizeof(pcs_err_stat_frm_dir));
    memset(eth_cnts_frm_dir, 0, sizeof(eth_cnts_frm_dir));
    memset(otn_ohp_pm_cnt_frm_map, 0, sizeof(otn_ohp_pm_cnt_frm_map));


    if(is_canopus()) /*CANOPUS DSP*/{
        //Framer: 0(A), 1(B), 2(C), 3(D), 4(X00GE)
        //Map_level: 0(Host), 1(Map1), 2(Map2), 3(Line)
        //Direction: 0(Ingress), 1(Egress)
      
        //get available framer-map/framer-Direction/framer
        //val:(0)inavailable, (1)available
        for (int i=0; i < 4; i++) { //4 framers
            if((   CANOPUS_IPHI_SIGNAL_TYPE_ST_100GEBJLR == ddm_other_inram.signal_type[i] 
                || CANOPUS_IPHI_SIGNAL_TYPE_ST_100GEBA == ddm_other_inram.signal_type[i] 
                || CANOPUS_IPHI_SIGNAL_TYPE_ST_100GEBJSR == ddm_other_inram.signal_type[i] )
                // && CANOPUS_IPHI_LINE_MAPPING_GMP_4CP == ddm_other_inram.line_mapping[i]
                ) /*100GE*/{
                //GetOtnOhpAlarms
                otn_ohp_alm_frm_map[i][0] = 0;   //Host(0) 
                otn_ohp_alm_frm_map[i][1] = 1;   //MAP1(1) 
                otn_ohp_alm_frm_map[i][2] = 1;   //MAP2(2) 
                otn_ohp_alm_frm_map[i][3] = 1;   //LINE(3)
                //GetOtnAlarms
                otn_alm_frm_dir[i][0] = 1;   //0(Ingress)
                otn_alm_frm_dir[i][1] = 0;   //1(Egress)
                //GetOtnGmpAlarms
                otn_gmp_alm_frm[i] = 1;
                //GetEthernetAlarms
                eth_alm_frm_dir[i][0] = 1;   //0(Ingress)
                eth_alm_frm_dir[i][1] = 1;   //1(Egress)
                //GetFlexOAlarms
                flexo_alm_frm_dir[i][0] = 0;    //0(Ingress)
                flexo_alm_frm_dir[i][1] = 0;    //1(Egress)
                //GetFlexEAlarms
                flexe_alm_frm_dir[i][0] = flexe_en[i];   //0(Ingress)
                flexe_alm_frm_dir[i][1] = flexe_en[i];   //1(Egress)
                //GetOtnOhpPmCounters
                otn_ohp_pm_cnt_frm_map[i][0] = 0;   //Host(0) 
                otn_ohp_pm_cnt_frm_map[i][1] = 1;   //MAP1(1) 
                otn_ohp_pm_cnt_frm_map[i][2] = 1;   //MAP2(2) 
                otn_ohp_pm_cnt_frm_map[i][3] = 1;   //LINE(3)
                //GetErrorCorrectionStatistics
                err_corr_stat_frm_dir[i][0] = 1;
                err_corr_stat_frm_dir[i][1] = 1;
                //GetPcsErrorStatistics
                pcs_err_stat_frm_dir[i][0] = 1;
                pcs_err_stat_frm_dir[i][1] = 1;
                //GetEthernetCounters
                eth_cnts_frm_dir[i][0] = 1; 
                eth_cnts_frm_dir[i][1] = 1;
                
            } else if( CANOPUS_IPHI_SIGNAL_TYPE_ST_400GE == ddm_other_inram.signal_type[i] 
                // && CANOPUS_IPHI_LINE_MAPPING_GMP_CP == ddm_other_inram.line_mapping[i]
                && is_Canopus_400G_Mode()
                && !is_ZR_Mode()
                ) /*400GE*/{
                //GetOtnOhpAlarms
                otn_ohp_alm_frm_map[i][0] = 0;   //Host(0) 
                otn_ohp_alm_frm_map[i][1] = 1;   //MAP1(1) 
                otn_ohp_alm_frm_map[i][2] = 1;   //MAP2(2) 
                otn_ohp_alm_frm_map[i][3] = 1;   //LINE(3)
                
                otn_ohp_alm_frm_map[4][0] = 1;   //Host(0) 
                otn_ohp_alm_frm_map[4][1] = 0;   //MAP1(1) 
                otn_ohp_alm_frm_map[4][2] = 0;   //MAP2(2) 
                otn_ohp_alm_frm_map[4][3] = 0;   //LINE(3)
                //GetOtnAlarms
                otn_alm_frm_dir[i][0] = 1;   //0(Ingress)
                otn_alm_frm_dir[i][1] = 0;   //1(Egress)
                //GetOtnGmpAlarms
                otn_gmp_alm_frm[i] = 1;
                //GetEthernetAlarms
                eth_alm_frm_dir[4][0] = 1;   //0(Ingress)
                eth_alm_frm_dir[4][1] = 1;   //1(Egress)
                //GetFlexOAlarms
                flexo_alm_frm_dir[i][0] = 0;
                flexo_alm_frm_dir[i][1] = 0;
                //GetFlexEAlarms
                flexe_alm_frm_dir[i][0] = 0;
                flexe_alm_frm_dir[i][1] = 0;
                //GetOtnOhpPmCounters
                otn_ohp_pm_cnt_frm_map[i][0] = 0;   //Host(0) 
                otn_ohp_pm_cnt_frm_map[i][1] = 1;   //MAP1(1) 
                otn_ohp_pm_cnt_frm_map[i][2] = 1;   //MAP2(2) 
                otn_ohp_pm_cnt_frm_map[i][3] = 1;   //LINE(3)

                otn_ohp_pm_cnt_frm_map[4][0] = 1;   //Framer X00GE Host(0) 
                otn_ohp_pm_cnt_frm_map[4][1] = 1;   //Framer X00GE MAP1(1) 
                otn_ohp_pm_cnt_frm_map[4][2] = 1;   //Framer X00GE MAP2(2) 
                otn_ohp_pm_cnt_frm_map[4][3] = 1;   //Framer X00GE LINE(3)

                //GetErrorCorrectionStatistics
                err_corr_stat_frm_dir[i][0] = 1;
                err_corr_stat_frm_dir[i][1] = 1;
                err_corr_stat_frm_dir[4][0] = 1;  //Framer X00GE Ingress 
                err_corr_stat_frm_dir[4][1] = 1;  //Framer X00GE Egress 
                //GetPcsErrorStatistics
                pcs_err_stat_frm_dir[4][0] = 1; //Framer X00GE Ingress 
                pcs_err_stat_frm_dir[4][1] = 1; //Framer X00GE Egress
                //GetEthernetCounters
                eth_cnts_frm_dir[4][0] = 1;         //Framer X00GE Ingress
                eth_cnts_frm_dir[4][1] = 1;         //Framer X00GE Egress
            } else if( CANOPUS_IPHI_SIGNAL_TYPE_ST_400GE == ddm_other_inram.signal_type[i] 
                // && CANOPUS_IPHI_LINE_MAPPING_GMP_CP == ddm_other_inram.line_mapping[i]
                && is_Canopus_200G_Mode()
                ) /*200GE*/{
                //GetOtnOhpAlarms
                otn_ohp_alm_frm_map[i][0] = 0;   //Host(0) 
                otn_ohp_alm_frm_map[i][1] = 1;   //MAP1(1) 
                otn_ohp_alm_frm_map[i][2] = 1;   //MAP2(2) 
                otn_ohp_alm_frm_map[i][3] = 1;   //LINE(3)
            
                otn_ohp_alm_frm_map[4][0] = 0;   //Host(0) 
                otn_ohp_alm_frm_map[4][1] = 1;   //MAP1(1) 
                otn_ohp_alm_frm_map[4][2] = 1;   //MAP2(2) 
                otn_ohp_alm_frm_map[4][3] = 1;   //LINE(3)
                //GetOtnAlarms
                otn_alm_frm_dir[i][0] = 1;   //0(Ingress)
                otn_alm_frm_dir[i][1] = 0;   //1(Egress)
                //GetOtnGmpAlarms
                otn_gmp_alm_frm[i] = 1;
                //GetEthernetAlarms
                eth_alm_frm_dir[4][0] = 1;   //0(Ingress)
                eth_alm_frm_dir[4][1] = 1;   //1(Egress)
                //GetFlexOAlarms
                flexo_alm_frm_dir[i][0] = 0;
                flexo_alm_frm_dir[i][1] = 0;
                //GetFlexEAlarms
                flexe_alm_frm_dir[i][0] = 0;
                flexe_alm_frm_dir[i][1] = 0;
                //GetOtnOhpPmCounters
                otn_ohp_pm_cnt_frm_map[i][0] = 0;   //Host(0) 
                otn_ohp_pm_cnt_frm_map[i][1] = 1;   //MAP1(1) 
                otn_ohp_pm_cnt_frm_map[i][2] = 1;   //MAP2(2) 
                otn_ohp_pm_cnt_frm_map[i][3] = 1;   //LINE(3)
                otn_ohp_pm_cnt_frm_map[4][0] = 1;   //Framer X00GE Host(0) 

                //GetErrorCorrectionStatistics
                err_corr_stat_frm_dir[i][0] = 1;
                err_corr_stat_frm_dir[i][1] = 1;
                err_corr_stat_frm_dir[4][0] = 1;  //Framer X00GE Ingress 
                err_corr_stat_frm_dir[4][1] = 1;  //Framer X00GE Egress 
                //GetPcsErrorStatistics
                pcs_err_stat_frm_dir[4][0] = 1; //Framer X00GE Ingress 
                pcs_err_stat_frm_dir[4][1] = 1; //Framer X00GE Egress
                //GetEthernetCounters
                eth_cnts_frm_dir[4][0] = 1;         //Framer X00GE Ingress
                eth_cnts_frm_dir[4][1] = 1;         //Framer X00GE Egress
            } else if( CANOPUS_IPHI_SIGNAL_TYPE_ST_OTL == ddm_other_inram.signal_type[i] 
                // && CANOPUS_IPHI_LINE_MAPPING_GMP_CP == ddm_other_inram.line_mapping[i]
                ) /*OTU4*/{
                //GetOtnOhpAlarms
                otn_ohp_alm_frm_map[i][0] = 1;   //Host(0) 
                otn_ohp_alm_frm_map[i][1] = 1;   //MAP1(1) 
                otn_ohp_alm_frm_map[i][2] = 1;   //MAP2(2) 
                otn_ohp_alm_frm_map[i][3] = 1;   //LINE(3)
                //GetOtnAlarms
                otn_alm_frm_dir[i][0] = 1;   //0(Ingress)
                otn_alm_frm_dir[i][1] = 1;   //1(Egress)
                //GetOtnGmpAlarms
                otn_gmp_alm_frm[i] = 1;
                //GetEthernetAlarms
                eth_alm_frm_dir[i][0] = 0;   //0(Ingress)
                eth_alm_frm_dir[i][1] = 0;   //1(Egress)
                //GetFlexOAlarms
                flexo_alm_frm_dir[i][0] = 0;
                flexo_alm_frm_dir[i][1] = 0;
                //GetFlexEAlarms
                flexe_alm_frm_dir[i][0] = 0;
                flexe_alm_frm_dir[i][1] = 0;
                //GetOtnOhpPmCounters
                otn_ohp_pm_cnt_frm_map[i][0] = 1;   //Host(0) 
                otn_ohp_pm_cnt_frm_map[i][1] = 1;   //MAP1(1) 
                otn_ohp_pm_cnt_frm_map[i][2] = 1;   //MAP2(2) 
                otn_ohp_pm_cnt_frm_map[i][3] = 1;   //LINE(3)
                //GetErrorCorrectionStatistics
                err_corr_stat_frm_dir[i][0] = 1;
                err_corr_stat_frm_dir[i][1] = 1;
                //GetPcsErrorStatistics
                pcs_err_stat_frm_dir[i][0] = 0;
                pcs_err_stat_frm_dir[i][1] = 0;
                //GetEthernetCounters
                eth_cnts_frm_dir[i][0] = 0; 
                eth_cnts_frm_dir[i][1] = 0;

            } else if( CANOPUS_IPHI_SIGNAL_TYPE_ST_FLEXO == ddm_other_inram.signal_type[i] 
                // && CANOPUS_IPHI_LINE_MAPPING_GMP_P == ddm_other_inram.line_mapping[i]
                ) /*OTUC*/{
                //GetOtnOhpAlarms
                otn_ohp_alm_frm_map[i][0] = 1;   //Host(0) 
                otn_ohp_alm_frm_map[i][1] = 0;   //MAP1(1) 
                otn_ohp_alm_frm_map[i][2] = 1;   //MAP2(2) 
                otn_ohp_alm_frm_map[i][3] = 1;   //LINE(3)
                //GetOtnAlarms
                otn_alm_frm_dir[i][0] = 1;   //0(Ingress)
                otn_alm_frm_dir[i][1] = 1;   //1(Egress)
                //GetOtnGmpAlarms
                otn_gmp_alm_frm[i] = 1;
                //GetEthernetAlarms
                eth_alm_frm_dir[i][0] = 0;   //0(Ingress)
                eth_alm_frm_dir[i][1] = 0;   //1(Egress)
                //GetFlexOAlarms
                flexo_alm_frm_dir[i][0] = 1; 
                flexo_alm_frm_dir[i][1] = 0;        //no real direction in canopus 
                //GetFlexEAlarms
                flexe_alm_frm_dir[i][0] = 0;
                flexe_alm_frm_dir[i][1] = 0;
                //GetOtnOhpPmCounters
                otn_ohp_pm_cnt_frm_map[i][0] = 1;   //Host(0) 
                otn_ohp_pm_cnt_frm_map[i][1] = 0;   //MAP1(1) 
                otn_ohp_pm_cnt_frm_map[i][2] = 1;   //MAP2(2) 
                otn_ohp_pm_cnt_frm_map[i][3] = 1;   //LINE(3)
                //GetErrorCorrectionStatistics
                err_corr_stat_frm_dir[i][0] = 1;
                err_corr_stat_frm_dir[i][1] = 1;
                //GetPcsErrorStatistics
                pcs_err_stat_frm_dir[i][0] = 0;
                pcs_err_stat_frm_dir[i][1] = 0;
                //GetEthernetCounters
                eth_cnts_frm_dir[i][0] = 0; 
                eth_cnts_frm_dir[i][1] = 0;
            } else if (is_ZR_Mode()) /*ZR*/{
                //GetOtnOhpAlarms
                otn_ohp_alm_frm_map[4][0] = 1;   //Host(0) 
                otn_ohp_alm_frm_map[4][1] = 0;   //MAP1(1) 
                otn_ohp_alm_frm_map[4][2] = 0;   //MAP2(2) 
                otn_ohp_alm_frm_map[4][3] = 0;   //LINE(3)
                //GetOtnAlarms
                otn_alm_frm_dir[i][0] = 0;   //0(Ingress)
                otn_alm_frm_dir[i][1] = 0;   //1(Egress)
                //GetOtnGmpAlarms
                otn_gmp_alm_frm[i] = 0;
                //GetEthernetAlarms
                eth_alm_frm_dir[4][0] = 0;   //0(Ingress)
                eth_alm_frm_dir[4][1] = 0;   //1(Egress)
                //GetFlexOAlarms
                flexo_alm_frm_dir[i][0] = 0;
                flexo_alm_frm_dir[i][1] = 0;
                //GetFlexEAlarms
                flexe_alm_frm_dir[i][0] = 0;
                flexe_alm_frm_dir[i][1] = 0;
                //GetOtnOhpPmCounters
                otn_ohp_pm_cnt_frm_map[4][0] = 1;   //Framer X00GE Host(0) 

                //GetErrorCorrectionStatistics
                err_corr_stat_frm_dir[i][0] = 1;
                err_corr_stat_frm_dir[i][1] = 1;
                err_corr_stat_frm_dir[4][0] = 1;  //Framer X00GE Ingress 
                err_corr_stat_frm_dir[4][1] = 1;  //Framer X00GE Egress 
                //GetPcsErrorStatistics
                pcs_err_stat_frm_dir[i][0] = 0; //Framer X00GE Ingress 
                pcs_err_stat_frm_dir[i][1] = 0; //Framer X00GE Egress
                //GetEthernetCounters
                eth_cnts_frm_dir[i][0] = 0;         //Framer X00GE Ingress
                eth_cnts_frm_dir[i][1] = 0;         //Framer X00GE Egress                   
            }
            // //check pcs_mode in flexeAlarm
            // canopus::IPHI_GetPcsMode_rsp_t *get_pcs_mode_rsp;
            // get_pcs_mode_rsp = dsp_canopus.GetPcsMode(i);
            // if(1 != get_pcs_mode_rsp->mode) {
            //     flexe_alm_frm_dir[i][0] = 0;
            //     flexe_alm_frm_dir[i][1] = 0;                
            // }
        }     
    } else /*DENEB DSP*/{
    }
}

/*  Alarms&OpticalMons  */
void DDM::GetOtnOhpAlarms(){
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    bool alm_bersd_odu = false;
    bool alm_lck_odu = false;
    bool alm_oci_odu = false;
    bool alm_ais_odu= false;
    bool alm_bdi_odu= false;
    bool alm_tim_odu= false;
    bool alm_plm_odu= false;
    bool alm_csf_opu= false;
    bool alm_lrc= false;
    bool alm_encrypt_fail= false;
    bool alm_keyex_fail= false;
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetOtnOhpAlarms_rsp_t *rsp;
        canopus::IPHI_GetOtnOhpAlarms_rsp_t buf;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++){
            for(int map_idx =0; map_idx < 4; map_idx ++) {
                if(0 != otn_ohp_alm_frm_map[framer_idx][map_idx]) {
                    rsp = dsp_canopus.GetOtnOhpAlarms(C_Idx2Frm[framer_idx], C_Idx2Map[map_idx], &buf);
                    if (rsp != NULL) {
                        //status
                        sys_msa.internal_write_bits(0x9700 + framer_idx*20 + map_idx*5, 0xff << 8, rsp->ddeg_bus << 8);
                        sys_msa.internal_write_bits(0x9700 + framer_idx*20 + map_idx*5, 0xff << 0, rsp->dtim_bus << 0); 

                        sys_msa.internal_write_bits(0x9701 + framer_idx*20 + map_idx*5, 0xff << 8, rsp->diae_bus << 8);
                        sys_msa.internal_write_bits(0x9701 + framer_idx*20 + map_idx*5, 0xff << 0, rsp->dbiae_bus << 0);

                        sys_msa.internal_write_bits(0x9702 + framer_idx*20 + map_idx*5, 0xff << 8, rsp->dbdi_bus << 8);
                        sys_msa.internal_write_bits(0x9702 + framer_idx*20 + map_idx*5, 0xff << 0, rsp->dltc_bus << 0);

                        sys_msa.internal_write_bits(0x9703 + framer_idx*20 + map_idx*5, 0xff << 8, rsp->dais_bus << 8);
                        sys_msa.internal_write_bits(0x9703 + framer_idx*20 + map_idx*5, 0xff << 0, rsp->doci_bus << 0);

                        sys_msa.internal_write_bits(0x9704 + framer_idx*20 + map_idx*5, 0xff << 8, rsp->dlck_bus << 8);
                        sys_msa.internal_write_bit(0x9704 + framer_idx*20 + map_idx*5, 2, rsp->dmsim ? 1 : 0);
                        sys_msa.internal_write_bit(0x9704 + framer_idx*20 + map_idx*5, 1, rsp->dplm ? 1 : 0);
                        sys_msa.internal_write_bit(0x9704 + framer_idx*20 + map_idx*5, 0, rsp->dcsf ? 1 : 0);
                        //latch
                        sys_msa.internal_write_bits_latch(0x9100 + framer_idx*20 + map_idx*5, 0xff << 8, rsp->ddeg_bus << 8);
                        sys_msa.internal_write_bits_latch(0x9100 + framer_idx*20 + map_idx*5, 0xff << 0, rsp->dtim_bus << 0); 

                        sys_msa.internal_write_bits_latch(0x9101 + framer_idx*20 + map_idx*5, 0xff << 8, rsp->diae_bus << 8);
                        sys_msa.internal_write_bits_latch(0x9101 + framer_idx*20 + map_idx*5, 0xff << 0, rsp->dbiae_bus << 0);

                        sys_msa.internal_write_bits_latch(0x9102 + framer_idx*20 + map_idx*5, 0xff << 8, rsp->dbdi_bus << 8);
                        sys_msa.internal_write_bits_latch(0x9102 + framer_idx*20 + map_idx*5, 0xff << 0, rsp->dltc_bus << 0);

                        sys_msa.internal_write_bits_latch(0x9103 + framer_idx*20 + map_idx*5, 0xff << 8, rsp->dais_bus << 8);
                        sys_msa.internal_write_bits_latch(0x9103 + framer_idx*20 + map_idx*5, 0xff << 0, rsp->doci_bus << 0);

                        sys_msa.internal_write_bits_latch(0x9104 + framer_idx*20 + map_idx*5, 0xff << 8, rsp->dlck_bus << 8);
                        sys_msa.internal_write_bit_latch(0x9104 + framer_idx*20 + map_idx*5, 2, rsp->dmsim ? 1 : 0);
                        sys_msa.internal_write_bit_latch(0x9104 + framer_idx*20 + map_idx*5, 1, rsp->dplm ? 1 : 0);
                        sys_msa.internal_write_bit_latch(0x9104 + framer_idx*20 + map_idx*5, 0, rsp->dcsf ? 1 : 0);                        
                        #if HAS_ODCC
                        if(map_idx == 0) /*HOST*/{
                            uint16_t start_addr = 0x9469 + framer_idx * 5; // 0x9469-0x9481:HOST, 0x9482-0x949A:LINE
                            sys_msa.internal_write_latch(start_addr + 0, rsp->ddeg_bus << 8 | rsp->dtim_bus);
                            sys_msa.internal_write_latch(start_addr + 1, rsp->diae_bus << 8 | rsp->dbiae_bus);
                            sys_msa.internal_write_latch(start_addr + 2, rsp->dbdi_bus << 8 | rsp->dltc_bus);
                            sys_msa.internal_write_latch(start_addr + 3, rsp->dais_bus << 8 | rsp->doci_bus);
                            sys_msa.internal_write_bitx_latch(start_addr + 4, 15, 8, rsp->dlck_bus);
                            sys_msa.internal_write_bit_latch(start_addr + 4, 2, rsp->dmsim ? 1 : 0);
                            sys_msa.internal_write_bit_latch(start_addr + 4, 1, rsp->dplm ? 1 : 0);
                            sys_msa.internal_write_bit_latch(start_addr + 4, 0, rsp->dcsf ? 1 : 0);        
                        } else if (map_idx == 3) /*Line*/{
                            uint16_t start_addr = 0x9482 + framer_idx * 5; // 0x9469-0x9481:HOST, 0x9482-0x949A:LINE
                            sys_msa.internal_write_latch(start_addr + 0, rsp->ddeg_bus << 8 | rsp->dtim_bus);
                            sys_msa.internal_write_latch(start_addr + 1, rsp->diae_bus << 8 | rsp->dbiae_bus);
                            sys_msa.internal_write_latch(start_addr + 2, rsp->dbdi_bus << 8 | rsp->dltc_bus);
                            sys_msa.internal_write_latch(start_addr + 3, rsp->dais_bus << 8 | rsp->doci_bus);
                            sys_msa.internal_write_bitx_latch(start_addr + 4, 15, 8, rsp->dlck_bus);
                            sys_msa.internal_write_bit_latch(start_addr + 4, 2, rsp->dmsim ? 1 : 0);
                            sys_msa.internal_write_bit_latch(start_addr + 4, 1, rsp->dplm ? 1 : 0);
                            sys_msa.internal_write_bit_latch(start_addr + 4, 0, rsp->dcsf ? 1 : 0);                        
                        }
                        #endif

                        alm_bersd_odu |= (rsp->ddeg_bus !=0);
                        alm_lck_odu |= (rsp->dlck_bus !=0);
                        alm_oci_odu |= (rsp->doci_bus !=0);
                        alm_ais_odu |= (rsp->dais_bus !=0);
                        alm_bdi_odu |= (rsp->dbdi_bus !=0);
                        alm_tim_odu |= (rsp->dtim_bus !=0);
                        alm_plm_odu |= (rsp->dplm !=0);
                        alm_csf_opu |= (rsp->dcsf !=0);
                    
                    }
                    utils::rtos::delay(10);  // DSP_DELAY
                    if (4 == framer_idx) break; //X00GE(4) only need one map(0)
                }  
            }
        }
        
    } else /*DENEB DSP*/{
    }
    sys_msa.val_97e0.bit.tim |= alm_tim_odu;
    sys_msa.val_97e0.bit.bdi |= alm_bdi_odu;
    sys_msa.val_97e0.bit.bersd |= alm_bersd_odu;
    sys_msa.val_97e0.bit.ais |= alm_ais_odu;
    sys_msa.internal_write_latch(0x97E1, (alm_bersd_odu << 10) |(alm_lck_odu<<9)|(alm_oci_odu<<8)|(alm_ais_odu<<7)|(alm_bdi_odu<<6)|(alm_tim_odu<<5)|(alm_plm_odu<<4)|(alm_csf_opu<<3));
    sys_msa.internal_write_latch(0x97E2, (alm_bersd_odu << 5) |(alm_lck_odu<<4)|(alm_oci_odu<<3)|(alm_ais_odu<<2)|(alm_bdi_odu<<1)|(alm_tim_odu<<0));

}

void DDM::GetOtnAlarms(){
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }

    bool alm_otu_dlof_e = false;
    bool alm_otu_dlom_e = false;
    bool alm_otu_dlof_i = false;
    bool alm_otu_dlom_i = false;
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetOtnAlarms_rsp_t *rsp;
        canopus::IPHI_GetOtnAlarms_rsp_t buf;

        for(int framer_idx =0; framer_idx < 4; framer_idx ++){
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) {
                if(0 != otn_alm_frm_dir[framer_idx][direct_idx]) {
                    rsp = dsp_canopus.GetOtnAlarms(C_Idx2Frm[framer_idx], C_Idx2Dir[direct_idx], &buf); //direct_idx(0) : Ingress(1); direct_idx(1) : Egress(2)
                    if (rsp != NULL) {
                        //status
                        sys_msa.internal_write(0x9755 + framer_idx*6 + direct_idx*3, (uint16_t)(rsp->otu_dloflane_bus >> 0 & 0xffff));
                        sys_msa.internal_write(0x9756 + framer_idx*6 + direct_idx*3, (uint16_t)(rsp->otu_dloflane_bus >> 16 & 0xffff));
                        sys_msa.internal_write_bit(0x9757 + framer_idx*6 + direct_idx*3, 2, rsp->otu_dlol ? 1 : 0);
                        sys_msa.internal_write_bit(0x9757 + framer_idx*6 + direct_idx*3, 1, rsp->otu_dlof ? 1 : 0);
                        sys_msa.internal_write_bit(0x9757 + framer_idx*6 + direct_idx*3, 0, rsp->otu_dlom ? 1 : 0);
                        //latch
                        sys_msa.internal_write_latch(0x9155 + framer_idx*6 + direct_idx*3, (uint16_t)(rsp->otu_dloflane_bus >> 0 & 0xffff));
                        sys_msa.internal_write_latch(0x9156 + framer_idx*6 + direct_idx*3, (uint16_t)(rsp->otu_dloflane_bus >> 16 & 0xffff));
                        sys_msa.internal_write_bit_latch(0x9157 + framer_idx*6 + direct_idx*3, 2, rsp->otu_dlol ? 1 : 0);
                        sys_msa.internal_write_bit_latch(0x9157 + framer_idx*6 + direct_idx*3, 1, rsp->otu_dlof ? 1 : 0);
                        sys_msa.internal_write_bit_latch(0x9157 + framer_idx*6 + direct_idx*3, 0, rsp->otu_dlom ? 1 : 0);
                        
                        #if HAS_ODCC  & 0
                        if(framer_idx == 4) {//X00GE
                            sys_msa.internal_write_bit(0x9467 + direct_idx, 2, rsp->otu_dlol ? 1 : 0);
                            sys_msa.internal_write_bit(0x9467 + direct_idx, 1, rsp->otu_dlof ? 1 : 0);
                            sys_msa.internal_write_bit(0x9467 + direct_idx, 0, rsp->otu_dlom ? 1 : 0);
                        }
                        #endif
                        if(0==direct_idx) /*Ingress*/ {
                            alm_otu_dlof_i |= (rsp->otu_dlof !=0);
                            alm_otu_dlom_i |= (rsp->otu_dlom !=0);
                        } else /*Egress*/ {
                            alm_otu_dlof_e |= (rsp->otu_dlof !=0);
                            alm_otu_dlom_e |= (rsp->otu_dlom !=0);
                        }

                    }
                    utils::rtos::delay(10);  // DSP_DELAY
                }
            }
        }

    } else /*DENEB DSP*/{ 
    }
    // sys_msa.set_status_latch_bit(0xb580,13,0xb590,13,alm_otu_dlom,true);
    // sys_msa.set_status_latch_bit(0xb580,15,0xb590,15,alm_otu_dlof,true);
    // sys_msa.internal_write_bit(0xb5B0,13,alm_otu_dlom);
    // sys_msa.internal_write_bit(0xb5B0,15,alm_otu_dlof);
    sys_msa.val_97e0.bit.lof_e |= alm_otu_dlof_e;
    sys_msa.val_97e0.bit.lof_i |= alm_otu_dlof_i;
    sys_msa.val_97e0.bit.lom_e |= alm_otu_dlom_e;
    sys_msa.val_97e0.bit.lom_i |= alm_otu_dlom_i;
}

void DDM::GetOtnGmpAlarms(){
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetOtnGmpAlarms_rsp_t *rsp;
        canopus::IPHI_GetOtnGmpAlarms_rsp_t buf;

        for(int framer_idx =0; framer_idx < 4; framer_idx ++) {
            if(0 != otn_gmp_alm_frm[framer_idx]) {
                rsp = dsp_canopus.GetOtnGmpAlarms(C_Idx2Frm[framer_idx], &buf); 
                if (rsp != NULL) {
                    //status
                    sys_msa.internal_write_bit(0x976D + framer_idx, 4, rsp->odu_map1_dloflom ? 1 : 0);
                    sys_msa.internal_write_bit(0x976D + framer_idx, 3, rsp->odu_map2_dloflom ? 1 : 0);
                    sys_msa.internal_write_bit(0x976D + framer_idx, 2, rsp->gmp_host_dloomfi ? 1 : 0);
                    sys_msa.internal_write_bit(0x976D + framer_idx, 1, rsp->gmp_map1_dloomfi ? 1 : 0);
                    sys_msa.internal_write_bit(0x976D + framer_idx, 0, rsp->gmp_map2_dloomfi ? 1 : 0);
                    //latch
                    sys_msa.internal_write_bit_latch(0x916D + framer_idx, 4, rsp->odu_map1_dloflom ? 1 : 0);
                    sys_msa.internal_write_bit_latch(0x916D + framer_idx, 3, rsp->odu_map2_dloflom ? 1 : 0);
                    sys_msa.internal_write_bit_latch(0x916D + framer_idx, 2, rsp->gmp_host_dloomfi ? 1 : 0);
                    sys_msa.internal_write_bit_latch(0x916D + framer_idx, 1, rsp->gmp_map1_dloomfi ? 1 : 0);
                    sys_msa.internal_write_bit_latch(0x916D + framer_idx, 0, rsp->gmp_map2_dloomfi ? 1 : 0);
                }
                utils::rtos::delay(10);  // DSP_DELAY
            }
        }
    } else /*DENEB DSP*/{ 

    }
    
}

void DDM::GetEthernetAlarms(){
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    bool alm_loa = false;
    bool alm_los_sync = false;
    bool alm_lf = false;
    bool alm_rf = false;
    bool alm_am_lol = false;
    bool alm_blk_lol = false;
    bool alm_pcs_invalid = false;
    bool alm_pcs_error = false;
    bool alm_local_degraded = false;
    bool alm_remote_degraded = false;
    bool alm_pcs_hi_ber = false;
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetEthernetAlarms_rsp_t *rsp;
        canopus::IPHI_GetEthernetAlarms_rsp_t buf;

        for(int framer_idx =0; framer_idx < 5; framer_idx ++){
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) {
                if(0 != eth_alm_frm_dir[framer_idx][direct_idx]) {
                    rsp = dsp_canopus.GetEthernetAlarms(C_Idx2Frm[framer_idx], C_Idx2Dir[direct_idx], &buf);  //direct_idx(0) : Ingress(1); direct_idx(1) : Egress(2)
                    if (rsp != NULL) {
                        //status
                        sys_msa.internal_write_bit(0x9771 + framer_idx*10 + direct_idx*5, 13, rsp->pcs_align_status_n ? 1: 0);
                        sys_msa.internal_write_bit(0x9771 + framer_idx*10 + direct_idx*5, 12, rsp->pcs_lf_detected ? 1: 0);
                        sys_msa.internal_write_bit(0x9771 + framer_idx*10 + direct_idx*5, 11, rsp->pcs_rf_detected ? 1: 0);
                        sys_msa.internal_write_bit(0x9771 + framer_idx*10 + direct_idx*5, 10, rsp->pcs_hi_ber ? 1: 0);
                        sys_msa.internal_write_bit(0x9771 + framer_idx*10 + direct_idx*5, 9, rsp->pcs_hi_ser ? 1: 0);
                        sys_msa.internal_write_bits(0x9771 + framer_idx*10 + direct_idx*5, 0xff << 0, rsp->pcs257_am_lock_n << 0);
                        
                        sys_msa.internal_write(0x9772 + framer_idx*10 + direct_idx*5, (uint16_t)(rsp->pcs66_block_lock_n >> 16 & 0xffff));
                        sys_msa.internal_write(0x9773 + framer_idx*10 + direct_idx*5, (uint16_t)(rsp->pcs66_block_lock_n >> 0 & 0xffff));
                        sys_msa.internal_write(0x9774 + framer_idx*10 + direct_idx*5, (uint16_t)(rsp->pcs66_am_lock_n >> 16 & 0xffff));
                        sys_msa.internal_write(0x9775 + framer_idx*10 + direct_idx*5, (uint16_t)(rsp->pcs66_am_lock_n >> 0 & 0xffff));
                        //latch
                        sys_msa.internal_write_bit_latch(0x9171 + framer_idx*10 + direct_idx*5, 13, rsp->pcs_align_status_n ? 1: 0);
                        sys_msa.internal_write_bit_latch(0x9171 + framer_idx*10 + direct_idx*5, 12, rsp->pcs_lf_detected ? 1: 0);
                        sys_msa.internal_write_bit_latch(0x9171 + framer_idx*10 + direct_idx*5, 11, rsp->pcs_rf_detected ? 1: 0);
                        sys_msa.internal_write_bit_latch(0x9171 + framer_idx*10 + direct_idx*5, 10, rsp->pcs_hi_ber ? 1: 0);
                        sys_msa.internal_write_bit_latch(0x9171 + framer_idx*10 + direct_idx*5, 9, rsp->pcs_hi_ser ? 1: 0);
                        sys_msa.internal_write_bits_latch(0x9171 + framer_idx*10 + direct_idx*5, 0xff << 0, rsp->pcs257_am_lock_n << 0);
                        
                        sys_msa.internal_write_latch(0x9172 + framer_idx*10 + direct_idx*5, (uint16_t)(rsp->pcs66_block_lock_n >> 16 & 0xffff));
                        sys_msa.internal_write_latch(0x9173 + framer_idx*10 + direct_idx*5, (uint16_t)(rsp->pcs66_block_lock_n >> 0 & 0xffff));
                        sys_msa.internal_write_latch(0x9174 + framer_idx*10 + direct_idx*5, (uint16_t)(rsp->pcs66_am_lock_n >> 16 & 0xffff));
                        sys_msa.internal_write_latch(0x9175 + framer_idx*10 + direct_idx*5, (uint16_t)(rsp->pcs66_am_lock_n >> 0 & 0xffff));
                    #if HAS_ODCC
                        uint16_t start_addr = 0x949B + direct_idx * 5 * 6 + framer_idx * 6; // 0x949B:ingress, 0x94b9:egress
                        sys_msa.internal_write_bit_latch(start_addr + 0, 4, rsp->pcs_align_status_n ? 1 : 0);
                        sys_msa.internal_write_bit_latch(start_addr + 0, 3, rsp->pcs_lf_detected ? 1 : 0);
                        sys_msa.internal_write_bit_latch(start_addr + 0, 2, rsp->pcs_rf_detected ? 1 : 0);
                        sys_msa.internal_write_bit_latch(start_addr + 0, 1, rsp->pcs_hi_ber ? 1 : 0);
                        sys_msa.internal_write_bit_latch(start_addr + 0, 0, rsp->pcs_hi_ser ? 1 : 0);
                        sys_msa.internal_write_latch(start_addr + 1, rsp->pcs257_am_lock_n);
                        sys_msa.internal_write_uint32_latch(start_addr + 2, rsp->pcs66_block_lock_n, pdBIG_ENDIAN);
                        sys_msa.internal_write_uint32_latch(start_addr + 4, rsp->pcs66_am_lock_n, pdBIG_ENDIAN);
                    #endif
                        alm_loa |= (rsp->pcs_align_status_n !=0);
                        alm_los_sync |= (rsp->pcs_align_status_n !=0);
                        alm_lf |= (rsp->pcs_lf_detected !=0);
                        alm_rf |= (rsp->pcs_rf_detected !=0);
                        alm_am_lol |= (rsp->pcs257_am_lock_n !=0 || rsp->pcs66_am_lock_n !=0 );
                        alm_blk_lol |= (rsp->pcs66_am_lock_n !=0 );
                        alm_pcs_invalid |= (rsp->pcs_align_status_n !=0 || rsp->pcs257_am_lock_n !=0 || rsp->pcs66_block_lock_n !=0|| rsp->pcs66_am_lock_n !=0);
                        alm_pcs_error |= (rsp->pcs_hi_ber !=0);
                        alm_local_degraded |= (rsp->pcs_lf_detected !=0);
                        alm_remote_degraded |= (rsp->pcs_rf_detected !=0);
                        alm_pcs_hi_ber |= (rsp->pcs_hi_ber !=0);

                    }
                    utils::rtos::delay(10);  // DSP_DELAY
                }
            }
        }

    } else /*DENEB DSP*/{ 
    }
    sys_msa.val_97dd.bit.loa |= alm_loa;
    sys_msa.val_97dd.bit.los_sync |= alm_los_sync;
    sys_msa.val_97dd.bit.lf |= alm_lf;
    sys_msa.val_97dd.bit.rf |= alm_rf;
    sys_msa.val_97dd.bit.am_lol |= alm_am_lol;
    sys_msa.val_97dd.bit.blk_lol |= alm_blk_lol;
    sys_msa.val_97dd.bit.pcs_invalid |= alm_pcs_invalid;
    sys_msa.val_97dd.bit.pcs_error |= alm_pcs_error;
    sys_msa.val_97dd.bit.local_degraded |= alm_local_degraded;
    sys_msa.val_97dd.bit.remote_degraded |= alm_remote_degraded;
    sys_msa.val_97dd.bit.pcs_hi_ber |= alm_pcs_hi_ber;
}
void DDM::GetFlexOAlarms(){
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    bool has_lol = false;
    bool has_loflom = false;
    bool has_gidm = false;
    bool has_pmm= false;
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetFlexOAlarms_rsp_t *rsp;
        canopus::IPHI_GetFlexOAlarms_rsp_t buf;

        for(int framer_idx =0; framer_idx < 4; framer_idx ++){
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) { //No real direction in Canopus
                if(0 != flexo_alm_frm_dir[framer_idx][direct_idx]) {
                    rsp = dsp_canopus.GetFlexOAlarms(C_Idx2Frm[framer_idx], &buf); 
                    if (rsp != NULL) {
                        //status
                        sys_msa.internal_write_bit(0x97A3 + framer_idx*2 + direct_idx, 5, rsp->flexo_dlol ? 1: 0);
                        sys_msa.internal_write_bit(0x97A3 + framer_idx*2 + direct_idx, 4, rsp->flexo_dlom ? 1: 0);
                        sys_msa.internal_write_bit(0x97A3 + framer_idx*2 + direct_idx, 3, rsp->flexo_dloflom ? 1: 0);
                        sys_msa.internal_write_bit(0x97A3 + framer_idx*2 + direct_idx, 2, rsp->flexo_drdi ? 1: 0);
                        sys_msa.internal_write_bit(0x97A3 + framer_idx*2 + direct_idx, 1, rsp->flexo_dgidm ? 1: 0);
                        sys_msa.internal_write_bit(0x97A3 + framer_idx*2 + direct_idx, 0, rsp->flexo_dpmm ? 1: 0);
                        //latch
                        sys_msa.internal_write_bit_latch(0x91A3 + framer_idx*2 + direct_idx, 5, rsp->flexo_dlol ? 1: 0);
                        sys_msa.internal_write_bit_latch(0x91A3 + framer_idx*2 + direct_idx, 4, rsp->flexo_dlom ? 1: 0);
                        sys_msa.internal_write_bit_latch(0x91A3 + framer_idx*2 + direct_idx, 3, rsp->flexo_dloflom ? 1: 0);
                        sys_msa.internal_write_bit_latch(0x91A3 + framer_idx*2 + direct_idx, 2, rsp->flexo_drdi ? 1: 0);
                        sys_msa.internal_write_bit_latch(0x91A3 + framer_idx*2 + direct_idx, 1, rsp->flexo_dgidm ? 1: 0);
                        sys_msa.internal_write_bit_latch(0x91A3 + framer_idx*2 + direct_idx, 0, rsp->flexo_dpmm ? 1: 0);

                        has_lol |= (rsp->flexo_dlol != 0); // ism_status
                        has_loflom |= (rsp->flexo_dloflom != 0);
                        has_gidm |= (rsp->flexo_dgidm != 0);
                        has_pmm |= (rsp->flexo_dpmm != 0);
                    }
                    utils::rtos::delay(10);  // DSP_DELAY
                }
            }
        }

    } else /*DENEB DSP*/{ 
    }
    // sys_msa.internal_write(0x97DF, (has_lol << 3) | (has_loflom << 2) | (has_gidm << 1) | has_pmm);
    sys_msa.internal_write_latch(0x97DF, (has_lol << 3) | (has_loflom << 2) | (has_gidm << 1) | has_pmm);
    
}
void DDM::GetFlexEAlarms(){
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetFlexEAlarms_rsp_t *rsp;
        canopus::IPHI_GetFlexEAlarms_rsp_t buf;

        for(int framer_idx =0; framer_idx < 4; framer_idx ++){
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) {
                if(0 != flexe_alm_frm_dir[framer_idx][direct_idx]) {
                    rsp = dsp_canopus.GetFlexEAlarms(C_Idx2Frm[framer_idx], C_Idx2Dir[direct_idx], &buf); //direct_idx(0) : Ingress(1); direct_idx(1) : Egress(2)
                    if (rsp != NULL) {
                        //status
                        sys_msa.internal_write_bit(0x97AB + framer_idx, 4+direct_idx*8, rsp->flexe_drdi ? 1: 0);
                        sys_msa.internal_write_bit(0x97AB + framer_idx, 3+direct_idx*8, rsp->flexe_dgidm ? 1: 0);
                        sys_msa.internal_write_bit(0x97AB + framer_idx, 2+direct_idx*8, rsp->flexe_dpmm ? 1: 0);
                        sys_msa.internal_write_bit(0x97AB + framer_idx, 1+direct_idx*8, rsp->flexe_dlof ? 1: 0);
                        sys_msa.internal_write_bit(0x97AB + framer_idx, 0+direct_idx*8, rsp->flexe_dlom ? 1: 0);

                        //latch
                        sys_msa.internal_write_bit_latch(0x91AB + framer_idx, 4+direct_idx*8, rsp->flexe_drdi ? 1: 0);
                        sys_msa.internal_write_bit_latch(0x91AB + framer_idx, 3+direct_idx*8, rsp->flexe_dgidm ? 1: 0);
                        sys_msa.internal_write_bit_latch(0x91AB + framer_idx, 2+direct_idx*8, rsp->flexe_dpmm ? 1: 0);
                        sys_msa.internal_write_bit_latch(0x91AB + framer_idx, 1+direct_idx*8, rsp->flexe_dlof ? 1: 0);
                        sys_msa.internal_write_bit_latch(0x91AB + framer_idx, 0+direct_idx*8, rsp->flexe_dlom ? 1: 0);
                    }
                    utils::rtos::delay(10);  // DSP_DELAY
                }
            }
        }
    } else /*DENEB DSP*/{ 
    }
    
}
// static uint8_t testIdx=0;
void DDM::GetLineOpticalChannelMonitorsAll() {
    // if (app::msa::MSA::DISABLE_CD_REPORT() || !ec::dsp::dsp_is_ready()) {
    //     return;
    // }
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetLineOpticalChannelMonitorsAll_rsp_t buf;
        canopus::IPHI_GetLineOpticalChannelMonitorsAll_rsp_t *rsp; //  = &_pm_buf;
        rsp = dsp_canopus.GetLineOpticalChannelMonitorsAll((canopus::IPHI_GetLineOpticalChannelMonitorsAll_rsp_t*)&buf);
        if (rsp == NULL) {
            utils::rtos::delay(10); // DSP_DELAY
            return;
        }
        // sys_msa.internal_write(0x97AF, rsp->q_average * 10 / (1 << 12)); //0.1dB
        sys_msa.internal_write(0x97AF, rsp->q_average); //raw data
        sys_msa.internal_write(0xB980, rsp->q_average * 10 / (1 << 12));
        sys_msa.internal_write(0xB990, rsp->q_average * 10 / (1 << 12));
        sys_msa.internal_write(0xB9a0, rsp->q_min * 10 / (1 << 12));
        sys_msa.internal_write(0xB9b0, rsp->q_max * 10 / (1 << 12));

        // sys_msa.internal_write(0x97B0, (int16_t)(-1 * (float)rsp->cd_average / (1 << 6))); //ns/nm
        sys_msa.internal_write(0x97B0, rsp->cd_average); //raw data

        // int16_t test_val = 2512;
        // int32_t cd_test = (int32_t)(-1 * test_val * 1000.0f / (1 << 6));
        // if(testIdx ++ %2) {
        //     cd_test = 0;
        // }
        int32_t cd_aver = (int32_t)(-1 * rsp->cd_average * 1000.0f / (1 << 6)); // ns->ps
        int32_t cd_min = (int32_t)(-1 * rsp->cd_min * 1000.0f / (1 << 6));  // ns->ps
        int32_t cd_max = (int32_t)(-1 * rsp->cd_max * 1000.0f / (1 << 6));  // ns->ps
        sys_msa.internal_write_uint32(0xB800, cd_aver, pdBIG_ENDIAN, 0x10); // 0xB800, 0xB810
        sys_msa.internal_write_uint32(0xB820, cd_aver, pdBIG_ENDIAN, 0x10); // 0xB820, 0xB830
        sys_msa.internal_write_uint32(0xB840, cd_min, pdBIG_ENDIAN, 0x10);  // 0xB840, 0xB850
        sys_msa.internal_write_uint32(0xB860, cd_max, pdBIG_ENDIAN, 0x10);  // 0xB860, 0xB870

        // sys_msa.internal_write(0xB800, (int16_t)( cd_aver >> 16) );    // current
        // sys_msa.internal_write(0xB810, (int16_t)( cd_aver & 0xFFFF)); 
        // sys_msa.internal_write(0xB820, (int16_t)( cd_aver >> 16));      // average
        // sys_msa.internal_write(0xB830, (int16_t)( cd_aver & 0xFFFF));
        // sys_msa.internal_write(0xB840, (int16_t)( cd_min >> 16) );      // min
        // sys_msa.internal_write(0xB850, (int16_t)( cd_min & 0xFFFF));
        // sys_msa.internal_write(0xB860, (int16_t)( cd_max >> 16) );      // max
        // sys_msa.internal_write(0xB870, (int16_t)( cd_max & 0xFFFF));

        // sys_msa.internal_write(0x97B1, (int16_t)rsp->dgd_average / (1 << 4));
        sys_msa.internal_write(0x97B1, rsp->dgd_average); //raw data
        sys_msa.internal_write(0xB880, (int16_t)rsp->dgd_average / (1 << 4));
        sys_msa.internal_write(0xB890, (int16_t)rsp->dgd_average / (1 << 4));
        sys_msa.internal_write(0xB8a0, (int16_t)rsp->dgd_min / (1 << 4));
        sys_msa.internal_write(0xB8b0, (int16_t)rsp->dgd_max / (1 << 4));
        
        // sys_msa.internal_write(0x97B2, rsp->pdl_average * 10 / (1 << 8)); //0.1dB
        sys_msa.internal_write(0x97B2, rsp->pdl_average); //raw data
        // sys_msa.internal_write(0xB940, rsp->pdl_average * 10 / (1 << 8));
        // sys_msa.internal_write(0xB950, rsp->pdl_average * 10 / (1 << 8));
        // sys_msa.internal_write(0xB960, rsp->pdl_min * 10 / (1 << 8));
        // sys_msa.internal_write(0xB970, rsp->pdl_max * 10 / (1 << 8));
        
        uint16_t pdl_aver = rsp->pdl_average * 10 / (1 << 8);
        uint16_t pdl_min = rsp->pdl_min * 10 / (1 << 8);
        uint16_t pdl_max = rsp->pdl_max * 10 / (1 << 8);
        #if HAS_PDL_CALIB
        if(1 == sys_ddm.ddm_other_inram.en_pdl_calib) {
            pdl_aver = sys_ddm.ddm_other_inram.pdl_b + sys_ddm.ddm_other_inram.pdl_k * pdl_aver;
            pdl_min = sys_ddm.ddm_other_inram.pdl_b + sys_ddm.ddm_other_inram.pdl_k * pdl_min;
            pdl_max = sys_ddm.ddm_other_inram.pdl_b + sys_ddm.ddm_other_inram.pdl_k * pdl_max;
        }
        #endif
        sys_msa.internal_write(0xB940, pdl_aver);
        sys_msa.internal_write(0xB950, pdl_aver);
        sys_msa.internal_write(0xB960, pdl_min);
        sys_msa.internal_write(0xB970, pdl_max);
        
        //HAS_OSNR_CALIBRATION
        if(sys_ddm.ddm_other_inram.num_calib > app::ddm::DDM::DDM_OSNR_CALIBRATE_MAX_NUM 
            || sys_ddm.ddm_other_inram.num_calib <= 0) {
            // sys_msa.internal_write(0x97B3, (uint16_t)((float)rsp->osnr_average * 10 / (1<<8))); //0.1dB
            sys_msa.internal_write(0xBA00, (uint16_t)(rsp->osnr_average / 256.f * 10));
            sys_msa.internal_write(0xBA10, (uint16_t)(rsp->osnr_average / 256.f * 10));
            sys_msa.internal_write(0xBA20, (uint16_t)(rsp->osnr_min / 256.f * 10));
            sys_msa.internal_write(0xBA30, (uint16_t)(rsp->osnr_max / 256.f * 10));
#if HAS_ODCC
            sys_msa.internal_write(0x951B, (uint16_t)(rsp->osnr_average / 256.f * 100));  // unit 0.01dB
#endif            
        } else {
            float ddm_osnr = sys_ddm.OSNR_calc(rsp->evm_average); //dB
            // #if HAS_OSNR_CALI_EVM
            // if(sys_ddm.ddm_other_inram.osnr_cali_type !=1) { //MSE
            // #endif
            //     ddm_osnr = sys_ddm.OSNR_calc(); //dB
            // #if HAS_OSNR_CALI_EVM
            // } else {    //EVM
            //     ddm_osnr = sys_ddm.OSNR_calc_EVM(rsp->evm_average); //dB
            // }
            // #endif
            // sys_msa.internal_write(0x97B3, (uint16_t)(ddm_osnr * 10)); //0.1dB
            sys_msa.internal_write(0xBA00, (uint16_t)(ddm_osnr * 10)); //0.1dB
            sys_msa.internal_write(0xBA10, (uint16_t)(ddm_osnr * 10));
            sys_msa.internal_write(0xBA20, (uint16_t)(ddm_osnr * 10));
            sys_msa.internal_write(0xBA30, (uint16_t)(ddm_osnr * 10));
#if HAS_ODCC
            sys_msa.internal_write(0x951B, (uint16_t)(ddm_osnr * 100)); // unit 0.01dB
#endif            
        }
        sys_msa.internal_write(0x97B3, rsp->osnr_average); //raw data
        sys_msa.internal_write(0x97B4, rsp->esnr_average); //raw data
        // sys_msa.internal_write(0x97B4, (uint16_t)((float)rsp->esnr_average * 10 / (1<<8))); //0.1dB

        // sys_msa.internal_write(0x97B5, (int16_t)(rsp->cfo_average / (1<<2)));
        sys_msa.internal_write(0x97B5, rsp->cfo_average); //raw data
        sys_msa.internal_write(0xB9C0, (int16_t)(rsp->cfo_average / 4));
        sys_msa.internal_write(0xB9D0, (int16_t)(rsp->cfo_average / 4));
        sys_msa.internal_write(0xB9E0, (int16_t)(rsp->cfo_min / 4));
        sys_msa.internal_write(0xB9F0, (int16_t)(rsp->cfo_max / 4));
        #if 0
        sys_msa.internal_write(0x97B6, (uint16_t)((float)rsp->evm_average / (1<<8)));
        sys_msa.internal_write(0x97B7, (uint16_t)((float)rsp->sop_average / (1<<4)));
        sys_msa.internal_write(0x97B8, (int16_t)((float)rsp->rx_angle_average_h / (1<<8)));
        sys_msa.internal_write(0x97B9, (int16_t)((float)rsp->rx_angle_average_v / (1<<8)));
        sys_msa.internal_write(0x97BA, (uint16_t)((float)rsp->rx_gain_mism_average_h / (1<<8)));
        sys_msa.internal_write(0x97BB, (uint16_t)((float)rsp->rx_gain_mism_average_v / (1<<8)));
        sys_msa.internal_write(0x97BC, (int16_t)((float)rsp->rx_skew_average_h / (1<<8)));
        sys_msa.internal_write(0x97BD, (int16_t)((float)rsp->rx_skew_average_v / (1<<8)));
        sys_msa.internal_write(0x97BE, (int16_t)((float)rsp->rx_dc_average_h / (1<<8)));
        sys_msa.internal_write(0x97BF, (int16_t)((float)rsp->rx_dc_average_v / (1<<8)));
        sys_msa.internal_write(0x97C0, (int16_t)((float)rsp->tx_angle_average_h / (1<<8)));
        sys_msa.internal_write(0x97C1, (int16_t)((float)rsp->tx_angle_average_v / (1<<8)));
        sys_msa.internal_write(0x97C2, (uint16_t)((float)rsp->tx_gain_mism_average_h / (1<<8)));
        sys_msa.internal_write(0x97C3, (uint16_t)((float)rsp->tx_gain_mism_average_v / (1<<8)));
        sys_msa.internal_write(0x97C4, (int16_t)((float)rsp->tx_skew_average_h / (1<<8)));
        sys_msa.internal_write(0x97C5, (int16_t)((float)rsp->tx_skew_average_v / (1<<8)));
        sys_msa.internal_write(0x97C6, (uint16_t)((float)rsp->rx_csr_average_h / (1<<8)));
        sys_msa.internal_write(0x97C7, (uint16_t)((float)rsp->rx_csr_average_v / (1<<8)));
        #else //raw data
        sys_msa.internal_write(0x97B6, rsp->evm_average);

        #if HAS_SOP_AVERAGE
        uint16_t sop_aver_num = (sys_msa.internal_read_sub(0x90f0, app::msa::MSA::REG_TYPE::VENDOR_PRIVATE) & 0xf) + 1; //max=16
        if(sop_aver_num <= 16 && sop_aver_num > 0) {
            sys_ddm.sop_moving_buf[sop_index++ % sop_aver_num] = rsp->sop_max;      
            uint32_t sum = 0;
            for (uint8_t i = 0; i < sop_aver_num; i++) {        
                sum += sys_ddm.sop_moving_buf[i];    
            }    
            uint16_t sop_max_aver =  (uint16_t)(sum / sop_aver_num);
            if(1==sys_ddm.ddm_other_inram.en_sop_calib) {
                sop_max_aver = sys_ddm.ddm_other_inram.sop_k * sop_max_aver + sys_ddm.ddm_other_inram.sop_b;
            }
            sys_msa.internal_write(0x97B7, sop_max_aver); //raw data
        }
        #else
        sys_msa.internal_write(0x97B7, rsp->sop_max); //raw data
        #endif
        // sys_msa.internal_write(0x97B7, rsp->sop_average);
        sys_msa.internal_write(0x97B8, rsp->rx_angle_average_h);
        sys_msa.internal_write(0x97B9, rsp->rx_angle_average_v);
        sys_msa.internal_write(0x97BA, rsp->rx_gain_mism_average_h);
        sys_msa.internal_write(0x97BB, rsp->rx_gain_mism_average_v);
        sys_msa.internal_write(0x97BC, rsp->rx_skew_average_h);
        sys_msa.internal_write(0x97BD, rsp->rx_skew_average_v);
        sys_msa.internal_write(0x97BE, rsp->rx_dc_average_h);
        sys_msa.internal_write(0x97BF, rsp->rx_dc_average_v);
        sys_msa.internal_write(0x97C0, rsp->tx_angle_average_h);
        sys_msa.internal_write(0x97C1, rsp->tx_angle_average_v);
        sys_msa.internal_write(0x97C2, rsp->tx_gain_mism_average_h);
        sys_msa.internal_write(0x97C3, rsp->tx_gain_mism_average_v);
        sys_msa.internal_write(0x97C4, rsp->tx_skew_average_h);
        sys_msa.internal_write(0x97C5, rsp->tx_skew_average_v);
        sys_msa.internal_write(0x97C6, rsp->rx_csr_average_h);  //Only Canopus
        sys_msa.internal_write(0x97C7, rsp->rx_csr_average_v);  //Only Canopus
        #endif   
                       
        utils::rtos::delay(10); // DSP_DELAY
    } else /*DENEB DSP*/{ 
    }     
}

void DDM::GetLineIngressDspStatus() {
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }

    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetLineIngressDspStatus_rsp_t buf;
        canopus::IPHI_GetLineIngressDspStatus_rsp_t *rsp;
        rsp = dsp_canopus.GetLineIngressDspStatus((canopus::IPHI_GetLineIngressDspStatus_rsp_t *)&buf);
        if (rsp == NULL) {
            utils::rtos::delay(10); // DSP_DELAY
            return;
        }
        #if 0
        float mse_hi_dB = 10 * log10(((float)(rsp->mse_hi)) / (float)(1<<11));
        float mse_hq_dB = 10 * log10(((float)(rsp->mse_hq)) / (float)(1<<11));
        float mse_vi_dB = 10 * log10(((float)(rsp->mse_vi)) / (float)(1<<11));
        float mse_vq_dB = 10 * log10(((float)(rsp->mse_vq)) / (float)(1<<11));
        sys_msa.internal_write(0x97C8, (uint16_t)((float)rsp->amplitude_hi * 100/ (1<<15)));    //0.01
        sys_msa.internal_write(0x97C9, (uint16_t)((float)rsp->amplitude_hq * 100/ (1<<15)));
        sys_msa.internal_write(0x97CA, (uint16_t)((float)rsp->amplitude_vi * 100/ (1<<15)));
        sys_msa.internal_write(0x97CB, (uint16_t)((float)rsp->amplitude_vq * 100/ (1<<15)));
        sys_msa.internal_write(0x97CC, (int16_t)(mse_hi_dB * 100)); //0.01dB
        sys_msa.internal_write(0x97CD, (int16_t)(mse_hq_dB * 100));
        sys_msa.internal_write(0x97CE, (int16_t)(mse_vi_dB * 100));
        sys_msa.internal_write(0x97CF, (int16_t)(mse_vq_dB * 100));
        sys_msa.internal_write(0x97D0, (int16_t)(rsp->cg_h));
        sys_msa.internal_write(0x97D1, (int16_t)(rsp->cg_v));
        sys_msa.internal_write(0x97D2, (uint16_t)(100 * sqrt((float)rsp->evm_h / (1<<11)))); //0.01
        sys_msa.internal_write(0x97D3, (uint16_t)(100 * sqrt((float)rsp->evm_v / (1<<11))));
        #else //Raw data
        sys_msa.internal_write(0x97C8, rsp->amplitude_hi);    
        sys_msa.internal_write(0x97C9, rsp->amplitude_hq);
        sys_msa.internal_write(0x97CA, rsp->amplitude_vi);
        sys_msa.internal_write(0x97CB, rsp->amplitude_vq);
        sys_msa.internal_write(0x97CC, rsp->mse_hi); 
        sys_msa.internal_write(0x97CD, rsp->mse_hq);
        sys_msa.internal_write(0x97CE, rsp->mse_vi);
        sys_msa.internal_write(0x97CF, rsp->mse_vq);
        sys_msa.internal_write(0x97D0, rsp->cg_h);
        sys_msa.internal_write(0x97D1, rsp->cg_v);
        sys_msa.internal_write(0x97D2, rsp->evm_h); 
        sys_msa.internal_write(0x97D3, rsp->evm_v);
            
        #endif
        utils::rtos::delay(10); // DSP_DELAY
    } else /*DENEB DSP*/{ 
    }
}

void DDM::GetLineIngressAgcStatus() {
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetLineIngressAgcStatus_rsp_t buf;
        canopus::IPHI_GetLineIngressAgcStatus_rsp_t *rsp;
        rsp = dsp_canopus.GetLineIngressAgcStatus((canopus::IPHI_GetLineIngressAgcStatus_rsp_t *)&buf);
        if (rsp == NULL) {
            return;
        }
        #if 0
        sys_msa.internal_write(0x97D4, (uint16_t)(1000 * rsp->amplitude_hi / (1 << 15))); //0.001
        sys_msa.internal_write(0x97D5, (uint16_t)(1000 * rsp->amplitude_hq / (1 << 15)));
        sys_msa.internal_write(0x97D6, (uint16_t)(1000 * rsp->amplitude_vi / (1 << 15)));
        sys_msa.internal_write(0x97D7, (uint16_t)(1000 * rsp->amplitude_vq / (1 << 15)));
        sys_msa.internal_write(0x97D8, (uint16_t)(1000 * rsp->gain_hi / (1 << 8))); //0.001
        sys_msa.internal_write(0x97D9, (uint16_t)(1000 * rsp->gain_hq / (1 << 8)));
        sys_msa.internal_write(0x97DA, (uint16_t)(1000 * rsp->gain_vi / (1 << 8)));
        sys_msa.internal_write(0x97DB, (uint16_t)(1000 * rsp->gain_vq / (1 << 8)));
        #else 
        sys_msa.internal_write(0x97D4, rsp->amplitude_hi); 
        sys_msa.internal_write(0x97D5, rsp->amplitude_hq);
        sys_msa.internal_write(0x97D6, rsp->amplitude_vi);
        sys_msa.internal_write(0x97D7, rsp->amplitude_vq);
        sys_msa.internal_write(0x97D8, rsp->gain_hi); 
        sys_msa.internal_write(0x97D9, rsp->gain_hq);
        sys_msa.internal_write(0x97DA, rsp->gain_vi);
        sys_msa.internal_write(0x97DB, rsp->gain_vq);
        #endif 
        utils::rtos::delay(10); // DSP_DELAY
    } else /*DENEB DSP*/{ 
    }
}

/*PerformanceMons_PMCycle*/
//  performance monitor
static app::msa::PM_STAT pm_count[5][2];    //accum since reset

static uint64_t accum_uncorrect_ingress_allframer_accum = 0;    //accum since reset
static uint64_t accum_uncorrect_egress_allframer_accum = 0;     //accum since reset
//FEC
void DDM::GetErrorCorrectionStatistics(){
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if(is_canopus()) /*CANOPUS DSP*/{

        canopus::IPHI_GetErrorCorrectionStatistics_rsp_t buf;
        canopus::IPHI_GetErrorCorrectionStatistics_rsp_t *rsp;

        uint8_t line_ingress_count = 0;
        uint8_t host_egress_count = 0;
        app::msa::PM_STAT_ALL pm_count_all[2] = {0};    //0:ingress(line), 1:egress(host), clear per PM interval
        // memset(pm_count_all, 0 ,sizeof(pm_count_all)); //clear every period
        bool dsp_ingress_data_valid = true; // if all ingress data is valid
        bool dsp_egress_data_valid = true;  // if all egress data is valid
        for(int framer_idx =0; framer_idx < 5; framer_idx ++){          //A/B/C/D/X00GE
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) {     //0:ingress(LINE), 1:egress(HOST)
                if(0 != err_corr_stat_frm_dir[framer_idx][direct_idx]) {
                    rsp = dsp_canopus.GetErrorCorrectionStatistics(C_Idx2Frm[framer_idx], C_Idx2Dir[direct_idx], &buf); //direct_idx(0) : Ingress(1); direct_idx(1) : Egress(2)

                    if(rsp->accum_bit_count > 0 && rsp != NULL) { // valid rsp
                    // if (rsp != NULL) {
                        bool current_data_valid = (1 != rsp->accum_bit_count || 1 != rsp->accum_uncorrected_codeword_count); // if unlock, all value will be 1, invalid data, no need to accumulate
                        if(0 == direct_idx) { //0:ingress(LINE)
                            dsp_ingress_data_valid &= current_data_valid; 
                        } else { //1:egress(HOST)
                            dsp_egress_data_valid &= current_data_valid;
                        }
                        #if HAS_ODCC
                        if(direct_idx ==1) {
                            memcpy(&sys_odcc.HostErrorCorrection_buf[framer_idx], &buf, sizeof(buf));
                        }
                        #endif
                        sys_msa.internal_write_uint64(0x9800 + direct_idx*16 + framer_idx*16*2, rsp->accum_bit_count, pdBIG_ENDIAN);                    // 0x9800-0x9803
                        sys_msa.internal_write_uint64(0x9804 + direct_idx*16 + framer_idx*16*2, rsp->accum_corrected_error_count, pdBIG_ENDIAN);        // 0x9804-0x9807
                        sys_msa.internal_write_uint64(0x9808 + direct_idx*16 + framer_idx*16*2, rsp->accum_uncorrected_codeword_count, pdBIG_ENDIAN);   // 0x9808-0x980B
                        sys_msa.internal_write_uint64(0x980C + direct_idx*16 + framer_idx*16*2, rsp->accum_codeword_count, pdBIG_ENDIAN);               // 0x980C-0x980F
                        if( current_data_valid ) { // only accum while data valid
                            pm_count[framer_idx][direct_idx].accum_uncorrected_codeword_count_accum += rsp->accum_uncorrected_codeword_count;
                        }
                        sys_msa.internal_write_uint64(0x906E + direct_idx*4 + framer_idx*4*2, pm_count[framer_idx][direct_idx].accum_uncorrected_codeword_count_accum, pdBIG_ENDIAN); 
                                            
                        pm_count_all[direct_idx].accum_corrected_error_count += rsp->accum_corrected_error_count;
                        pm_count_all[direct_idx].accum_bit_count += rsp->accum_bit_count;
                        pm_count_all[direct_idx].accum_prefec_ber += (float)rsp->accum_corrected_error_count / (float)rsp->accum_bit_count;             //accum, pre

                        pm_count_all[direct_idx].accum_uncorrected_codeword_count += rsp->accum_uncorrected_codeword_count;
                        pm_count_all[direct_idx].accum_codeword_count += rsp->accum_codeword_count;
                        pm_count_all[direct_idx].accum_postfec_ber += (float)rsp->accum_uncorrected_codeword_count / (float)rsp->accum_codeword_count;   //accum, post

                        pm_count_all[direct_idx].max_corrected_error_count += rsp->max_corrected_error_count;
                        pm_count_all[direct_idx].max_corrected_bit_count += rsp->max_corrected_bit_count;
                        pm_count_all[direct_idx].max_prefec_ber += (float)rsp->max_corrected_error_count / (float)rsp->max_corrected_bit_count;          //max, pre

                        pm_count_all[direct_idx].max_uncorrected_codeword_count += rsp->max_uncorrected_codeword_count;
                        pm_count_all[direct_idx].max_codeword_count += rsp->max_codeword_count;
                        pm_count_all[direct_idx].max_postfec_ber += (float)rsp->max_uncorrected_codeword_count / (float)rsp->max_codeword_count;         //max, post

                        pm_count_all[direct_idx].min_corrected_error_count += rsp->min_corrected_error_count;
                        pm_count_all[direct_idx].min_corrected_bit_count += rsp->min_corrected_bit_count;
                        pm_count_all[direct_idx].min_prefec_ber += (float)rsp->min_corrected_error_count / (float)rsp->min_corrected_bit_count;          //min, pre
                        
                        pm_count_all[direct_idx].min_uncorrected_codeword_count += rsp->min_uncorrected_codeword_count;
                        pm_count_all[direct_idx].min_codeword_count += rsp->min_codeword_count;
                        pm_count_all[direct_idx].min_postfec_ber += (float)rsp->min_uncorrected_codeword_count / (float)rsp->min_codeword_count;         //min, post

                        if(0 == direct_idx) { // Ingress.line
                            line_ingress_count ++;
                        } else if(1 == direct_idx) { // egress,host
                            host_egress_count ++;
                        }
                        uint16_t prefec_ber_addr = 0x905A + direct_idx*2 + framer_idx*2*2; // pre-fec Ber of every framer 
                        #if HAS_DATA_COHERENCY
                        if (0 < rsp->accum_bit_count) {
                        #else
                        if (!sys_msa.check_multi_word_flag(prefec_ber_addr) && 0 < rsp->accum_bit_count) {  
                        #endif
                            sys_msa.internal_write_float(prefec_ber_addr, (float)rsp->accum_corrected_error_count / (float)rsp->accum_bit_count, pdBIG_ENDIAN); 
                        }
                    }

                    utils::rtos::delay(5);  // DSP_DELAY
                }
            }
        }
        #if HAS_DATA_COHERENCY
        if (0 < line_ingress_count) {
        #else
        if (line_ingress_count > 0 && (!sys_msa.check_multi_word_flag(0x9050)) ) {
        #endif
            sys_msa.internal_write_float(0x9050, pm_count_all[0].accum_prefec_ber/line_ingress_count, pdBIG_ENDIAN);
        }
        #if HAS_DATA_COHERENCY
        if (0 < line_ingress_count) {
        #else
        if (line_ingress_count > 0 && (!sys_msa.check_multi_word_flag(0x9098)) ) {
        #endif
            sys_msa.internal_write_float(0x9098, pm_count_all[0].accum_postfec_ber/line_ingress_count, pdBIG_ENDIAN);
        }
        #if HAS_DATA_COHERENCY
        if (0 < host_egress_count) {
        #else
        if (host_egress_count > 0 && (!sys_msa.check_multi_word_flag(0x909A)) ) {
        #endif
            sys_msa.internal_write_float(0x909A, pm_count_all[1].accum_prefec_ber/host_egress_count, pdBIG_ENDIAN);
        }
        #if HAS_DATA_COHERENCY
        if (0 < host_egress_count) {
        #else
        if (host_egress_count > 0 && (!sys_msa.check_multi_word_flag(0x909C)) ) {
        #endif
            sys_msa.internal_write_float(0x909C, pm_count_all[1].accum_postfec_ber/host_egress_count, pdBIG_ENDIAN);
        }

        if(dsp_ingress_data_valid) {
            accum_uncorrect_ingress_allframer_accum += pm_count_all[0].accum_uncorrected_codeword_count;
        }
        if(dsp_egress_data_valid) {
            accum_uncorrect_egress_allframer_accum += pm_count_all[1].accum_uncorrected_codeword_count;
        }
        sys_msa.internal_write_uint64(0x9052, pm_count_all[0].accum_uncorrected_codeword_count, pdBIG_ENDIAN);
        sys_msa.internal_write_uint64(0x9056, accum_uncorrect_ingress_allframer_accum, pdBIG_ENDIAN);  
        sys_msa.internal_write_uint64(0x909E, pm_count_all[1].accum_uncorrected_codeword_count, pdBIG_ENDIAN);
        sys_msa.internal_write_uint64(0x90A2, accum_uncorrect_egress_allframer_accum, pdBIG_ENDIAN);                        
        sys_msa.internal_write_uint48(0xb5c0, pm_count_all[0].accum_corrected_error_count & 0xffffffffffff, pdBIG_ENDIAN);
        sys_msa.internal_write_uint32(0xb5c3, pm_count_all[0].accum_uncorrected_codeword_count & 0xffffffff, pdBIG_ENDIAN);
        #if HAS_ODCC
        if(line_ingress_count > 0) {
            //PRE-FEC BER ALL-FRAMER AVERAGE
            sys_msa.write_exponent_odcc(0x94DB, pm_count_all[0].accum_prefec_ber/line_ingress_count);
            sys_msa.internal_write_uint64(0x94DC, pm_count_all[0].accum_corrected_error_count/line_ingress_count, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(0x94E0, pm_count_all[0].accum_bit_count/line_ingress_count, pdBIG_ENDIAN);

            sys_msa.write_exponent_odcc(0x94E4, pm_count_all[0].max_prefec_ber/line_ingress_count);
            sys_msa.internal_write_uint64(0x94E5, pm_count_all[0].max_corrected_error_count/line_ingress_count, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(0x94E9, pm_count_all[0].max_corrected_bit_count/line_ingress_count, pdBIG_ENDIAN);

            sys_msa.write_exponent_odcc(0x94ED, pm_count_all[0].min_prefec_ber/line_ingress_count);
            sys_msa.internal_write_uint64(0x94EE, pm_count_all[0].min_corrected_error_count/line_ingress_count, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(0x94F2, pm_count_all[0].min_corrected_bit_count/line_ingress_count, pdBIG_ENDIAN);
            //POST-FEC BER ALL-FRAMER AVERAGE
            sys_msa.write_exponent_odcc(0x9500, pm_count_all[0].accum_postfec_ber/line_ingress_count);
            sys_msa.internal_write_uint64(0x9501, pm_count_all[0].accum_uncorrected_codeword_count/line_ingress_count, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(0x9505, pm_count_all[0].accum_codeword_count/line_ingress_count, pdBIG_ENDIAN);

            sys_msa.write_exponent_odcc(0x9509, pm_count_all[0].max_postfec_ber/line_ingress_count);
            sys_msa.internal_write_uint64(0x950A, pm_count_all[0].max_uncorrected_codeword_count/line_ingress_count, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(0x950E, pm_count_all[0].max_codeword_count/line_ingress_count, pdBIG_ENDIAN);

            sys_msa.write_exponent_odcc(0x9512, pm_count_all[0].min_postfec_ber/line_ingress_count);
            sys_msa.internal_write_uint64(0x9513, pm_count_all[0].min_uncorrected_codeword_count/line_ingress_count, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(0x9517, pm_count_all[0].min_codeword_count/line_ingress_count, pdBIG_ENDIAN);
        }
        #endif

    } else /*DENEB DSP*/{ 
    }
    
}

void DDM::GetPcsErrorStatistics(){
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    bool alm_pcs_bip = false;
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetPcsErrorStatistics_rsp_t buf;
        canopus::IPHI_GetPcsErrorStatistics_rsp_t *rsp;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++){
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) {
                if(0 != pcs_err_stat_frm_dir[framer_idx][direct_idx]) {
                    rsp = dsp_canopus.GetPcsErrorStatistics(C_Idx2Frm[framer_idx], C_Idx2Dir[direct_idx], &buf); //direct_idx(0) : Ingress(1); direct_idx(1) : Egress(2)

                    if (rsp != NULL) {
                        #if HAS_ODCC
                        memcpy(&sys_odcc.PcsErrorStatistics_buf[framer_idx][direct_idx], &buf, sizeof(buf));
                        #endif
                        sys_msa.internal_write_uint64(0x98A0 + direct_idx*16 + framer_idx*16*2, rsp->accum_bip8_count, pdBIG_ENDIAN); // 0x98A0-0x98A3
                        sys_msa.internal_write_uint64(0x98A4 + direct_idx*16 + framer_idx*16*2, rsp->accum_bip8_error_count, pdBIG_ENDIAN); // 0x98A4-0x98A7
                        sys_msa.internal_write_uint64(0x98A8 + direct_idx*16 + framer_idx*16*2, rsp->accum_sh_count, pdBIG_ENDIAN); // 0x98A8-0x98AB
                        sys_msa.internal_write_uint64(0x98AC + direct_idx*16 + framer_idx*16*2, rsp->accum_sh_error_count, pdBIG_ENDIAN); // 0x98AC-0x98AF
                        alm_pcs_bip |= (rsp->accum_bip8_error_count != 0);
                    }
                    utils::rtos::delay(5);  // DSP_DELAY
                }
            }
        }

    } else /*DENEB DSP*/{ 
    }
    sys_msa.val_97dd.bit.pcs_bip |= alm_pcs_bip;
    
}

void DDM::GetFawErrorStatistics(){
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetFawErrorStatistics_rsp_t buf;
        canopus::IPHI_GetFawErrorStatistics_rsp_t *rsp;
        rsp = dsp_canopus.GetFawErrorStatistics((canopus::IPHI_GetFawErrorStatistics_rsp_t *)&buf);
        if (rsp != NULL) {
            sys_msa.internal_write_uint64(0x9940, rsp->accum_fas_bit_count, pdBIG_ENDIAN); // 0x9940-0x9943
            sys_msa.internal_write_uint64(0x9944, rsp->accum_fas_error_count, pdBIG_ENDIAN); // 0x9944-0x9947
        }
        utils::rtos::delay(10); // DSP_DELAY
    } else /*DENEB DSP*/{ 
    }
    
}

void DDM::GetEthernetCounters(){
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetEthernetCounters_rsp_t *rsp;
        canopus::IPHI_GetEthernetCounters_rsp_t buf;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++){
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) {
                if(0 != eth_cnts_frm_dir[framer_idx][direct_idx]) {
                    rsp = dsp_canopus.GetEthernetCounters(C_Idx2Frm[framer_idx], C_Idx2Dir[direct_idx], &buf);
                    if (rsp != NULL) {
                        #if HAS_ODCC
                        memcpy(&sys_odcc.EthernetCounter_buf[framer_idx][direct_idx], &buf, sizeof(buf));
                        #endif
                        sys_msa.internal_write_uint64(0x9948 + direct_idx * 68 + framer_idx*68*2, rsp->ether_stats_undersize_pkts, pdBIG_ENDIAN);          // 0x9948 -0x994B
                        sys_msa.internal_write_uint64(0x994C + direct_idx * 68 + framer_idx*68*2, rsp->ether_stats_pkts_64_octets, pdBIG_ENDIAN);          // 0x994C -0x994F
                        sys_msa.internal_write_uint64(0x9950 + direct_idx * 68 + framer_idx*68*2, rsp->ether_stats_pkts_65_to_127_octets, pdBIG_ENDIAN);   // 0x9950 -0x9954
                        sys_msa.internal_write_uint64(0x9954 + direct_idx * 68 + framer_idx*68*2, rsp->ether_stats_pkts_128_to_255_octets, pdBIG_ENDIAN);  // 0x9954 -0x9957
                        sys_msa.internal_write_uint64(0x9958 + direct_idx * 68 + framer_idx*68*2, rsp->ether_stats_pkts_256_to_511_octets, pdBIG_ENDIAN);  // 0x9958 -0x995B
                        sys_msa.internal_write_uint64(0x995C + direct_idx * 68 + framer_idx*68*2, rsp->ether_stats_pkts_512_to_1023_octets, pdBIG_ENDIAN); // 0x995C -0x995F
                        sys_msa.internal_write_uint64(0x9960 + direct_idx * 68 + framer_idx*68*2, rsp->ether_stats_pkts_1024_to_1518_octets, pdBIG_ENDIAN);// 0x9960 -0x9964
                        sys_msa.internal_write_uint64(0x9964 + direct_idx * 68 + framer_idx*68*2, rsp->ether_stats_pkts_1519_to_max_octets, pdBIG_ENDIAN); // 0x9964 -0x9967
                        sys_msa.internal_write_uint64(0x9968 + direct_idx * 68 + framer_idx*68*2, rsp->ether_stats_oversize_pkts, pdBIG_ENDIAN);           // 0x9968 -0x996B
                        sys_msa.internal_write_uint64(0x996C + direct_idx * 68 + framer_idx*68*2, rsp->ether_stats_pkts, pdBIG_ENDIAN);                    // 0x996C -0x996F
                        sys_msa.internal_write_uint64(0x9970 + direct_idx * 68 + framer_idx*68*2, rsp->ether_stats_octets, pdBIG_ENDIAN);                  // 0x9970 -0x9974
                        sys_msa.internal_write_uint64(0x9974 + direct_idx * 68 + framer_idx*68*2, rsp->ether_stats_broadcast_pkts, pdBIG_ENDIAN);          // 0x9974 -0x9977
                        sys_msa.internal_write_uint64(0x9978 + direct_idx * 68 + framer_idx*68*2, rsp->ether_stats_multicast_pkts, pdBIG_ENDIAN);          // 0x9978 -0x997B
                        sys_msa.internal_write_uint64(0x997C + direct_idx * 68 + framer_idx*68*2, rsp->ether_stats_jabbers, pdBIG_ENDIAN);                 // 0x997C -0x997F
                        sys_msa.internal_write_uint64(0x9980 + direct_idx * 68 + framer_idx*68*2, rsp->ether_stats_fragments, pdBIG_ENDIAN);               // 0x9980 -0x9984
                        sys_msa.internal_write_uint64(0x9984 + direct_idx * 68 + framer_idx*68*2, rsp->ether_stats_crcalignerrors, pdBIG_ENDIAN);          // 0x9984 -0x9987
                        sys_msa.internal_write_uint64(0x9988 + direct_idx * 68 + framer_idx*68*2, rsp->ether_stats_packet_trap, pdBIG_ENDIAN);             // 0x9988 -0x998B
                        utils::rtos::delay(5); //HAS_DSP_DELAY
                    }
                }
            }
        }
    } else /*DENEB DSP*/{ 
    }
    
}

void DDM::GetOtnOhpPmCounters(){
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }

    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetOtnOhpPmCounters_rsp_t *rsp;
        canopus::IPHI_GetOtnOhpPmCounters_rsp_t buf;
        uint32_t host_sm_bip8_count = 0, host_sm_bei_count = 0;
        uint32_t network_sm_bip8_count = 0, network_sm_bei_count = 0;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++){
            for(int map_idx =0; map_idx < 4; map_idx ++) {
                if(0 != otn_ohp_pm_cnt_frm_map[framer_idx][map_idx]) { 
                    rsp = dsp_canopus.GetOtnOhpPmCounters(C_Idx2Frm[framer_idx], C_Idx2Map[map_idx], CANOPUS_IPHI_OH_LAYER_LEVEL_FRAMER_OH_SM, &buf); //lay_level:OH_SM
                    if (rsp != NULL) {
                        sys_msa.internal_write_uint64(0x9EB4 + framer_idx*9 + map_idx*9*5, rsp->near_ebc_count, pdBIG_ENDIAN);          
                        sys_msa.internal_write_uint64(0x9EB8 + framer_idx*9 + map_idx*9*5, rsp->far_ebc_count, pdBIG_ENDIAN);          
                        sys_msa.internal_write_bit(0x9EBC + framer_idx*9 + map_idx*9*5, 1, rsp->near_ds ? 1 : 0);
                        sys_msa.internal_write_bit(0x9EBC + framer_idx*9 + map_idx*9*5, 0, rsp->far_ds ? 1 : 0);
                        if(0==map_idx) {    //host-map, SM-Layer
                            #if HAS_ODCC
                            memcpy(&sys_odcc.OtnOhpPmCounter_buf[framer_idx][0][1], &buf, sizeof(buf));
                            #endif
                            host_sm_bip8_count += (uint32_t)rsp->near_ebc_count;
                            host_sm_bei_count += (uint32_t)rsp->far_ebc_count;
                        }
                        
                        if(map_idx ==3) { //line-map, SM-Layer
                            #if HAS_ODCC
                            memcpy(&sys_odcc.OtnOhpPmCounter_buf[framer_idx][1][1], &buf, sizeof(buf));
                            #endif
                            network_sm_bip8_count += (uint32_t)rsp->near_ebc_count;
                            network_sm_bei_count += (uint32_t)rsp->far_ebc_count; 
                        }
                        
                    }
                    utils::rtos::delay(5);  // DSP_DELAY
                    
                    rsp = dsp_canopus.GetOtnOhpPmCounters(app::ddm::C_Idx2Frm[framer_idx], app::ddm::C_Idx2Map[map_idx], CANOPUS_IPHI_OH_LAYER_LEVEL_FRAMER_OH_PM, &buf); //map-level:host, lay_level:OH_PM
                    if(rsp != NULL) {
                        sys_msa.internal_write_uint64(0x9E00 + framer_idx*9 + map_idx*9*5, rsp->near_ebc_count, pdBIG_ENDIAN);          
                        sys_msa.internal_write_uint64(0x9E04 + framer_idx*9 + map_idx*9*5, rsp->far_ebc_count, pdBIG_ENDIAN);          
                        sys_msa.internal_write_bit(0x9E08 + framer_idx*9 + map_idx*9*5, 1, rsp->near_ds ? 1 : 0);
                        sys_msa.internal_write_bit(0x9E08 + framer_idx*9 + map_idx*9*5, 0, rsp->far_ds ? 1 : 0);
                        if(map_idx ==0) { //host-map, PM-Layer
                            #if HAS_ODCC
                            memcpy(&sys_odcc.OtnOhpPmCounter_buf[framer_idx][0][0], &buf, sizeof(buf));
                            #endif
                        }
                        if(map_idx ==3) { //line-map, PM-Layer
                            #if HAS_ODCC
                            memcpy(&sys_odcc.OtnOhpPmCounter_buf[framer_idx][1][0], &buf, sizeof(buf));
                            #endif
                        }          
                    }
                    utils::rtos::delay(5);  // DSP_DELAY
                    
                }  
            }
        }
        app::msa::MSA::internal_write_uint32(0xB740, host_sm_bip8_count, pdBIG_ENDIAN); // 0xb740,0xb741
        app::msa::MSA::internal_write_uint32(0xB742, host_sm_bei_count, pdBIG_ENDIAN); // 0xb742,0xb743
        app::msa::MSA::internal_write_uint32(0xB5C5, network_sm_bip8_count, pdBIG_ENDIAN); // 0xb5c5,0xb5c6
        app::msa::MSA::internal_write_uint32(0xB5C7, network_sm_bei_count, pdBIG_ENDIAN); // 0xb5c7,0xb5c8
        sys_msa.val_97e0.bit.sm_bip |= (network_sm_bip8_count != 0);
    } else /*DENEB DSP*/{ 
    }

}

void DDM::GetPrbsSyncStatus() {
    if(is_ZR_Mode() || !ec::dsp::dsp_is_ready()) { //unsupported in ZR MODE
        return;
    }
    uint32_t otuclient_host_egress_PRBS_sync_addr[] = {0x84801284, 0x85001284, 0x85801284, 0x86001284}; //A/B/C/D
    uint32_t otuclient_network_ingress_PRBS_sync_addr[] = {0x84805058, 0x85005058, 0x85805058, 0x86005058};//A/B/C/D
    uint32_t otuserver_network_ingress_PRBS_sync_addr[] = {0x848030c4, 0x850030c4, 0x858030c4, 0x860030c4, 0x98000cc0};//A/B/C/D/X00GE
    ec::dsp::canopus::IPHI_ReadRegister_rsp_t *rsp, buf;
    for (uint8_t framer = 0; framer<4; framer ++) {
        rsp = dsp_canopus.ReadRegister(otuclient_host_egress_PRBS_sync_addr[framer], &buf);
        if(rsp){
            sys_msa.internal_write_bit(0x90A6, framer, rsp->value &0b1);
        } else {
            sys_msa.internal_write_bit(0x90A6, framer, 0);
        }
        utils::rtos::delay(5);  // DSP_DELAY
        rsp = dsp_canopus.ReadRegister(otuclient_network_ingress_PRBS_sync_addr[framer], &buf);
        if(rsp){
            sys_msa.internal_write_bit(0x90A6, framer+8, rsp->value &0b1);
        } else {
            sys_msa.internal_write_bit(0x90A6, framer+8, 0);
        }
        utils::rtos::delay(5);  // DSP_DELAY

        rsp = dsp_canopus.ReadRegister(otuserver_network_ingress_PRBS_sync_addr[framer], &buf);
        if(rsp){
            sys_msa.internal_write_bit(0x90EA, framer+8, rsp->value &0b1);
        } else {
            sys_msa.internal_write_bit(0x90EA, framer+8, 0);
        }
        utils::rtos::delay(5);  // DSP_DELAY
    }
    rsp = dsp_canopus.ReadRegister(otuserver_network_ingress_PRBS_sync_addr[4], &buf);
    if(rsp){
        sys_msa.internal_write_bit(0x90EA, 12, rsp->value &0b1);
    } else {
        sys_msa.internal_write_bit(0x90EA, 12, 0);
    }    
}

    /*Test Function*/
app::msa::PM_PRBS total_network_rx_prbs;

void DDM::network_rx_prbs_clear(void) {
    memset((void*)&total_network_rx_prbs, 0, sizeof(total_network_rx_prbs));
    sys_msa.internal_write(0xB038, 0);
    sys_msa.internal_write(0xB310, 0);
    sys_msa.internal_write_uint64(0xB5D0, 0, pdBIG_ENDIAN);
    sys_msa.internal_write_uint64(0xB5D4, 0, pdBIG_ENDIAN);    
}
#if SEPARATE_PRBS_PCS
void DDM::GetOtuTestPatternCheckerStatistics() {
    if (!ec::dsp::dsp_is_ready() || sys_ddm.is_ZR_Mode()) {
        return;
    }
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetOtuTestPatternCheckerStatistics_rsp_t buf;
        canopus::IPHI_GetOtuTestPatternCheckerStatistics_rsp_t *rsp;
        uint64_t accum_prbs_bit_count = 0;
        uint64_t accum_prbs_error_count = 0;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++){
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) {
                rsp = dsp_canopus.GetOtuTestPatternCheckerStatistics(C_Idx2Frm[framer_idx], C_Idx2Dir[direct_idx], &buf);
                if (rsp != NULL) {
                    #if HAS_ODCC
                    if(0 != otu_server_tpcheck_stat_frm_dir_odcc[framer_idx][direct_idx]) {
                    // if(4 == framer_idx && 0==direct_idx) {//x00ge, ingress
                        memcpy(&sys_odcc.OtuTestPattern_buf, &buf, sizeof(buf));
                    }
                    #endif
                    sys_msa.internal_write_uint64(0x9630 + direct_idx*8 +framer_idx*8*2, rsp->accum_prbs_bit_count, pdBIG_ENDIAN);     //0x9630-0x9633  
                    sys_msa.internal_write_uint64(0x9634 + direct_idx*8 +framer_idx*8*2, rsp->accum_prbs_error_count, pdBIG_ENDIAN);   //0x9634-0x9637
                    if(direct_idx == 0) {//Ingress
                        total_network_rx_prbs.accum_prbs_bit_count += rsp->accum_prbs_bit_count;
                        accum_prbs_bit_count += rsp->accum_prbs_bit_count;
                        accum_prbs_error_count += rsp->accum_prbs_error_count;
                    } 
                }
                utils::rtos::delay(10); // DSP_DELAY
            }
        }
        sys_msa.internal_write(0xB038, sys_msa.convert_to_AH_HOC_type(total_network_rx_prbs.accum_prbs_bit_count));
        sys_msa.internal_write(0xB310, sys_msa.convert_to_AH_HOC_type(total_network_rx_prbs.accum_prbs_error_count));
        sys_msa.internal_write_uint64(0xB5D0, accum_prbs_bit_count, pdBIG_ENDIAN); // 0xB5D0, 0xB5D1, 0x90D2, 0x90D3
        sys_msa.internal_write_uint64(0xB5D4, accum_prbs_error_count, pdBIG_ENDIAN); // 0xB5D4, 0xB5D5, 0xB5D6, 0xB5D7
    } else /*DENEB DSP*/{ 
    }
}
void DDM::GetPcsTestPatternCheckerStatistics() {
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetPcsTestPatternCheckerStatistics_rsp_t buf;
        canopus::IPHI_GetPcsTestPatternCheckerStatistics_rsp_t *rsp; 
        for(int framer_idx =0; framer_idx < 5; framer_idx ++) {
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) {
                rsp = dsp_canopus.GetPcsTestPatternCheckerStatistics(C_Idx2Frm[framer_idx], C_Idx2Dir[direct_idx], &buf);
                if (rsp != NULL) {
                    #if HAS_ODCC
                    if (0 != pcs_tpcheck_stat_frm_dir_odcc[framer_idx][direct_idx]) {
                        memcpy(&sys_odcc.PcsTestPattern_buf[framer_idx][direct_idx], &buf, sizeof(buf));
                    }
                    #endif
                    sys_msa.internal_write_uint64(0x969B + direct_idx*8 +framer_idx*8*2, rsp->accum_bit_count, pdBIG_ENDIAN);     //0x969B-0x969E 
                    sys_msa.internal_write_uint64(0x969F + direct_idx*8 +framer_idx*8*2, rsp->accum_error_count, pdBIG_ENDIAN);   //0x969F-0x96A2 
                }
                utils::rtos::delay(10); // DSP_DELAY
            }
        }
    } else /*DENEB DSP*/{ 
    }    
}
#else
void DDM::GetOtuTestPatternCheckerStatistics() {
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetOtuTestPatternCheckerStatistics_rsp_t buf;
        canopus::IPHI_GetOtuTestPatternCheckerStatistics_rsp_t *rsp;
        uint64_t accum_prbs_bit_count = 0;
        uint64_t accum_prbs_error_count = 0;
        for(int framer_idx =0; framer_idx < 5; framer_idx ++){
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) {
                if(0 != otu_tpcheck_stat_frm_dir[framer_idx][direct_idx] || 0 != otu_server_tpcheck_stat_frm_dir_odcc[framer_idx][direct_idx]) {
                    rsp = dsp_canopus.GetOtuTestPatternCheckerStatistics(C_Idx2Frm[framer_idx], C_Idx2Dir[direct_idx], &buf);
                    if (rsp != NULL) {
                        #if HAS_ODCC
                        if(0 != otu_server_tpcheck_stat_frm_dir_odcc[framer_idx][direct_idx]) {
                            memcpy(&sys_odcc.OtuTestPattern_buf, &buf, sizeof(buf));
                        }
                        #endif
                        if(0 != otu_tpcheck_stat_frm_dir[framer_idx][direct_idx] ) {
                            if(sys_ddm.prbs_pcs_enable == TESTPATTERN_PRBS_ENABLE) {
                                sys_msa.internal_write_uint64(0x9630 + direct_idx*8 +framer_idx*8*2, rsp->accum_prbs_bit_count, pdBIG_ENDIAN);     //0x9630-0x9633  
                                sys_msa.internal_write_uint64(0x9634 + direct_idx*8 +framer_idx*8*2, rsp->accum_prbs_error_count, pdBIG_ENDIAN);   //0x9634-0x9637
                            }
                        }
                        if(direct_idx == 0) {//Ingress
                            total_network_rx_prbs.accum_prbs_bit_count += rsp->accum_prbs_bit_count;
                            accum_prbs_bit_count += rsp->accum_prbs_bit_count;
                            accum_prbs_error_count += rsp->accum_prbs_error_count;
                        } 
                        
                    }
                    utils::rtos::delay(10); // DSP_DELAY
                }
            }
        }
        sys_msa.internal_write(0xB038, sys_msa.convert_to_AH_HOC_type(total_network_rx_prbs.accum_prbs_bit_count));
        sys_msa.internal_write(0xB310, sys_msa.convert_to_AH_HOC_type(total_network_rx_prbs.accum_prbs_error_count));
        sys_msa.internal_write_uint64(0xB5D0, accum_prbs_bit_count, pdBIG_ENDIAN); // 0xB5D0, 0xB5D1, 0x90D2, 0x90D3
        sys_msa.internal_write_uint64(0xB5D4, accum_prbs_error_count, pdBIG_ENDIAN); // 0xB5D4, 0xB5D5, 0xB5D6, 0xB5D7
    } else /*DENEB DSP*/{ 
    }
}

void DDM::GetPcsTestPatternCheckerStatistics() {
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetPcsTestPatternCheckerStatistics_rsp_t buf;
        canopus::IPHI_GetPcsTestPatternCheckerStatistics_rsp_t *rsp; 
        for(int framer_idx =0; framer_idx < 5; framer_idx ++){
            for(int direct_idx =0; direct_idx < 2; direct_idx ++) {
                if(0 != pcs_tpcheck_stat_frm_dir[framer_idx][direct_idx] || 0 != pcs_tpcheck_stat_frm_dir_odcc[framer_idx][direct_idx]) {
                    rsp = dsp_canopus.GetPcsTestPatternCheckerStatistics(C_Idx2Frm[framer_idx], C_Idx2Dir[direct_idx], &buf);

                    if (rsp != NULL) {
                        #if HAS_ODCC
                        if (0 != pcs_tpcheck_stat_frm_dir_odcc[framer_idx][direct_idx]) {
                            memcpy(&sys_odcc.PcsTestPattern_buf[framer_idx][direct_idx], &buf, sizeof(buf));
                        }
                        #endif
                        if(sys_ddm.prbs_pcs_enable == TESTPATTERN_PCS_ENABLE && 0 != pcs_tpcheck_stat_frm_dir[framer_idx][direct_idx]) {
                            sys_msa.internal_write_uint64(0x9630 + direct_idx*8 +framer_idx*8*2, rsp->accum_bit_count, pdBIG_ENDIAN);     //0x9630-0x9633 
                            sys_msa.internal_write_uint64(0x9634 + direct_idx*8 +framer_idx*8*2, rsp->accum_error_count, pdBIG_ENDIAN);   //0x9634-0x9637 
                        }
                    }
                    utils::rtos::delay(10); // DSP_DELAY
                }
            }
        }
    } else /*DENEB DSP*/{ 
    }    
}
#endif

void DDM::GetCoreCfecTestPatternCheckerStatistics() {
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetCoreCfecTestPatternCheckerStatistics_rsp_t buf;
        canopus::IPHI_GetCoreCfecTestPatternCheckerStatistics_rsp_t *rsp; 

        rsp = dsp_canopus.GetCoreCfecTestPatternCheckerStatistics(&buf);
        if (rsp != NULL) {
            sys_msa.internal_write_uint64(0x9680, rsp->accum_bit_count, pdBIG_ENDIAN);     //0x9680-0x9683 
            sys_msa.internal_write_uint64(0x9684, rsp->accum_error_count, pdBIG_ENDIAN);   //0x9684-0x9687 
        }
        utils::rtos::delay(10); // DSP_DELAY
    } else /*DENEB DSP*/{ 
    }    
}

void DDM::GetCoreOfecTestPatternCheckerStatistics() {
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if(is_canopus()) /*CANOPUS DSP*/{
        return;
    } else /*DENEB DSP*/{ 
        deneb::IPHI_GetCoreOfecTestPatternCheckerStatistics_rsp_t buf;
        deneb::IPHI_GetCoreOfecTestPatternCheckerStatistics_rsp_t *rsp; 

        rsp = dsp_deneb.GetCoreOfecTestPatternCheckerStatistics(&buf);
        if (rsp != NULL) {
            sys_msa.internal_write_uint64(0x9680, rsp->accum_bit_count, pdBIG_ENDIAN);     //0x9680-0x9683  
            sys_msa.internal_write_uint64(0x9684, rsp->accum_error_count, pdBIG_ENDIAN);   //0x9684-0x9687 
        }
        utils::rtos::delay(10); // DSP_DELAY        
    }    
}
//host_unframe_tx_prbs
app::msa::PM_PRBS host_unframe_pm_prbs[8];
void DDM::host_unframe_tx_prbs_clear(void) {
    memset((void*)host_unframe_pm_prbs, 0, sizeof(host_unframe_pm_prbs));
    for (auto lane = 0; lane < 8; lane++) {
        sys_msa.internal_write(0xB630 + lane, 0);
    }
    sys_msa.internal_write(0xB039, 0);
}
//The API must be issued no earlier than 100ms after the trigger event has occurred
void DDM::GetHostUnframedTestPatternCheckerStatistics() {
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetHostUnframedTestPatternCheckerStatistics_rsp_t buf;
        canopus::IPHI_GetHostUnframedTestPatternCheckerStatistics_rsp_t *rsp;
        uint64_t total = 0; 
        for(int lane_idx =0; lane_idx < 8; lane_idx ++){ //dsp lane
            uint8_t conn_lane = sys_ddm.host_egress_dsp2con[lane_idx];
            rsp = dsp_canopus.GetHostUnframedTestPatternCheckerStatistics(lane_idx, &buf);
            if (rsp != NULL) {
                host_unframe_pm_prbs[conn_lane].accum_prbs_bit_count += rsp->bit_count;
                host_unframe_pm_prbs[conn_lane].accum_prbs_error_count += rsp->error_count;
                total += host_unframe_pm_prbs[conn_lane].accum_prbs_bit_count;
                sys_msa.internal_write(0xB630 + conn_lane, sys_msa.convert_to_AH_HOC_type(host_unframe_pm_prbs[conn_lane].accum_prbs_error_count));
                if(conn_lane == sys_ddm.host_ufrm_tpcheck_stat_hostlane_sel) {
                    sys_msa.internal_write_uint64(0x9688, rsp->bit_count, pdBIG_ENDIAN);     //0x9688-0x968B 
                    sys_msa.internal_write_uint32(0x968C, rsp->error_count, pdBIG_ENDIAN);   //0x968C-0x968D 
                    sys_msa.internal_write_bits(0x968E, 0xff << 8, rsp->sync_status << 8);
                    sys_msa.internal_write_bits(0x968E, 0xff << 0, rsp->saturated << 0);
                }
            }
            utils::rtos::delay(10); // DSP_DELAY
        }
        sys_msa.internal_write(0xB039, sys_msa.convert_to_AH_HOC_type(total));
    } else /*DENEB DSP*/{ 
    }    
}

void DDM::GetHostEgressLaneStatus() {
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    bool loss_signal = false;
    bool cdr_unlocked = false;
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetHostEgressLaneStatus_rsp_t buf;
        canopus::IPHI_GetHostEgressLaneStatus_rsp_t *rsp; 
        for(int lane_idx =0; lane_idx < 8; lane_idx ++){   //dsp lane     
            rsp = dsp_canopus.GetHostEgressLaneStatus(lane_idx, &buf);
            if (rsp != NULL) {
                if(0 != host_egress_lane_stat_hostlane[lane_idx]) { //only one lane selected
                    sys_msa.internal_write_bits(0x968F, 0xff << 8, rsp->has_signal << 8);
                    sys_msa.internal_write_bits(0x968F, 0xff << 0, rsp->is_clk_locked << 0);
                }
                loss_signal |= (rsp->has_signal == 0);
                cdr_unlocked |= (rsp->is_clk_locked == 0);
            }
            utils::rtos::delay(10); // DSP_DELAY
        }
    } else /*DENEB DSP*/{ 
    }
    sys_msa.val_97e0.bit.los |= loss_signal;
    sys_msa.internal_write_bitx_latch(0x97DC, 1, 0, loss_signal<<1 | cdr_unlocked);
}

void DDM::GetHostRxStatus() {
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetHostRxStatus_rsp_t buf;
        canopus::IPHI_GetHostRxStatus_rsp_t *rsp; 
        for(int lane_idx =0; lane_idx < 8; lane_idx ++){ //dsp lane
            if(0 != host_rx_stat_hostlane[lane_idx]) { //only one lane selected
                rsp = dsp_canopus.GetHostRxStatus(lane_idx, &buf);
                if (rsp != NULL) {
                    sys_msa.internal_write(0x9690, rsp->cstune);
                    sys_msa.internal_write(0x9691, rsp->rstune);
                    sys_msa.internal_write(0x9692, rsp->vga_gain1);
                    sys_msa.internal_write(0x9693, rsp->vga_gain2);
                    sys_msa.internal_write(0x9694, rsp->term_att);
                }
                utils::rtos::delay(10); // DSP_DELAY
            }
        }
    } else /*DENEB DSP*/{ 
    }    
}

void DDM::GetHostPulseResponse() {
    if (!ec::dsp::dsp_is_ready()) {
        return;
    }
    if(is_canopus()) /*CANOPUS DSP*/{
        canopus::IPHI_GetHostPulseResponse_rsp_t buf;
        canopus::IPHI_GetHostPulseResponse_rsp_t *rsp; 
        for(int lane_idx =0; lane_idx < 8; lane_idx ++){ //dsp lane
            if(0 != host_pulse_resp_hostlane[lane_idx]) { //only one lane selected
                rsp = dsp_canopus.GetHostPulseResponse(lane_idx, &buf);
                if (rsp != NULL) {
                    sys_msa.internal_write_uint32(0x9695, rsp->rsp_val[2], pdBIG_ENDIAN); // PRE1  0x9695-0x9696
                    sys_msa.internal_write_uint32(0x9697, rsp->rsp_val[4], pdBIG_ENDIAN); // POST1 0x9697-0x9698
                }
                utils::rtos::delay(10); // DSP_DELAY
            }
        }
    } else /*DENEB DSP*/{ 
    }    
}


void DDM::getAllAlarms() {

    sys_ddm.GetOtnOhpAlarms();
    sys_ddm.GetOtnAlarms();
    sys_ddm.GetOtnGmpAlarms();
    if (!app::msa::MSA::DISABLE_ETHERNET_ALARMS()) {
        sys_ddm.GetEthernetAlarms();
    }
    sys_ddm.GetFlexOAlarms();
    sys_ddm.GetFlexEAlarms();

    #if HAS_ODCC
    sys_odcc.getAllAlarms();
    #endif
    sys_ddm.GetHostEgressLaneStatus(); //used for check host SerDes ALARM

}

void DDM::PerformanceMonitor() {
    sys_ddm.GetErrorCorrectionStatistics();
    sys_ddm.GetPcsErrorStatistics();
    sys_ddm.GetFawErrorStatistics();
    sys_ddm.GetOtnOhpPmCounters();  

    sys_ddm.GetLineOpticalChannelMonitorsAll();

    #if HAS_ODCC
    // sys_odcc.GetEthernetCounters();              // merged to sys_ddm.GetEthernetCounters()
    // sys_odcc.GetPcsErrorStatistics();            // merged to  sys_ddm.GetPcsErrorStatistics()
    // sys_odcc.GetErrorCorrectionStatistics();     // merged to  sys_ddm.GetErrorCorrectionStatistics();
    // sys_odcc.GetOtnOhpPmCounters();                 // merged to sys_ddm.GetOtnOhpPmCounters()
    // sys_odcc.ReadEthernetPacketTrap();       // move out of PM
    #endif 

    #if HAS_ODCC
    //Ethernet Control
    if(sys_msa.internal_read_bit(0x9459,8)) /*Auto Update Enable*/ {
        sys_ddm.GetEthernetCounters();
    } else /*Manual Update Enable*/ {
        if(sys_msa.internal_read_bit(0x9459,0)) {   //Synchronization Control 
        // while (sys_msa.internal_read_bit(0x9459,0)) {
            sys_ddm.GetEthernetCounters();
            sys_msa.internal_write_bit(0x9459, 0, 0); //clear control-bit
        }
    }
    #else 
        sys_ddm.GetEthernetCounters();
    #endif

    // sys_ddm.GetPrbsSyncStatus(); //move to polling

}

void DDM::TestPatternStat() {
    // if(sys_ddm.prbs_pcs_enable == TESTPATTERN_PRBS_ENABLE) {
    //     sys_ddm.GetOtuTestPatternCheckerStatistics(); // PRBS - network
    // } else if(sys_ddm.prbs_pcs_enable == TESTPATTERN_PCS_ENABLE) {
    //     sys_ddm.GetPcsTestPatternCheckerStatistics(); //PCS
    // }
    sys_ddm.GetOtuTestPatternCheckerStatistics(); // PRBS - network
    sys_ddm.GetPcsTestPatternCheckerStatistics(); //PCS
    // #if HAS_ODCC
    // sys_odcc.GetPcsTestPatternCheckerStatistics();  // merged to  sys_ddm.GetPcsTestPatternCheckerStatistics()
    // sys_odcc.GetOtuTestPatternCheckerStatistics();  // merged to  sys_ddm.GetOtuTestPatternCheckerStatistics()
    // #endif // HAS_ODCC

    if(sys_ddm.core_cfec_enable){
        sys_ddm.GetCoreCfecTestPatternCheckerStatistics();
    }
    if (sys_ddm.core_ofec_enable || sys_ddm.line_ofec_enable) {
        sys_ddm.GetCoreOfecTestPatternCheckerStatistics();
    }
    if(sys_ddm.host_ufrm_enable) {
        sys_ddm.GetHostUnframedTestPatternCheckerStatistics();
    }    
}

void DDM::clear_ErrorCorrection_buf() {
    memset(pm_count, 0, sizeof(pm_count));
    accum_uncorrect_ingress_allframer_accum = 0;
    accum_uncorrect_egress_allframer_accum = 0;
    sys_msa.clear_ErrorCorrection_regs();
}

void DDM::clear_TestPattern_buf() {
    sys_msa.clear_all_9600_test_buffer();
    sys_ddm.network_rx_prbs_clear();
    sys_ddm.host_unframe_tx_prbs_clear();
}

void DDM::clear_all_pm_regs() {

    clear_TestPattern_buf();
    clear_ErrorCorrection_buf();

}

} // namespace ddm
} // namespace app
