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
 * @brief ddm
 *
 */
#pragma once
#include "app_vio.h"
#include "bd_s25fl064.h"
#include "ec_dsp.h"
#include "ec_dsp_canopus.h"
#include "ec_dsp_deneb.h"
#include <stdint.h>

namespace app {
namespace ddm {

// #define MAX_DDM_EQ_NUM    12

typedef struct __attribute__((__packed__)) { 
    int16_t siop_re;
    double mse_xparam[5];
} DDM_OSNR_CALIB;


typedef struct __attribute__((__packed__)) {
    uint32_t frequency; // x1
    float y;            // x1
    float x;            // x1
} DDM_EQ_BALANCE;


typedef struct __attribute__((__packed__)) {
    uint32_t crc32_common;
    uint32_t cfg_version;
    uint16_t dsp_mode;
    uint16_t dsp_type;
    uint16_t dsp_version_id;
    //TX MPD linefit coeffs
    double txK;
    double txB;
    //RX MPD linefit coeffs
    double rxK;
    double rxB;
    //TxRx Power Power Temp Compesation
    float tx_pwr_c_casetemp[3];
    uint16_t tx_pwr_c_en;
    float tx_pwr_c_realpower[3];
    uint16_t rx_pwr_c_en;
    float rx_pwr_c_ddmpower[3];
    //VCC linefit coeffs
    double vccK;
    double vccB;
    //Tx VOA Att sweep
    float txVoa_vmin;
    float txVoa_v[5];
    float txVoa_vmax;
    float txVoa_amin;
    float txVoa_a[5];
    float txVoa_amax;
    double vb_k; //vb_x_k,vb_y_k
    double vb_b; //vb_x_b,vb_y_b
    //Temperature protect
    uint16_t temp_protect_en;
    int16_t max_dsp_junction_temp;
    int16_t max_laser_case_temp;
    int16_t max_module_case_temp;
    //SetHostIngressFilterCoefficients_NRZ
    uint16_t nrz_low_eye;
    uint16_t nrz_high_eye;
    int16_t nrz_host_ingress_filter_coefficients[8][3];
    //SetHostIngressFilterCoefficients_PAM4
    uint16_t pam4_low_eye;
    uint16_t pam4_high_eye;
    int16_t pam4_host_ingress_filter_coefficients[8][3];
    //EQ compensation
    int16_t num_of_EQ_freq;
    DDM_EQ_BALANCE eq_balance[12];
}DDM_COMMON_V1;


typedef struct __attribute__((__packed__)) {
    uint32_t crc32_other;
    //SetHostBallMap
    uint16_t hrx_mapping[4];
    uint16_t htx_mapping[4];
    //SetTransceiverMode
    uint16_t path;
    uint16_t line_fec;
    uint16_t pilot_symbol_separation;
    uint16_t line_shaping;
    uint16_t line_modulation;
    uint32_t bcd_mode;
    uint16_t ltx_osr;
    uint16_t lrx_osr;
    uint32_t reference_clock;
    uint16_t signal_type[4];
    uint16_t line_mapping[4];
    uint16_t host_modulation;
    //SetHostEgressLanePolarity
    uint16_t host_engress_lane_polarity;
    //SetHostIngressLanePolarity
    uint16_t host_ingress_lane_polarity;
    //Rx los threshold
    uint16_t rxLosSrc;
    float rxLosAssert;   // dbm
    float rxLosDeassert; // dbm
    //case temp
    double temp_K;
    double temp_B;
    //SetLineEgressHighSrPulseShaping
    uint16_t roll_off_factor;
    uint16_t pulse_shaping_filter;
    //SetLineEgressHighSrLaneAmplitude, SetLineEgressLowSrLaneAttenuation
    uint32_t lane_amp_atte;
    //SetLineEgressHighSrLaneSkew, SetLineEgressLowSrLaneSkew
    int16_t lane_skew[4];
    //SetLineEgressHighSrPreEmphasis, SetLineEgressLowSrFilterCoefficients
    int16_t high_low_sr_pre_emphasis_coeffs[7];
    //SetLineIngressSkew
    int16_t polarization_h_skew;
    int16_t polarization_v_skew;
    //SetLineIngressAgcConfig
    uint16_t signal_reference;
    //CDM Driver
    uint16_t Gain[4];
    uint16_t PeakingDetector[4];      // PeakingDetector peak-detector
    uint16_t PeakControl;               // DriverPkctl vpeak
    float VDR_bias_vol;
    int16_t tecTargetTemp;
    uint16_t vga;
    float TxPowerTargetDefault;
    float default_ph_xi_dac;
    float default_ph_xq_dac;
    float default_ph_xp_dac;
    float default_ph_yi_dac;
    float default_ph_yq_dac;
    float default_ph_yp_dac;
    float tia_oa_xi;
    float tia_oa_xq;
    float tia_oa_yi;
    float tia_oa_yq;
    float tia_peaking_xi;
    float tia_peaking_xq;
    float tia_peaking_yi;
    float tia_peaking_yq;
    uint16_t avs_ratio;
    //Siop polynomial fit coeff
    double gc_x6Param;
    double gc_x5Param;
    double gc_x4Param; 
    double gc_x3Param;
    double gc_x2Param;
    double gc_x1Param;  
    double gc_x0Param;
    //RX VOA loop
    float rxvoa_att[7];    
    float rxvoa_vol[7];
    float rxvoa_siop_target;
    float siop_high_alarm;
    float siop_high_warning;
    float siop_low_warning;
    float siop_low_alarm;
    //Trace Tone ctrl
    uint16_t trace_tone_enable;
    uint16_t mi_mode_sel;
    uint16_t mi_loop_enable;
    uint16_t mi_target;
    uint16_t mi_target_error;
    double mi_coeff_k_5;
    double mi_coeff_b_5;
    double mi_coeff_k_10;
    double mi_coeff_b_10;
    //OSNR Monitor by MSE
    int16_t num_calib;
    DDM_OSNR_CALIB osnr_calib[4];
    //SOA
    uint16_t soa_default_current;

}DDM_OTHER_V1;


#define IS_INT16 0
#define IS_INT32 1
#define IS_FLOAT32 2
#define IS_DOUBLE 3

#define U16ToU8(val) (uint8_t)(val & 0x00ff)
#define X_INCREASE   0 
#define X_DECREASE   1

class DDM {
  public:
    DDM();

