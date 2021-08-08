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
#include <stdint.h>

namespace app {
namespace ddm {

typedef struct __attribute__((__packed__)) {
    int32_t param;
    int8_t pow;
} DDM_CALC_SIOP_PARAM;

typedef struct __attribute__((__packed__)) {
    int16_t host_ingress_filter_coefficients[3];
    int16_t low_eye;
    int16_t high_eye;
} DDM_HOST_INGRESS_FILTER_COEFFS;

typedef struct __attribute__((__packed__)) {
    uint8_t roll_off_factor;
    uint8_t pulse_shaping_filter;
} DDM_HighSrPulseShaping;

typedef struct __attribute__((__packed__)) {
    uint8_t enable;
    int8_t coefficients[3]; // 3-tap
} DDM_HighSrPreEmphasis;

typedef struct __attribute__((__packed__)) {
    uint32_t att;
    uint32_t att_vol;
} DDM_SIOP_ATT_ITEM;

typedef struct __attribute__((__packed__)) { // x100
    DDM_SIOP_ATT_ITEM param[7];              // 0:max att, 6:min att
    int32_t SIOP_TARGET;
} DDM_SIOP_ATT;

typedef struct __attribute__((__packed__)) { // x100
    int16_t siop_re;
    uint32_t mse_xparam[5];
} DDM_OSNR_CALIB;

#define FLOAT_100(x) ((float)((x) / 100.0f))
#define FLOAT_1e5(x) (((float)(x)) / 100000.0f)
#define FLOAT_1e8(x) (((float)(x)) / 1e8)
#define FLOAT_1e9(x) (((float)(x)) / 1e9)

#define ddm_common_RAW(var) (app::ddm::ddm_mcu_flash_common_ptr->var)
#define ddm_other_RAW(var) (app::ddm::ddm_mcu_flash_other_ptr->var)

// #define sys_ddm.ddm_ATT_RAW(idx) (app::ddm::ddm_mcu_flash_other_ptr->siop_att.param[idx].att)
// #define ddm_ATT(idx) FLOAT_100((app::ddm::ddm_mcu_flash_other_ptr->siop_att.param[idx].att))
// #define ddm_ATT_VOL(idx) FLOAT_100((app::ddm::ddm_mcu_flash_other_ptr->siop_att.param[idx].att_vol))
// // #define ddm_SIOP_TARGET FLOAT_100(app::ddm::ddm_mcu_flash_other_ptr->siop_att.SIOP_TARGET)
// #define ddm_SIOP_TARGET FLOAT_100((int16_t)sys_msa.read(0x9068))

typedef struct __attribute__((__packed__)) {
    uint32_t frequency; // x1
    uint16_t y;         // x100
    uint16_t x;         // x100
} DDM_EQ_BALANCE;

typedef struct __attribute__((__packed__)) {
    uint32_t crc32_common;
    uint32_t cfg_version;
    int32_t txK;
    int32_t txB;
    int32_t rxK;
    int32_t rxB;
    int32_t vccK;
    int32_t vccB;

    int32_t tempK;
    int32_t tempB;
    uint32_t tempSrc;

    int32_t lpwrTempK;
    int32_t lpwrTempB;

    DDM_CALC_SIOP_PARAM calc_siop_param[7];
    DDM_CALC_SIOP_PARAM calc_siop_param_pi[4];

    uint8_t dsp_mode;
    uint8_t rxLosSrc;
    int32_t rxLosAssert;
    int32_t rxLosDeassert;

    DDM_HOST_INGRESS_FILTER_COEFFS host_ingress_filter_coeffs[8];

    uint8_t dsp_version_id;
    uint8_t temp_protect_enable;
    int16_t max_dsp_junction_temp;
    int16_t max_laser_case_temp;
    int16_t max_module_case_temp;

    uint8_t trace_tone_enable;
    uint8_t mi_control_mode_sel;
    uint8_t mi_control_loop_enable;
    uint8_t mi_target;
    uint8_t mi_target_error;

    DDM_EQ_BALANCE eq_balance[10];
    uint16_t tx_voa_shutdown;

} DDM_MCU_FLASH_COMMON;

typedef struct __attribute__((__packed__)) {
    uint32_t crc32_other;
    uint8_t hrx_mapping[4];
    uint8_t htx_mapping[4];
    uint8_t path;
    uint8_t line_fec;
    uint8_t pilot_symbol_separation;
    uint8_t line_shaping;
    uint8_t line_modulation;
    uint32_t bcd_mode;
    uint8_t ltx_osr;
    uint8_t lrx_osr;
    uint32_t reference_clock;
    uint8_t signal_type[4];
    uint8_t line_mapping[4];
    uint8_t host_modulation;
    DDM_HighSrPulseShaping high_sr_pulse_shaping[4];
    uint16_t amplitude[4];
    int16_t skew[4];
    DDM_HighSrPreEmphasis high_sr_pre_emphasis[4];
    int16_t polarization_h_skew_phase_i;
    int16_t polarization_v_skew_phase_i;
    uint8_t host_ingress_lane_polarity;
    int16_t deleted_host_ingress_filter_coefficients[3];
    uint16_t deleted_low_eye;
    uint16_t deleted_high_eye;
    int16_t tecTargetTempLsb;
    uint16_t vGain[4];
    uint16_t vPeak[4];
    uint16_t deleted_vb_eq[4];
    uint16_t VDr;
    uint16_t oaHiLsb; // uint16_t
    uint16_t oaHqLsb;
    uint16_t oaViLsb;
    uint16_t oaVqLsb;
    uint16_t txPowerTargetDefaultVoa; // tx_voa
    int32_t txPowerTarget;            // 0x47a; desired power in APC
    uint16_t RESERVED_1;              // no use
    int32_t vb_x_k;
    int32_t vb_x_b;
    int32_t vb_y_k;
    int32_t vb_y_b;
    uint16_t rx_voa;
    uint32_t vga;
    int32_t itla_default_power;
    uint16_t dsp_vdd;
    uint8_t dsp_use_channel_1;
    uint8_t dsp_use_channel_2;
    uint32_t default_ph_xi_dac;
    uint32_t default_ph_xq_dac;
    uint32_t default_ph_xp_dac;
    uint32_t default_ph_yi_dac;
    uint32_t default_ph_yq_dac;
    uint32_t default_ph_yp_dac;
    uint16_t default_peak_detector[4];
    int32_t txPowerTargetDefaultVoa_K;
    uint8_t avs_ratio;
    uint8_t lrx_agc_signal_ref[4];
    uint8_t lrx_los_signal_thres[4];
    DDM_CALC_SIOP_PARAM calc_siop_param[7];
    DDM_CALC_SIOP_PARAM calc_siop_param_pi[4];

    int32_t mi_coefficient_k_5;
    int32_t mi_coefficient_k_10;
    int32_t mi_coefficient_b_5;
    int32_t mi_coefficient_b_10;

    DDM_SIOP_ATT siop_att;
    int16_t SIOP_High_Alarm;
    int16_t SIOP_High_Warning;
    int16_t SIOP_Low_Warning;
    int16_t SIOP_Low_Alarm;

    uint8_t deleted_byte;
    int16_t NUM_Valid_Data; //num of valid calib data
    DDM_OSNR_CALIB osnr_calib[4];

} DDM_MCU_FLASH_OTHER;

extern DDM_MCU_FLASH_COMMON *ddm_mcu_flash_common_ptr; // mcu_flash_cfg
extern DDM_MCU_FLASH_OTHER *ddm_mcu_flash_other_ptr;   // mcu_flash_cfg

typedef struct {
    uint8_t dsp_version_id;
    uint8_t temp_protect_enable;
    float max_dsp_junction_temp;
    float max_laser_case_temp;
    float max_module_case_temp;
} DDM_GLOBAL;

typedef struct
{
    uint32_t fld;
    float defaultValue;
} DDM_PARAM;

#define IS_FLOAT 1
#define IS_INT 0

#define DDM_FLD(flash_offset, mem_offset, array_offset, bytes_len, float_flag, ratio_zero_count) \
    ((flash_offset << 23) |                                                                      \
     ((offsetOf(mem_offset) + array_offset * bytes_len) << 11) |                                 \
     ((bytes_len - 1) << 5) |                                                                    \
     (float_flag << 4) |                                                                         \
     ratio_zero_count)

class DDM {
  public:
    DDM();
    void load_from_cfg(const uint32_t, const uint32_t *, size_t);
    // void InitializeOld();
    void initializeCommon();
    void initializeOther(bool overwrite_all);
    void loadRegisterFromConfig(bool overwrite_all);
    // void set_400ZR();
    // float tempCal(uint16_t tempAdc);
    float siopCal();
    float siopCalTotal();
#if HAS_OSNR_CALIBRATION
    static constexpr uint16_t DDM_OSNR_CALIBRATE_MAX_NUM = 4;
    float linear_n(float *x, float *y, float input, uint16_t len, uint16_t max_len);
    float get_min_osnr();
    float OSNR_calc();
#endif
    void tx_pwr_setting();
    void tx_pwr_apc();
    void tx_pwr_init();

