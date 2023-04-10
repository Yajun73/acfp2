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
#include <stdint.h>

namespace app {
namespace ddm {

typedef struct __attribute__((__packed__)) { 
    float siop_re;
    double mse_xparam[5];
} DDM_OSNR_CALIB;


typedef struct __attribute__((__packed__)) {
    uint32_t frequency; // x1
    float y;            // x1
    float x;            // x1
} DDM_EQ_BALANCE;

typedef struct __attribute__((__packed__)) { 
    float p;
    float i;
    float d;
    float i_range;
    float ditherAmp;
    int16_t polarity;
    int16_t theta;
    int16_t fineThresh;
} DDM_ABC_PID;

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
    uint16_t tx_pwr_temp_c_en;
    float tx_pwr_offset_temp[3];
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
    //ABC pid Parames
    DDM_ABC_PID abc_pid[2];  //0: parent 1: child
    //EQ compensation
    int16_t num_of_EQ_freq;
    DDM_EQ_BALANCE eq_balance[30];
    uint16_t cdm_type;
    int16_t module_case_overtemp; //reserved point
    //below is new added
    uint16_t tx_pwr_chan_c_en;
    uint16_t tx_pwr_c_chan[3];
    float tx_pwr_offset_chan[3];
    int16_t rx_4_order_c_en;
    float rxmpd_aval_th_low;
    float rxmpd_aval_th_high;
    double rx_x4param;
    double rx_x3param;
    double rx_x2param;
    double rx_x1param;
    double rx_x0param;
    int16_t dis_400ge; //0/-1(default): enable 400GE, 1: disable 400GE, only for ITU map(non-ZR)
    uint8_t reserved[0x400 - 2 - 3*2 - 3*4 - 2 - 2*4 - 5*8 - 2]; //reserved for new hitless params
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
    float tia_ga_min;
    float tia_ga_max;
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
    float siop_high_alarm;      //unit: dbm
    float siop_high_warning;    //unit: dbm
    float siop_low_warning;     //unit: dbm
    float siop_low_alarm;       //unit: dbm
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
    double soa_fit_coeff_a2;
    double soa_fit_coeff_a1;
    double soa_fit_coeff_a0;
    int16_t osnr_cali_type; // 0/-1: MSE, 1: EVM
    uint16_t vga_parent; //reserved point
    //below is new added
    float demodCalcFactor_child;
    float demodCalcFactor_parent;
    int16_t en_rms_loop_ctrl;
    uint16_t rms_target_dval[4]; // 0: XI_vq, 1:XQ_vi, 2:YI_hq, 3:YQ_hi
    uint16_t rms_tar_dval_offset[4]; // 0: XI_vq, 1:XQ_vi, 2:YI_hq, 3:YQ_hi
    int16_t en_pdl_calib;
    float pdl_k;
    float pdl_b;
    int16_t en_sop_calib;
    float sop_k;
    float sop_b;
    int16_t evm_src; //0/-1(default): GetLineOpticalChannelMonitorsAll, 1:GetLineIngressDspStatus
    uint8_t reserved[2*0x400 -4*2-2-2*8 - 2 - 4*2 - 2 - 4*2 - 2]; //reserved for new hitless params
}DDM_OTHER_V1;


#define IS_INT16 0
#define IS_INT32 1
#define IS_FLOAT32 2
#define IS_DOUBLE 3

#define AVAL2DVAL(aval) (uint16_t)(aval*0xFFFF/2.5f)
#define U16ToU8(val) (uint8_t)(val & 0x00ff)
#define X_INCREASE   0 
#define X_DECREASE   1

#define RXPOWER_1_ORDER_CALIB   0
#define RXPOWER_4_ORDER_CALIB   1

static constexpr int C_Idx2Frm[5] = {
    CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_A, 
    CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_B,
    CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_C,
    CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_CH_D,
    CANOPUS_IPHI_FRAMER_CHANNEL_FRAMER_X00GE,
};

static constexpr int C_Idx2Map[4] = {
    CANOPUS_IPHI_OH_MAP_LEVEL_FRAMER_OH_SEL_HOST, 
    CANOPUS_IPHI_OH_MAP_LEVEL_FRAMER_OH_SEL_MAP1,
    CANOPUS_IPHI_OH_MAP_LEVEL_FRAMER_OH_SEL_MAP2,
    CANOPUS_IPHI_OH_MAP_LEVEL_FRAMER_OH_SEL_LINE,
};

static constexpr int C_Idx2Dir[2] = {
    CANOPUS_IPHI_PATH_INGRESS, 
    CANOPUS_IPHI_PATH_EGRESS,
};

extern const uint16_t BCD_C_200G_QPSK[];
extern const uint16_t BCD_C_200G_16QAM_PS[];
extern const uint16_t BCD_C_400G_16QAM_SDFEC[];
extern const uint16_t BCD_C_400G_16QAMps_67Gbd[];
extern const uint16_t BCD_C_400G_16QAM_ZR_400GE[];
extern const uint8_t HOST_EG_POLARITY_V1; //decided by hardware -version 0b11111011
extern const uint8_t HOST_ING_POLARITY_V1;//decided by hardware -version 0b10011001
extern const uint8_t HOST_EG_DSP2CON_V1[8]; //idx: dsp_TXDATA_PIN_NUM, val: con_TX_PIN_NUM
extern const uint8_t HOST_EG_CON2DSP_V1[8]; //idx: con_TX_PIN_NUM, val: dsp_TXDATA_PIN_NUM
extern const uint8_t HOST_ING_DSP2CON_V1[8]; //idx: dsp_RXDATA_PIN_NUM, val: con_RX_PIN_NUM
extern const uint8_t HOST_ING_CON2DSP_V1[8]; //idx: con_RX_PIN_NUM, val: dsp_RXDATA_PIN_NUM

class DDM {
  public:
    DDM();