    static constexpr uint32_t DDM_MAGIC_WORD = 0x20200427;
    static constexpr uint32_t DDM_MAGIC_VERSION = 0xdd210418;

    bool cfgTableDownloaded;
    bool cfgNewTableDownloaded;

    DDM_COMMON_V1 ddm_common_inram;
    DDM_OTHER_V1 ddm_other_inram;

    bool rxLosEn;
    float itla_thz;
    uint16_t itla_default_power;        //initialized while itla.initialize()
    float VBx;
    float VBy;
    float EQx;
    float EQy;
    float txPowerTarget; 
    // uint8_t module_hardware_viersion_id;
    // common parameters
    uint32_t magic_word;
    uint32_t magic_version;
    uint32_t crc32_common;
    uint32_t cfg_version;

    uint16_t low_eye;
    uint16_t high_eye;
    int16_t host_ingress_filter_coefficients[8][3];
    float tx_voa_shutdown;
    //other parameters

    uint8_t avs_step = 5; // 5mv, avs_ratio in other_params

    uint8_t dsp_used_framer[4];             //0: not used ,1: used
    uint8_t host_ingress_lane_use_flag[8];
    uint8_t host_egress_lane_use_flag[8];
    float rx_voa_turnon_vol;
    uint8_t los_thres;
    // uint8_t dsp_use_channel_1;
    // uint8_t dsp_use_channel_2;

    float siopCal_delta = 0;
    void initializeAll();
    void initializeCommon();
    void initializeOther(bool overwrite_all, bool overwrite_900b);
    void loadRegisterFromConfig(bool overwrite_all, bool overwrite_900b);

    // uint32_t getOtherStartAddr();
    void load_cfg_nvr_to_mcu_rom();
    void load_cfg_common_to_mcu_ram();
    void load_cfg_other_to_mcu_ram();
    void store_cfg_common_to_exflash();
    void store_cfg_other_to_exflash();

    bool set_host_lane_use_flag();
    bool dsp_is_S02();
    bool is_above_200G();
    bool is_canopus();
    float get_voa_by_target(float x_dbm);

    static float dbm2mw(float dbm);
    static float mw2dbm(float mw);
    static void changeDoubleWordOrder(uint8_t *src, uint16_t len);
    static float getSignFloat(int32_t n, uint8_t width, uint8_t precision);
    
    template <typename T>
    bool cfg_value_is_valid(uint8_t* val_ptr, T min, T max, uint8_t data_type);

    template <typename T>
    bool cfg_val_arr_is_valid(uint8_t* val_ptr, T min, T max, uint8_t data_type, uint8_t arr_len);

    template <typename T, typename U>
    T linear_n(U *x, T *y, U input, uint16_t len, uint16_t max_len, uint8_t direction); //direction:0 array increase, 1:decrease

#if HAS_OSNR_CALIBRATION
    static constexpr uint16_t DDM_OSNR_CALIBRATE_MAX_NUM = 4;
    static constexpr uint16_t DDM_OSNR_CALIB_SAMPLE_COUNT = 5;  //Average times for mseValue
    float get_min_osnr();
    float OSNR_calc();
#endif
    float siopCal();
    float siopCalTotal();

    float getDDMTxPower();
    float getDDMRxPower();
    float getDDMVcc();
    float getDDMCaseTemperature();
    static void getDSPTemperature();
    
    static void getOtnAlarms();
    static void getEthernetAlarms();
    static void get_dsp_ism_status();

    void checkCaseTemperature(float temp);
    void checkLaserTemperature(float temp);

    //eq balance
    static constexpr uint16_t MAX_DDM_EQ_NUM = 12;  //array lengh of eq frequency in config-tab
    void calc_eq_xy(int32_t frequency, float *y, float *x);

  private:
    uint32_t ddm_pow10(uint8_t n);
};

} // namespace ddm
} // namespace app

extern app::ddm::DDM sys_ddm;
extern bool is_hitless;