    bool cfgTableDownloaded;

    // common parameters
    uint32_t magic_word;
    uint32_t magic_version;
    uint32_t crc32_common;
    uint32_t cfg_version;
    float txK;
    float txB;
    float rxK;
    float rxB;
    float vccK;
    float vccB;
    float tempK;
    float tempB;
    float lpwrTempK;
    float lpwrTempB;
    uint8_t tempSrc;
    float x6Param;
    float x5Param;
    float x4Param;
    float x3Param;
    float x2Param;
    float x1Param;
    float x0Param;
    int8_t x6Pow;
    int8_t x5Pow;
    int8_t x4Pow;
    int8_t x3Pow;
    int8_t x2Pow;
    int8_t x1Pow;
    int8_t x0Pow;
    float piX3Param;
    float piX2Param;
    float piX1Param;
    float piX0Param;
    int8_t piX3Pow;
    int8_t piX2Pow;
    int8_t piX1Pow;
    int8_t piX0Pow;
    uint8_t dsp_mode;
    uint8_t rxLosSrc;
    float rxLosAssert;   // dbm
    float rxLosDeassert; // dbm

    int16_t host_ingress_filter_coefficients[8][3]; // on-demand
    uint16_t low_eye[8];
    uint16_t high_eye[8];

    // Other DSP mode parameters begin
    uint32_t crc32_other;