    // static constexpr uint32_t DDM_MAGIC_WORD = 0x20200427;
    // static constexpr uint32_t DDM_MAGIC_VERSION = 0xdd210418;

    bool cfgTableDownloaded;
    bool nvrDownloaded; //don't move

    DDM_COMMON_V1 ddm_common_inram;
    DDM_OTHER_V1 ddm_other_inram;

    /*common parameters*/ 
    // uint32_t magic_word;
    // uint32_t magic_version;
    uint32_t crc32_common;
    uint32_t cfg_version;

    uint16_t low_eye;                               //select pam4/nrz params
    uint16_t high_eye;                              //select pam4/nrz params
    int16_t host_ingress_filter_coefficients[8][3]; //select pam4/nrz params
    float tx_voa_shutdown;
    
    float eq_y[30];
    float eq_x[30];
    int32_t eq_freq[30];

    /*other(Mode) parameters*/
    uint8_t dsp_used_framer[4];             //0: not used ,1: used
    uint8_t host_ingress_lane_use_flag[8];  //(dsp lane)0: not used ,1: used
    uint8_t host_egress_lane_use_flag[8];   //(dsp lane)0: not used ,1: used
    uint8_t host_ingress_dual_use_flag[4];  //(dsp dual)0: not used ,1: used
    uint8_t host_egress_dual_use_flag[4];   //(dsp dual)0: not used ,1: used
    float rx_voa_turnon_vol;                //ddm_other_inram.rxvoa_vol[6]
    int32_t min_cd;
    int32_t max_cd;
    
    uint16_t icr_pi_target_dval[4];

    uint16_t host_egress_lane_polarity_default;
    uint16_t host_ingress_lane_polarity_default;
    uint8_t host_egress_dsp2con[8]; //idx: dsp_TXDATA_PIN_NUM, val: con_TX_PIN_NUM
    uint8_t host_ingress_dsp2con[8]; //idx: dsp_RXDATA_PIN_NUM, val: con_RX_PIN_NUM

    uint8_t host_egress_con2dsp[8]; //idx: con_TX_PIN_NUM, val: dsp_TXDATA_PIN_NUM
    uint8_t host_ingress_con2dsp[8]; //idx: con_RX_PIN_NUM, val: dsp_RXDATA_PIN_NUM
    /*global params*/
    uint8_t hw_version; //not used
    uint8_t avs_step; // 5mv, avs_ratio in other_params
    float avs_cycle;
    uint32_t avs_boost_pesis_time;
    uint8_t has_rx_los;
    uint8_t has_rx_los_last;
    uint8_t has_rx_lof;
    uint8_t has_rx_lof_los;
    uint8_t has_rx_lof_los_last;
    uint8_t los_thres;
    bool rxLosEn;
    uint8_t hw_version_id;          // PCBA ver id
    uint8_t dsp_encryption_type;    // 0: without encryption. 1: with encryption
    float txVoa_vol[7];
    float txVoa_att[7];

    #if 0
    static constexpr int AVERAGE_COUNT = 5;
    float rx_power_adc[AVERAGE_COUNT];
    float rx_power_adc_average;
    float rx_power_ddm;
    #endif
    float itla_thz;               
    uint16_t itla_default_power;        //initialized while itla.initialize()
    float VBx;
    float VBy;
    float EQx;
    float EQy;
    float txPowerTarget; 
    float siopCal_delta;
    //reserved point, below is new-added params
    uint8_t flag_hwVer3FromBeta01; // special hardware flag, modify OPA based on beta001(normal is beta002)
    uint8_t rxpower_calib_type;     // 0:RXPOWER_1_ORDER_CALIB   1:RXPOWER_4_ORDER_CALIB
    uint8_t reserved1[2];           // reserved, for 4 byte alignment
    volatile float rx_power_ddm;    // global rxpwer, refreshed in mcu_adc.sequence_isr() 
    #if HAS_SOP_AVERAGE
    uint16_t sop_moving_buf[16];
    uint16_t sop_index;
    uint8_t reserved2[2];
    uint8_t reserved[3*0x400 - 4 - 4 - 16*2 - 4]; //reserved for new hitless params, consider addr alignment(4byte)
    #else
    uint8_t reserved[3*0x400 - 4 - 4]; //reserved for new hitless params, consider addr alignment(4byte)
    #endif

    void init_hardware_version_id();
    void initializeAll();
    void initializeGlobal();
    void initializeCommon();
    void initializeOther(bool overwrite_all, bool overwrite_900b);
    void loadRegisterFromConfig(bool overwrite_all, bool overwrite_900b);


    void load_cfg_nvr_to_mcu_rom();
    void load_cfg_common_to_mcu_ram();
    void load_cfg_other_to_mcu_ram();
    void store_cfg_common_to_exflash();
    void store_cfg_other_to_exflash();

    static float dbm2mw(float dbm);
    static float mw2dbm(float mw);
    static void changeDoubleWordOrder(uint8_t *src, uint16_t len);
    static float getSignFloat(int32_t n, uint8_t width, uint8_t precision);
    
    template <typename T>
    bool cfg_value_is_valid(uint8_t* val_ptr, T min, T max, uint8_t data_type);

    template <typename T>
    bool cfg_val_arr_is_valid(uint8_t* val_ptr, T min, T max, uint8_t data_type, uint8_t arr_len);

    template <typename T, typename U>
    T linear_n(U *x, T *y, U input_x, uint16_t len, uint16_t max_len, uint8_t direction); //direction:0 array increase, 1:decrease
 
    float linear_n_int_f(int32_t *x, float *y, int32_t input_x, uint16_t len, uint16_t max_len, uint8_t direction); //direction:0 array increase, 1:decrease
    float linear_n_f_f(float *x, float *y, float input_x, uint16_t len, uint16_t max_len, uint8_t direction); //direction:0 array increase, 1:decrease
    
    bool set_host_lane_use_flag();
    bool dsp_is_S02();
    bool dsp_is_below_S03();
    bool is_above_200G();
    bool is_Canopus_200G_Mode();
    bool is_Canopus_400G_Mode();
    bool is_Canopus_400G_4X100GE();
    bool support_300G_16qmaps() {return ddm_common_inram.cfg_version > 1;}
    // bool is_Ethernet_type(uint8_t framer);
    bool is_ZR_Mode();
    bool is_canopus();
    bool encrypt_supported();
    bool has_otn_flexo_signal();
    uint32_t get_bcd_mode_max();
    bool bcd_is_valid(uint32_t bcd_mode);
    uint32_t normalize_bcd(uint32_t bcd_mode);

    float get_voa_by_target(float x_dbm);
    float get_voa_by_att(float voa_att);
    float get_soa_by_frequency(float freq);