    // SetHostBallMap
    uint8_t hrx_mapping[4];
    uint8_t htx_mapping[4];

    // setTranceiverMode
    uint8_t path;
    uint8_t line_fec;
    uint8_t pilot_symbol_separation;
    uint8_t line_shaping;
    uint8_t line_modulation;
    uint32_t bcd_mode;
    uint8_t ltx_osr;
    uint8_t lrx_osr;
    uint32_t reference_clock;
    uint8_t signal_type[4];
    uint8_t line_mapping[4];
    uint8_t host_modulation;

    // SetLineEgressHighSrPulseShaping
    uint8_t roll_off_factor[4];
    uint8_t pulse_shaping_filter[4];

    // SetLineEgressHighSrLaneAmplitude
    uint16_t amplitude[4];

    // SetLineEgressHighSrLaneSkew
    int16_t skew[4];

    uint8_t high_sr_pre_emphasis_enable[4];
    // int8_t high_sr_pre_emphasis_coefficients[4][3]; // 3-tap
    int8_t high_sr_pre_emphasis_coefficients[4][7]; // 3-tap // on-demand

    // SetLineIngressSkew
    int16_t polarization_h_skew_phase_i;
    int16_t polarization_v_skew_phase_i;

    // SetHostIngressLanePolarity
    uint8_t host_ingress_lane_polarity;

    // SetHostIngressFilterCoefficients
    int16_t deleted_host_ingress_filter_coefficients[3];
    uint16_t deleted_low_eye;
    uint16_t deleted_high_eye;

    // cdm
    float tecTargetTempLsb;
    uint16_t vGain[4];
    uint16_t vPeak[4];
    uint16_t default_peak_detector[4];

    float VBx;
    float VBy;
    float EQx;
    float EQy;
    float VDr;

    float oaHiLsb;
    float oaHqLsb;
    float oaViLsb;
    float oaVqLsb;

    float txPowerTargetDefaultVoa;   // tx_voa
    float txPowerTargetDefaultVoa_K; // tx_voa K
    float txPowerTarget;             // 0x47a; desired power in APC
    float txPowerTarget_static;
    uint16_t txPowerVoaTarget; // no use
    float vb_x_k;
    float vb_x_b;
    float vb_y_k;
    float vb_y_b;
    float rx_voa;
    float vga;
    float itla_default_power;
    uint16_t dsp_vdd;
    uint8_t dsp_use_channel_1;
    uint8_t dsp_use_channel_2;

    float default_ph_xi_dac;
    float default_ph_xq_dac;
    float default_ph_xp_dac;
    float default_ph_yi_dac;
    float default_ph_yq_dac;
    float default_ph_yp_dac;

    bool rxLosEn;
    float itla_thz;

    uint8_t tx_host_lane_use_flag[8];
    uint8_t avs_ratio;    // 60 = 6%
    uint8_t avs_step = 5; // 5mv

    uint8_t module_hardware_viersion_id;

#if TRACE_TONE_EN
    uint8_t trace_tone_enable;
    uint8_t mi_control_mode_sel;
    uint8_t mi_control_loop_enable;
    uint8_t mi_target;
    uint8_t mi_target_error;
    float mi_coefficient_k_5;
    float mi_coefficient_k_10;
    float mi_coefficient_b_5;
    float mi_coefficient_b_10;
#endif

    float siopCal_delta = 0;

    void erase_mcu_rom(bool clear_common);
    void move_nvr_common_to_mcu_rom();
    void move_other_to_mcu_rom();

    bool set_host_lane_use_flag();

    static constexpr float TX_VOA_DEFAULT_OUTPUT = 1.0;
    static constexpr uint32_t DDM_MAGIC_WORD = 0x20200427;
    static constexpr uint32_t DDM_MAGIC_VERSION = 0xdd210418;

    static float dbm2mw(float dbm);
    static float mw2dbm(float mw);
    static void changeDoubleWordOrder(uint8_t *src, uint16_t len);

    int16_t getConfigInt16(uint32_t startAddr, uint32_t offset, uint8_t len, uint32_t ratio, int16_t defaultValue);
    uint16_t getConfigUInt16(uint32_t startAddr, uint32_t offset, uint8_t len, uint32_t ratio, uint16_t defaultValue);
    float getConfigFloat(uint32_t startAddr, uint32_t offset, uint8_t len, uint32_t ratio, float defaultValue);
    float getDDMTxPower();
    float getDDMRxPower();
    float getDDMVcc();
    float getDDMCaseTemperature();
    static void getDSPTemperature();
    static void getOtnAlarms();
    static void getEthernetAlarms();
    static void get_dsp_ism_status();
    float get_voa_by_target(float x_dbm);

    bool isSingleConfig();
    uint32_t getStartAddr();
    bool dsp_is_S02();
    // void module_hardware_is_modified();
    void init_hardware_version_id();
    bool hardware_version_is_beta();
    bool hardware_version_has_SSF();
    void initializeGlobal();
    void checkCaseTemperature(float temp);
    void checkLaserTemperature(float temp);
    static float getSignFloat(int32_t n, uint8_t width, uint8_t precision);

    template <typename T>
    T getConfigInt(uint32_t startAddr, uint32_t offset, uint8_t len, uint32_t ratio, T defaultValue);

    void calc_eq_xy(int32_t frequency, float *y, float *x);

    inline int32_t DDM_EQ_FREQUENCY(uint8_t idx) { return app::ddm::ddm_mcu_flash_common_ptr->eq_balance[idx].frequency; }
    inline int32_t DDM_EQ_Y(uint8_t idx) { return app::ddm::ddm_mcu_flash_common_ptr->eq_balance[idx].y; }
    inline int32_t DDM_EQ_X(uint8_t idx) { return app::ddm::ddm_mcu_flash_common_ptr->eq_balance[idx].x; }
    inline float get_tx_voa_shutdown() {
        if (app::ddm::ddm_mcu_flash_common_ptr->tx_voa_shutdown == 0xffff) { // if does not exist in config table
            return 7.0f;
        }
        return (float)(app::ddm::ddm_mcu_flash_common_ptr->tx_voa_shutdown / 100.0f);
    }
    inline uint32_t ddm_ATT_RAW(uint8_t idx) {return app::ddm::ddm_mcu_flash_other_ptr->siop_att.param[idx].att;}
    inline uint32_t ddm_ATT(uint8_t idx) {return FLOAT_100(app::ddm::ddm_mcu_flash_other_ptr->siop_att.param[idx].att);}
    inline uint32_t ddm_ATT_VOL(uint8_t idx) {return FLOAT_100(app::ddm::ddm_mcu_flash_other_ptr->siop_att.param[idx].att_vol);}
    // #define ddm_SIOP_TARGET FLOAT_100(app::ddm::ddm_mcu_flash_other_ptr->siop_att.SIOP_TARGET)
    inline int16_t ddm_SIOP_TARGET() {return FLOAT_100((int16_t)sys_msa.read(0x9068));}

#if HAS_OSNR_CALIBRATION
    inline int16_t ddm_OSNR_CalibNum() { return (int16_t)(app::ddm::ddm_mcu_flash_other_ptr->NUM_Valid_Data); }
    inline float ddm_OSNR_xPARAM(uint8_t siop_idx, uint8_t param_idx) {
        if (param_idx == 4)
            return FLOAT_1e9(app::ddm::ddm_mcu_flash_other_ptr->osnr_calib[siop_idx].mse_xparam[4 - param_idx]);
        else if (param_idx == 3)
            return FLOAT_1e8(app::ddm::ddm_mcu_flash_other_ptr->osnr_calib[siop_idx].mse_xparam[4 - param_idx]);
        else
            return FLOAT_1e5(app::ddm::ddm_mcu_flash_other_ptr->osnr_calib[siop_idx].mse_xparam[4 - param_idx]);
    }
    inline float ddm_OSNR_SIOP(uint8_t siop_idx) { return FLOAT_100(app::ddm::ddm_mcu_flash_other_ptr->osnr_calib[siop_idx].siop_re); }
#endif

  private:
    uint32_t ddm_pow10(uint8_t n);
    void load_from_cfg(const uint32_t startAddr, const DDM_PARAM *ddm_param, size_t len);
};

} // namespace ddm
} // namespace app

extern app::ddm::DDM sys_ddm;
extern bool is_hitless;
// extern app::ddm::DDM_PARAM other_params_old[];