    //OSNR Calibration
    static constexpr uint16_t DDM_OSNR_CALIBRATE_MAX_NUM = 4;
    static constexpr uint16_t DDM_OSNR_CALIB_SAMPLE_COUNT = 5;  //Average times for mseValue
    float get_min_osnr();
    float OSNR_calc(uint16_t evm_average);
    float OSNR_calc_EVM(uint16_t evm_average);
    //SIOP
    float get_ga_average();
    float siopCal();
    float siopCalTotal();
    //EQ Balance
    static constexpr uint16_t MAX_DDM_EQ_NUM = 30;  //array lengh of eq frequency in config-tab
    void calc_eq_xy(int32_t frequency, float *y, float *x);
    //DDM monitor
    float getDDMTxPower();
    float getDDMRxPower();
    float DDMRxPower();
    float getDDMVcc();

    #define TEMP_AVER_CNT   64
    float getDDMCaseTemperature();
    void checkCaseOverTemperature(float temp_case, int16_t overtemp_th);
    void update_module_alarm_temp_time();
    static void refresh_module_alarm_temp_time();
    void checkCaseTemperature(float temp);
    void checkLaserTemperature(float temp);
    static void getDSPTemperature();
    static void get_dsp_ism_status();

    //Framer: 0(A), 1(B), 2(C), 3(D), 4(X00GE)
    //Map_level: 0(Host), 1(Map1), 2(Map2), 3(Line)
    //Direction: 0(Ingress), 1(Egress)

/*Alarms&OpticalMons*/    
    //GetOtnOhpAlarms
    uint8_t otn_ohp_alm_frm_map[5][4];    // 5 framer ,4 map_level, 1(available)  0(inavailable)
    //GetOtnAlarms
    uint8_t otn_alm_frm_dir[4][2];        // 4 framer ,2 direction ,1(available)  0(inavailable)
    //GetOtnGmpAlarms
    uint8_t otn_gmp_alm_frm[4];           // 4 framer, 1(available)  0(inavailable)
    //GetEthernetAlarms
    uint8_t eth_alm_frm_dir[5][2];        // 5 framer ,2 direction ,1(available)  0(inavailable)
    //GetFlexOAlarms
    uint8_t flexo_alm_frm_dir[4][2];      // 4 framer ,2 direction ,1(available)  0(inavailable)
    //GetFlexEAlarms
    uint8_t flexe_en[5];                       //enabled in setPcsMode(,1)
    uint8_t flexe_alm_frm_dir[4][2];      // 4 framer ,2 direction ,1(available)  0(inavailable)
    //GetLineOpticalChannelMonitorsAll
    // none input params 
    //GetLineIngressDspStatus
    // none input params 
    //GetLineIngressAgcStatus
    // none input params 

/*PerformanceMons_PMCycle*/
    //GetErrorCorrectionStatistics
    uint8_t err_corr_stat_frm_dir[5][2];  // 5 framer ,2 direction ,1(available)  0(inavailable)
    //GetFawErrorStatistics
    // none input params 
    //GetPcsErrorStatistics
    uint8_t pcs_err_stat_frm_dir[5][2];   // 5 framer ,2 direction ,1(available)  0(inavailable)
    //GetEthernetCounters
    uint8_t eth_cnts_frm_dir[5][2];       // 5 framer ,2 direction ,1(available)  0(inavailable)
    //GetOtnOhpPmCounters
    uint8_t otn_ohp_pm_cnt_frm_map[5][4]; // 5 framer ,4 map_level, 1(available)  0(inavailable)


/*Test Function*/
#define TESTPATTERN_PCS_PRBS_DISABLE            0
#define TESTPATTERN_PRBS_ENABLE                 1
#define TESTPATTERN_PCS_ENABLE                  2

    uint8_t prbs_pcs_enable;               //0 DISABLE,  1 PRBS,  2 PCS 
    //GetOtuTestPatternCheckerStatistics, from SetOtuClientTestPatternCheckerConfig
    uint8_t otu_tpcheck_stat_frm_dir[5][2];  // 5 framer(A/B/C/D/GE) ,2 direction(I/E) ,1(available)  0(inavailable)
  
    //GetOtuTestPatternCheckerStatistics, from SetOtuServerTestPatternCheckerConfig
    uint8_t otu_server_tpcheck_stat_frm_dir_odcc[5][2];  // 5 framer(A/B/C/D/GE) ,2 direction(I/E) ,1(available)  0(inavailable)

    //GetPcsTestPatternCheckerStatistics, from SetPcsTestPatternCheckerConfig
    uint8_t pcs_tpcheck_stat_frm_dir[5][2];  // 5 framer(A/B/C/D/GE) ,2 direction(I/E) ,1(available)  0(inavailable)
    uint8_t pcs_tpcheck_stat_frm_dir_odcc[5][2];  // 5 framer(A/B/C/D/GE) ,2 direction(I/E) ,1(available)  0(inavailable)

    //GetCoreCfecTestPatternCheckerStatistics, from SetCoreCfecTestPatternCheckerConfig
    bool core_cfec_enable;
    // none input params 
    //GetCoreOfecTestPatternCheckerStatistics, from SetCoreOfecTestPatternCheckerConfig/LineOfecFramedTestPatternCheckerConfig
    bool core_ofec_enable;
    bool line_ofec_enable;
    // none input params 
    //GetHostUnframedTestPatternCheckerStatistics  ,from HostUnframedTestPatternCheckerConfig
    bool host_ufrm_enable;
    uint8_t host_ufrm_tpcheck_stat_hostlane_sel;  //host_lane(connector lane), val = 0~7
    // GetHostEgressLaneStatus
    uint8_t host_egress_lane_stat_hostlane[8]; // 8 host_lane(dsp lane), 1(available)  0(inavailable)
    // GetHostRxStatus
    uint8_t host_rx_stat_hostlane[8]; // 8 host_lane(dsp lane), 1(available)  0(inavailable)
    // GetHostPulseResponse
    uint8_t host_pulse_resp_hostlane[8]; // 8 host_lane(dsp lane), 1(available)  0(inavailable)
    // DisruptionTime
    // none input params 
    // void init_PM_Framer_flag();
    void get_PM_Framer_flag();
    /*Alarms*/
    void GetOtnOhpAlarms();     //polling
    void GetOtnAlarms();        //polling
    void GetOtnGmpAlarms();     //polling
    void GetEthernetAlarms();   //polling
    void GetFlexOAlarms();      //polling
    void GetFlexEAlarms();      //polling

    /*OpticalMons*/
    void GetLineOpticalChannelMonitorsAll(); //pm, after triggerMonitor

    void GetLineIngressDspStatus(); //polling
    void GetLineIngressAgcStatus(); //polling
    
    /*PerformanceMons_PMCycle*/
    void GetErrorCorrectionStatistics();    //pm, after triggerMonitor
    void GetPcsErrorStatistics();   //pm, after triggerMonitor
    void GetFawErrorStatistics();   //pm, after triggerMonitor
    void GetEthernetCounters(); //pm, after triggerMonitor
    void GetOtnOhpPmCounters(); //pm, after triggerMonitor
    void GetPrbsSyncStatus();  

    /*Test Function*/
    void network_rx_prbs_clear();
    void GetOtuTestPatternCheckerStatistics();  //pm, after triggerMonitor
    void GetPcsTestPatternCheckerStatistics();  //pm, after triggerMonitor

    void GetCoreCfecTestPatternCheckerStatistics(); //pm, after triggerMonitor
    void GetCoreOfecTestPatternCheckerStatistics(); //pm, after triggerMonitor
    
    void host_unframe_tx_prbs_clear(void); 
    void GetHostUnframedTestPatternCheckerStatistics(); //pm, after triggerMonitor

    void GetHostEgressLaneStatus(); //cb, polling
    void GetHostRxStatus(); //cb
    void GetHostPulseResponse(); //cb

    static void getAllAlarms();         //polling
    static void PerformanceMonitor();   //pm, after triggerMonitor
    static void TestPatternStat();      //pm, after triggerMonitor

    void clear_ErrorCorrection_buf();
    void clear_TestPattern_buf();  
    void clear_all_pm_regs();
//   private:
//     uint32_t ddm_pow10(uint8_t n);
    #if HAS_CASETEMP_AVERAGE
    uint8_t temp_index;
    float temperature_case[TEMP_AVER_CNT];
    #endif
};

} // namespace ddm
} // namespace app

extern app::ddm::DDM sys_ddm;
