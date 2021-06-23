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
 * @brief S25FL064, the external FLASH.
 *
 * MCU-MAIN SPI0, 64M bits(8M bytes).
 *
 */
#pragma once
#include <stdint.h>

#include "mcu_gpio.h"
#include "mcu_spi.h"
#include "util_rtos.h"
#include "app_vio.h"

namespace bd {
namespace flash {

using U32 = uint32_t;
using U8 = uint8_t;

class S25FL064 {
  public:

    static constexpr U32 MAXIMUM_SECTOR_ERASE_PERIOD = 3000;

    /**
     * @brief Sizes are in bytes.
     * 8M in total, from 0x0 to 0x800000
     */
    static constexpr U32 PAGE_SIZE = 256;
    static constexpr U32 PAGE_COUNT = 4 * 4 * 2 * 1024;
    static constexpr U32 SECTOR_SIZE = 4 * 1024;
    static constexpr U32 SECTOR_COUNT = 2 * 1024;
    static constexpr U32 SIZE = SECTOR_SIZE * SECTOR_COUNT;

    static constexpr U32 DSP_FW_START_ADDR = 0x0;           // reserve total 3M bytes for DSP code,  256*3 setcotrs
    static constexpr U32 CFG_START_ADDR_100G_QPSK = 0x200000;
    static constexpr U32 CFG_START_ADDR_400G_16QAM = 0x201000;
    static constexpr U32 CFG_START_ADDR_400ZR = 0x202000;
    static constexpr U32 CFG_START_ADDR_200G_16QAM = 0x203000;
    static constexpr U32 CFG_START_ADDR_400G_16QAM_PS = 0x204000;
    static constexpr U32 CFG_TABLE_START_ADDR = 0x300000;   // reserve 16k bytes for 200G-QPSK, 4 sectors
    static constexpr U32 CFG_TABLE_DATA_FLAG = 0x304000 - 1;  // 1 flag
    static constexpr U32 USER_NVR_PASSOWRD = 0x304000;      // reserve 1 sector, 4 bytes
    static constexpr U32 USER_NVR_ADDR = 0x305000;          // reserve 1 sector, 4 bytes, from 0x8800, len = 2*128(0x100)
    static constexpr U32 VENDOR_NVR_ADDR = 0x306000;        // reserve 1 sector, 4 bytes, from 0x8400, len = 2*128(0x100)
    static constexpr U32 NVR_DATA_ADDR = 0x307000;          // 2 sectors reserved, from 0x8000, 4*128(0x200) nvr data
    static constexpr U32 NVR_DATA_CRC = 0x307200;           // 4 crc32
    static constexpr U32 NVR_DATA_FLAG = 0x307204;          // 1 flag
    static constexpr U32 MSA_UPGRADE_FLAGS_ADDR = 0x309000; // 1 sector reserved
    static constexpr U32 MSA_UPGRADE_FLAGS_NUM = 64;        // MSA_UPGRADE_FLAGS len: 64 bytes
    static constexpr U32 MSA_UPGRADE_FLAG_IMAGE_STATE = 0;  // image_state, first byte, offset 0 from MSA_UPGRADE_FLAGS_ADDR

#if HAS_DYNAMIC_CONFIG
    static constexpr U32 MSA_DYNAMIC_CONFIG_ADDR = 0x30A000; // 1 sector, 4k bytes
    static constexpr U32 MSA_DYNAMIC_CONFIG_TOTAL_BYTES = 64;
    static constexpr U32 MSA_DYNAMIC_CONFIG_ITEM_BCD_MODE_OFFSET = 0;   
    static constexpr U32 MSA_DYNAMIC_CONFIG_ITEM_BCD_MODE_LEN = 4;
#endif

    static constexpr U32 CFG_START_ADDR_COMMON = 0x400000;  // common parameters, 16k bytes, 4 sectors, from 0x400000 ~ 0x404000  
    static constexpr U32 CFG_START_ADDR_200G_QPSK = 0x404000; // 200G_QPSK, 16k bytes, 4 sectors, from 0x404000 ~ 0x408000
    static constexpr U32 CFG_START_ADDR_16QAM_PS = 0x408000;  // 16QAM-PS, 16k bytes, 4 sectors, from 0x408000 ~ 0x40c000

#if HAS_LOGGER
    static constexpr U32 LOG_DATA_BASE = 0x00470000;
    static constexpr U32 LOG_DATA_SIZE = 0x00080000; // 512k log data in total
    static constexpr U32 LOG_INDEX_BASE = 0x004F0000; // save record_idx
    static constexpr U32 LOG_BOOT_COUNT = 0x004F1000; // save boot count
#endif

    static constexpr U32 DSP_OHA_FW_START_ADDR = 0x500000;  // DSP OHA FW, 256k bytes , 64 setcotrs , from 0x500000 ~ 0x540000
    static constexpr U32 DSP_FW_START_ADDR_2ND = 0x600000;  // image B of DSP FW, from 0x600000 ~ 0x800000
    static constexpr U32 DSP_HEADER_LEN = 0x100;  // little-endian, dsp_len: 4  bytes, dsp_crc32:4 bytes, dsp_revision:4 bytes

    static constexpr U32 VENDOR_NVR_PASSWORD_VALUE = 0x87654321;

    // Common parameters
    static constexpr uint16_t crc32_common = 0;   //86; // 4bytes //154
    static constexpr uint16_t cfg_version = crc32_common + 4;   //86; // 4bytes //154
    static constexpr uint16_t txK = cfg_version + 4;   //86; // 4bytes //154
    static constexpr uint16_t txB = txK + 4;       //90; // 4bytes
    static constexpr uint16_t rxK = txB + 4;       //94; // 4bytes
    static constexpr uint16_t rxB = rxK + 4;       //98; // 4bytes
    static constexpr uint16_t vccK = rxB + 4;      //102; // 4bytes
    static constexpr uint16_t vccB = vccK + 4;     //106; // 4bytes
    static constexpr uint16_t tempK = vccB + 4;    //110; // 4bytes
    static constexpr uint16_t tempB = tempK + 4;   //114; // 4bytes
    static constexpr uint16_t tempSrc = tempB + 4; //118; // 4bytes, but actually one byte valid, LSB first
    static constexpr uint16_t lpwrTempK = tempSrc + 4;   // 122 4bytes
    static constexpr uint16_t lpwrTempB = lpwrTempK + 4; // 126 4bytes
    
    static constexpr uint16_t x6Param = lpwrTempB + 4; // 130 4bytes
    static constexpr uint16_t x6Pow = x6Param + 4;     // 134 1byte
    static constexpr uint16_t x5Param = x6Pow + 1;     // 135 4bytes
    static constexpr uint16_t x5Pow = x5Param + 4;     // 139 1byte
    static constexpr uint16_t x4Param = x5Pow + 1;     // 140 4bytes
    static constexpr uint16_t x4Pow = x4Param + 4;     // 144 1byte
    static constexpr uint16_t x3Param = x4Pow + 1;     // 145 4bytes
    static constexpr uint16_t x3Pow = x3Param + 4;     // 149 1byte
    static constexpr uint16_t x2Param = x3Pow + 1;     // 150 4bytes;
    static constexpr uint16_t x2Pow = x2Param + 4;     // 154 1byte
    static constexpr uint16_t x1Param = x2Pow + 1;     // 155 4bytes
    static constexpr uint16_t x1Pow = x1Param + 4;     // 159 1bytes
    static constexpr uint16_t x0Param = x1Pow + 1;     // 160 4bytes
    static constexpr uint16_t x0Pow = x0Param + 4;     // 164 1byte

    static constexpr uint16_t piX3Param = x0Pow + 1;   // 165 4byte
    static constexpr uint16_t piX3Pow = piX3Param + 4; // 169 1byte
    static constexpr uint16_t piX2Param = piX3Pow + 1; // 170 4byte
    static constexpr uint16_t piX2Pow = piX2Param + 4; // 174 1byte
    static constexpr uint16_t piX1Param = piX2Pow + 1; // 175 4byte
    static constexpr uint16_t piX1Pow = piX1Param + 4; // 179 1byte
    static constexpr uint16_t piX0Param = piX1Pow + 1; // 180 4byte
    static constexpr uint16_t piX0Pow = piX0Param + 4; // 184 1byte
    static constexpr uint16_t dsp_mode = piX0Pow + 1;
    static constexpr uint16_t rxLosSrc = dsp_mode + 1;  // 187
    static constexpr uint16_t rxLosAssert = rxLosSrc + 1; // 191
    static constexpr uint16_t rxLosDeassert = rxLosAssert + 4; // 195

    static constexpr uint16_t coefficients_0 = rxLosDeassert + 4;
    static constexpr uint16_t coefficients_1 = coefficients_0 + 2;
    static constexpr uint16_t coefficients_2 = coefficients_1 + 2;
    static constexpr uint16_t low_eye = coefficients_2 + 2;
    static constexpr uint16_t high_eye = low_eye + 2;

    static constexpr uint16_t dsp_version_id = rxLosDeassert + 4 + 8 * 10;
    static constexpr uint16_t temp_protect_enable = dsp_version_id + 1;
    static constexpr uint16_t max_dsp_junction_temp = temp_protect_enable + 1;
    static constexpr uint16_t max_laser_case_temp = max_dsp_junction_temp + 2;
    static constexpr uint16_t max_module_case_temp = max_laser_case_temp + 2;
// #if TRACE_TONE_EN
    static constexpr uint16_t trace_tone_enable = max_module_case_temp + 2;
    static constexpr uint16_t mi_control_mode_sel = trace_tone_enable + 1;
    static constexpr uint16_t mi_control_loop_enable = mi_control_mode_sel + 1;
    static constexpr uint16_t mi_target = mi_control_loop_enable + 1;
    static constexpr uint16_t mi_target_error = mi_target + 1;
// #endif

    // Other DSP mode parameters
    static constexpr uint16_t crc32_other = 0;
    static constexpr uint16_t hrx_mapping_0 = crc32_other + 4;                   // 0
    static constexpr uint16_t hrx_mapping_1 = hrx_mapping_0 + 1;   // 1
    static constexpr uint16_t hrx_mapping_2 = hrx_mapping_1 + 1;  // 2
    static constexpr uint16_t hrx_mapping_3 = hrx_mapping_2 + 1;  // 3
    static constexpr uint16_t htx_mapping_0 = hrx_mapping_3 + 1;  // 4
    static constexpr uint16_t htx_mapping_1 = htx_mapping_0 + 1;  // 5
    static constexpr uint16_t htx_mapping_2 = htx_mapping_1 + 1;  // 6
    static constexpr uint16_t htx_mapping_3 = htx_mapping_2 + 1;  // 7

    static constexpr uint16_t path = htx_mapping_3 + 1;  // 7
    static constexpr uint16_t line_fec = path + 1;  // 8
    static constexpr uint16_t pilot_symbol_separation = line_fec + 1;  // 9
    static constexpr uint16_t line_shaping = pilot_symbol_separation + 1;  // 10
    static constexpr uint16_t line_modulation = line_shaping + 1;  // 11
    static constexpr uint16_t bcd_mode = line_modulation + 1;  // 12 uint32
    static constexpr uint16_t ltx_osr = bcd_mode + 4;  // 16
    static constexpr uint16_t lrx_osr = ltx_osr + 1;  // 17
    static constexpr uint16_t reference_clock = lrx_osr + 1;  // 18 uint32
    static constexpr uint16_t signal_type_0 = reference_clock + 4;  // 22
    static constexpr uint16_t signal_type_1 = signal_type_0 + 1;  // 23
    static constexpr uint16_t signal_type_2 = signal_type_1 + 1;  // 24
    static constexpr uint16_t signal_type_3 = signal_type_2 + 1;  // 25
    static constexpr uint16_t line_mapping_0 = signal_type_3 + 1;  // 26
    static constexpr uint16_t line_mapping_1 = line_mapping_0 + 1;  // 27
    static constexpr uint16_t line_mapping_2 = line_mapping_1 + 1;  // 28
    static constexpr uint16_t line_mapping_3 = line_mapping_2 + 1;  // 29
    static constexpr uint16_t host_modulation = line_mapping_3 + 1;  // 30

    static constexpr uint16_t lane0_hi_roll_off_factor = host_modulation + 1;  // 
    static constexpr uint16_t lane0_hi_pulse_shaping_filter = lane0_hi_roll_off_factor + 1;  // 
    static constexpr uint16_t lane1_hq_roll_off_factor = lane0_hi_pulse_shaping_filter + 1;  // 
    static constexpr uint16_t lane1_hq_pulse_shaping_filter = lane1_hq_roll_off_factor + 1;  // 
    static constexpr uint16_t lane2_vi_roll_off_factor = lane1_hq_pulse_shaping_filter + 1;  // 
    static constexpr uint16_t lane2_vi_pulse_shaping_filter = lane2_vi_roll_off_factor + 1;  // 
    static constexpr uint16_t lane3_vq_roll_off_factor = lane2_vi_pulse_shaping_filter + 1;  // 
    static constexpr uint16_t lane3_vq_pulse_shaping_filter = lane3_vq_roll_off_factor + 1;  // 

    static constexpr uint16_t lane0_hi_amplitude = lane3_vq_pulse_shaping_filter + 1;  // 
    static constexpr uint16_t lane1_hq_amplitude = lane0_hi_amplitude + 2;  // 
    static constexpr uint16_t lane2_vi_amplitude = lane1_hq_amplitude + 2;  // 
    static constexpr uint16_t lane3_vq_amplitude = lane2_vi_amplitude + 2;  // 

    static constexpr uint16_t lane0_hi_skew = lane3_vq_amplitude + 2;  // 
    static constexpr uint16_t lane1_hq_skew = lane0_hi_skew + 2;  // 
    static constexpr uint16_t lane2_vi_skew = lane1_hq_skew + 2;  // 
    static constexpr uint16_t lane3_vq_skew = lane2_vi_skew + 2;  // 

    static constexpr uint16_t lane0_hi_enable = lane3_vq_skew + 2;  // 
    static constexpr uint16_t lane0_hi_coefficients_28 = lane0_hi_enable + 1;  // 
    static constexpr uint16_t lane0_hi_coefficients_29 = lane0_hi_coefficients_28 + 1;  // 
    static constexpr uint16_t lane0_hi_coefficients_30 = lane0_hi_coefficients_29 + 1;  // 
    static constexpr uint16_t lane1_hq_enable = lane0_hi_coefficients_30 + 1;  // 
    static constexpr uint16_t lane1_hq_coefficients_28 = lane1_hq_enable + 1;  // 
    static constexpr uint16_t lane1_hq_coefficients_29 = lane1_hq_coefficients_28 + 1;  // 
    static constexpr uint16_t lane1_hq_coefficients_30 = lane1_hq_coefficients_29 + 1;  // 
    static constexpr uint16_t lane2_vi_enable = lane1_hq_coefficients_30 + 1;  // 
    static constexpr uint16_t lane2_vi_coefficients_28 = lane2_vi_enable + 1;  // 
    static constexpr uint16_t lane2_vi_coefficients_29 = lane2_vi_coefficients_28 + 1;  // 
    static constexpr uint16_t lane2_vi_coefficients_30 = lane2_vi_coefficients_29 + 1;  // 
    static constexpr uint16_t lane3_vq_enable = lane2_vi_coefficients_30 + 1;  // 
    static constexpr uint16_t lane3_vq_coefficients_28 = lane3_vq_enable + 1;  // 
    static constexpr uint16_t lane3_vq_coefficients_29 = lane3_vq_coefficients_28 + 1;  // 
    static constexpr uint16_t lane3_vq_coefficients_30 = lane3_vq_coefficients_29 + 1;  // 

    static constexpr uint16_t polarization_h_skew_phase_i = lane3_vq_coefficients_30 + 1;  // 
    static constexpr uint16_t polarization_v_skew_phase_i = polarization_h_skew_phase_i + 2;  // 

    static constexpr uint16_t host_ingress_lane_polarity = polarization_v_skew_phase_i + 2;

    static constexpr uint16_t deleted_coefficients_0 = host_ingress_lane_polarity + 1;
    static constexpr uint16_t deleted_coefficients_1 = deleted_coefficients_0 + 2;
    static constexpr uint16_t deleted_coefficients_2 = deleted_coefficients_1 + 2;
    static constexpr uint16_t deleted_low_eye = deleted_coefficients_2 + 2;
    static constexpr uint16_t deleted_high_eye = deleted_low_eye + 2;

    static constexpr uint16_t tecTargetTempLsb = deleted_high_eye + 2;         //50;

    static constexpr uint16_t vGain1Lsb = tecTargetTempLsb + 2;        //52;
    static constexpr uint16_t vGain2Lsb = vGain1Lsb + 2;               //54;
    static constexpr uint16_t vGain3Lsb = vGain2Lsb + 2;               //56;
    static constexpr uint16_t vGain4Lsb = vGain3Lsb + 2;               //58;
    static constexpr uint16_t vPeak1Lsb = vGain4Lsb + 2; //60;
    static constexpr uint16_t vPeak2Lsb = vPeak1Lsb + 2; //62;
    static constexpr uint16_t vPeak3Lsb = vPeak2Lsb + 2; //64;
    static constexpr uint16_t vPeak4Lsb = vPeak3Lsb + 2; //66;

    static constexpr uint16_t vBxLsb = vPeak4Lsb + 2; //68;
    static constexpr uint16_t vByLsb = vBxLsb + 2;   //70;
    static constexpr uint16_t eqxLsb = vByLsb + 2; //72;
    static constexpr uint16_t eqyLsb = eqxLsb + 2; //74;
    static constexpr uint16_t vDrLsb = eqyLsb + 2; //76;

    static constexpr uint16_t oaHiLsb = vDrLsb + 2;  //78;
    static constexpr uint16_t oaHqLsb = oaHiLsb + 2; //80;
    static constexpr uint16_t oaViLsb = oaHqLsb + 2; //82;
    static constexpr uint16_t oaVqLsb = oaViLsb + 2; //84;

    static constexpr uint16_t txPowerTargetDefaultVoa = oaVqLsb + 2;      // 185 1byte
    static constexpr uint16_t txPowerTarget = txPowerTargetDefaultVoa + 2; // 199
    static constexpr uint16_t txPowerVoaTarget = txPowerTarget + 4; // no use
    static constexpr uint16_t vb_x_k = txPowerVoaTarget + 2;
    static constexpr uint16_t vb_x_b = vb_x_k + 4; 
    static constexpr uint16_t vb_y_k = vb_x_b + 4;
    static constexpr uint16_t vb_y_b = vb_y_k + 4;
    static constexpr uint16_t rx_voa = vb_y_b + 4;
    static constexpr uint16_t vga = rx_voa + 2;
    static constexpr uint16_t itla_default_power = vga + 4;
    static constexpr uint16_t dsp_vdd = itla_default_power + 4;
    static constexpr uint16_t dsp_use_channel_1 = dsp_vdd + 2;
    static constexpr uint16_t dsp_use_channel_2 = dsp_use_channel_1 + 1;

    static constexpr uint16_t default_ph_xi_dac = dsp_use_channel_2 + 1;
    static constexpr uint16_t default_ph_xq_dac = default_ph_xi_dac + 4;
    static constexpr uint16_t default_ph_xp_dac = default_ph_xq_dac + 4;
    static constexpr uint16_t default_ph_yi_dac = default_ph_xp_dac + 4;
    static constexpr uint16_t default_ph_yq_dac = default_ph_yi_dac + 4;
    static constexpr uint16_t default_ph_yp_dac = default_ph_yq_dac + 4;
    static constexpr uint16_t default_peak_detector_0 = default_ph_yp_dac + 4;
    static constexpr uint16_t default_peak_detector_1 = default_peak_detector_0 + 2;
    static constexpr uint16_t default_peak_detector_2 = default_peak_detector_1 + 2;
    static constexpr uint16_t default_peak_detector_3 = default_peak_detector_2 + 2;
    static constexpr uint16_t txPowerTargetDefaultVoa_K = default_peak_detector_3 + 2;
    static constexpr uint16_t avs_ratio = txPowerTargetDefaultVoa_K + 4;
    static constexpr uint16_t lrx_agc_sig_ref_hi = avs_ratio + 1;
    static constexpr uint16_t lrx_agc_sig_ref_hq = lrx_agc_sig_ref_hi + 1;
    static constexpr uint16_t lrx_agc_sig_ref_vi = lrx_agc_sig_ref_hq + 1;
    static constexpr uint16_t lrx_agc_sig_ref_vq = lrx_agc_sig_ref_vi + 1;
    static constexpr uint16_t lrx_los_sig_thres_hi = lrx_agc_sig_ref_vq + 1;
    static constexpr uint16_t lrx_los_sig_thres_hq = lrx_los_sig_thres_hi + 1;
    static constexpr uint16_t lrx_los_sig_thres_vi = lrx_los_sig_thres_hq + 1;
    static constexpr uint16_t lrx_los_sig_thres_vq = lrx_los_sig_thres_vi + 1;
    static constexpr uint16_t new_x6Param = lrx_los_sig_thres_vq + 1; 
    static constexpr uint16_t new_x6Pow = new_x6Param + 4;
    static constexpr uint16_t new_x5Param = new_x6Pow + 1;
    static constexpr uint16_t new_x5Pow = new_x5Param + 4;
    static constexpr uint16_t new_x4Param = new_x5Pow + 1;
    static constexpr uint16_t new_x4Pow = new_x4Param + 4;
    static constexpr uint16_t new_x3Param = new_x4Pow + 1;
    static constexpr uint16_t new_x3Pow = new_x3Param + 4;
    static constexpr uint16_t new_x2Param = new_x3Pow + 1;
    static constexpr uint16_t new_x2Pow = new_x2Param + 4;
    static constexpr uint16_t new_x1Param = new_x2Pow + 1;
    static constexpr uint16_t new_x1Pow = new_x1Param + 4;
    static constexpr uint16_t new_x0Param = new_x1Pow + 1; 
    static constexpr uint16_t new_x0Pow = new_x0Param + 4; 
    static constexpr uint16_t new_piX3Param = new_x0Pow + 1;
    static constexpr uint16_t new_piX3Pow = new_piX3Param + 4;
    static constexpr uint16_t new_piX2Param = new_piX3Pow + 1;
    static constexpr uint16_t new_piX2Pow = new_piX2Param + 4;
    static constexpr uint16_t new_piX1Param = new_piX2Pow + 1;
    static constexpr uint16_t new_piX1Pow = new_piX1Param + 4;
    static constexpr uint16_t new_piX0Param = new_piX1Pow + 1;
    static constexpr uint16_t new_piX0Pow = new_piX0Param + 4; 
    static constexpr uint16_t mi_coefficient_k_5 = new_piX0Pow + 1; 
    static constexpr uint16_t mi_coefficient_b_5 = mi_coefficient_k_5 + 4; 
    static constexpr uint16_t mi_coefficient_k_10 = mi_coefficient_b_5 + 4; 
    static constexpr uint16_t mi_coefficient_b_10 = mi_coefficient_k_10 + 4; 
    static constexpr uint16_t ATT_MAX = mi_coefficient_b_10 + 4;
    static constexpr uint16_t ATT_VOL_MIN = ATT_MAX + 4;
    static constexpr uint16_t ATT_Median0 = ATT_VOL_MIN + 4;
    static constexpr uint16_t ATT_VOL_Median4 = ATT_Median0 + 4;
    static constexpr uint16_t ATT_Median1 = ATT_VOL_Median4 + 4;
    static constexpr uint16_t ATT_VOL_Median3 = ATT_Median1 + 4;
    static constexpr uint16_t ATT_Median2 = ATT_VOL_Median3 + 4;
    static constexpr uint16_t ATT_VOL_Median2 = ATT_Median2 + 4;
    static constexpr uint16_t ATT_Median3 = ATT_VOL_Median2 + 4;
    static constexpr uint16_t ATT_VOL_Median1 = ATT_Median3 + 4;
    static constexpr uint16_t ATT_Median4 = ATT_VOL_Median1 + 4;
    static constexpr uint16_t ATT_VOL_Median0 = ATT_Median4 + 4;
    static constexpr uint16_t ATT_MIN = ATT_VOL_Median0 + 4;
    static constexpr uint16_t ATT_VOL_MAX = ATT_MIN + 4;
    static constexpr uint16_t SIOP_TARGET = ATT_VOL_MAX + 4;

#if HAS_OLD_CONFIG_TABLE 
    // just for old config table
    static constexpr uint16_t old_hrx_mapping_0 = 0;                   // 0
    static constexpr uint16_t old_hrx_mapping_1 = old_hrx_mapping_0 + 1;   // 1
    static constexpr uint16_t old_hrx_mapping_2 = old_hrx_mapping_1 + 1;  // 2
    static constexpr uint16_t old_hrx_mapping_3 = old_hrx_mapping_2 + 1;  // 3
    static constexpr uint16_t old_htx_mapping_0 = old_hrx_mapping_3 + 1;  // 4
    static constexpr uint16_t old_htx_mapping_1 = old_htx_mapping_0 + 1;  // 5
    static constexpr uint16_t old_htx_mapping_2 = old_htx_mapping_1 + 1;  // 6
    static constexpr uint16_t old_htx_mapping_3 = old_htx_mapping_2 + 1;  // 7
    static constexpr uint16_t old_path = old_htx_mapping_3 + 1;  // 7
    static constexpr uint16_t old_line_fec = old_path + 1;  // 8
    static constexpr uint16_t old_pilot_symbol_separation = old_line_fec + 1;  // 9
    static constexpr uint16_t old_line_shaping = old_pilot_symbol_separation + 1;  // 10
    static constexpr uint16_t old_line_modulation = old_line_shaping + 1;  // 11
    static constexpr uint16_t old_bcd_mode = old_line_modulation + 1;  // 12 uint32
    static constexpr uint16_t old_ltx_osr = old_bcd_mode + 4;  // 16
    static constexpr uint16_t old_lrx_osr = old_ltx_osr + 1;  // 17
    static constexpr uint16_t old_reference_clock = old_lrx_osr + 1;  // 18 uint32
    static constexpr uint16_t old_signal_type_0 = old_reference_clock + 4;  // 22
    static constexpr uint16_t old_signal_type_1 = old_signal_type_0 + 1;  // 23
    static constexpr uint16_t old_signal_type_2 = old_signal_type_1 + 1;  // 24
    static constexpr uint16_t old_signal_type_3 = old_signal_type_2 + 1;  // 25
    static constexpr uint16_t old_line_mapping_0 = old_signal_type_3 + 1;  // 26
    static constexpr uint16_t old_line_mapping_1 = old_line_mapping_0 + 1;  // 27
    static constexpr uint16_t old_line_mapping_2 = old_line_mapping_1 + 1;  // 28
    static constexpr uint16_t old_line_mapping_3 = old_line_mapping_2 + 1;  // 29
    static constexpr uint16_t old_host_modulation = old_line_mapping_3 + 1;  // 30
    static constexpr uint16_t old_lane0_hi_roll_off_factor = old_host_modulation + 1;  // 
    static constexpr uint16_t old_lane0_hi_pulse_shaping_filter = old_lane0_hi_roll_off_factor + 1;  // 
    static constexpr uint16_t old_lane1_hq_roll_off_factor = old_lane0_hi_pulse_shaping_filter + 1;  // 
    static constexpr uint16_t old_lane1_hq_pulse_shaping_filter = old_lane1_hq_roll_off_factor + 1;  // 
    static constexpr uint16_t old_lane2_vi_roll_off_factor = old_lane1_hq_pulse_shaping_filter + 1;  // 
    static constexpr uint16_t old_lane2_vi_pulse_shaping_filter = old_lane2_vi_roll_off_factor + 1;  // 
    static constexpr uint16_t old_lane3_vq_roll_off_factor = old_lane2_vi_pulse_shaping_filter + 1;  // 
    static constexpr uint16_t old_lane3_vq_pulse_shaping_filter = old_lane3_vq_roll_off_factor + 1;  // 
    static constexpr uint16_t old_lane0_hi_amplitude = old_lane3_vq_pulse_shaping_filter + 1;  // 
    static constexpr uint16_t old_lane1_hq_amplitude = old_lane0_hi_amplitude + 2;  // 
    static constexpr uint16_t old_lane2_vi_amplitude = old_lane1_hq_amplitude + 2;  // 
    static constexpr uint16_t old_lane3_vq_amplitude = old_lane2_vi_amplitude + 2;  // 
    static constexpr uint16_t old_lane0_hi_skew = old_lane3_vq_amplitude + 2;  // 
    static constexpr uint16_t old_lane1_hq_skew = old_lane0_hi_skew + 2;  // 
    static constexpr uint16_t old_lane2_vi_skew = old_lane1_hq_skew + 2;  // 
    static constexpr uint16_t old_lane3_vq_skew = old_lane2_vi_skew + 2;  // 
    static constexpr uint16_t old_lane0_hi_enable = old_lane3_vq_skew + 2;  // 
    static constexpr uint16_t old_lane0_hi_coefficients_28 = old_lane0_hi_enable + 1;  // 
    static constexpr uint16_t old_lane0_hi_coefficients_29 = old_lane0_hi_coefficients_28 + 1;  // 
    static constexpr uint16_t old_lane0_hi_coefficients_30 = old_lane0_hi_coefficients_29 + 1;  // 
    static constexpr uint16_t old_lane1_hq_enable = old_lane0_hi_coefficients_30 + 1;  // 
    static constexpr uint16_t old_lane1_hq_coefficients_28 = old_lane1_hq_enable + 1;  // 
    static constexpr uint16_t old_lane1_hq_coefficients_29 = old_lane1_hq_coefficients_28 + 1;  // 
    static constexpr uint16_t old_lane1_hq_coefficients_30 = old_lane1_hq_coefficients_29 + 1;  // 
    static constexpr uint16_t old_lane2_vi_enable = old_lane1_hq_coefficients_30 + 1;  // 
    static constexpr uint16_t old_lane2_vi_coefficients_28 = old_lane2_vi_enable + 1;  // 
    static constexpr uint16_t old_lane2_vi_coefficients_29 = old_lane2_vi_coefficients_28 + 1;  // 
    static constexpr uint16_t old_lane2_vi_coefficients_30 = old_lane2_vi_coefficients_29 + 1;  // 
    static constexpr uint16_t old_lane3_vq_enable = old_lane2_vi_coefficients_30 + 1;  // 
    static constexpr uint16_t old_lane3_vq_coefficients_28 = old_lane3_vq_enable + 1;  // 
    static constexpr uint16_t old_lane3_vq_coefficients_29 = old_lane3_vq_coefficients_28 + 1;  // 
    static constexpr uint16_t old_lane3_vq_coefficients_30 = old_lane3_vq_coefficients_29 + 1;  // 
    static constexpr uint16_t old_polarization_h_skew_phase_i = old_lane3_vq_coefficients_30 + 1;  // 
    static constexpr uint16_t old_polarization_v_skew_phase_i = old_polarization_h_skew_phase_i + 2;  // 
    static constexpr uint16_t old_host_ingress_lane_polarity = old_polarization_v_skew_phase_i + 2;  // 
    static constexpr uint16_t old_tecTargetTempLsb = old_host_ingress_lane_polarity + 1;         //50;
    static constexpr uint16_t old_tecTargetTempMsb = old_tecTargetTempLsb + 1; //51;
    static constexpr uint16_t old_vGain1Lsb = old_tecTargetTempMsb + 1;        //52;
    static constexpr uint16_t old_vGain2Lsb = old_vGain1Lsb + 2;               //54;
    static constexpr uint16_t old_vGain3Lsb = old_vGain2Lsb + 2;               //56;
    static constexpr uint16_t old_vGain4Lsb = old_vGain3Lsb + 2;               //58;
    static constexpr uint16_t old_vPeak1Lsb = old_vGain4Lsb + 2; //60;
    static constexpr uint16_t old_vPeak2Lsb = old_vPeak1Lsb + 2; //62;
    static constexpr uint16_t old_vPeak3Lsb = old_vPeak2Lsb + 2; //64;
    static constexpr uint16_t old_vPeak4Lsb = old_vPeak3Lsb + 2; //66;
    static constexpr uint16_t old_vBxLsb = old_vPeak4Lsb + 2; //68;
    static constexpr uint16_t old_vByLsb = old_vBxLsb + 2;   //70;
    static constexpr uint16_t old_eqxLsb = old_vByLsb + 2; //72;
    static constexpr uint16_t old_eqyLsb = old_eqxLsb + 2; //74;
    static constexpr uint16_t old_vDrLsb = old_eqyLsb + 2; //76;
    static constexpr uint16_t old_oaHiLsb = old_vDrLsb + 2;  //78;
    static constexpr uint16_t old_oaHqLsb = old_oaHiLsb + 2; //80;
    static constexpr uint16_t old_oaViLsb = old_oaHqLsb + 2; //82;
    static constexpr uint16_t old_oaVqLsb = old_oaViLsb + 2; //84;
    static constexpr uint16_t old_txK = old_oaVqLsb + 2;   //86; // 4bytes //154
    static constexpr uint16_t old_txB = old_txK + 4;       //90; // 4bytes
    static constexpr uint16_t old_rxK = old_txB + 4;       //94; // 4bytes
    static constexpr uint16_t old_rxB = old_rxK + 4;       //98; // 4bytes
    static constexpr uint16_t old_vccK = old_rxB + 4;      //102; // 4bytes
    static constexpr uint16_t old_vccB = old_vccK + 4;     //106; // 4bytes
    static constexpr uint16_t old_tempK = old_vccB + 4;    //110; // 4bytes
    static constexpr uint16_t old_tempB = old_tempK + 4;   //114; // 4bytes
    static constexpr uint16_t old_tempSrc = old_tempB + 4; 
    static constexpr uint16_t old_lpwrTempK = old_tempSrc + 4;   // 122 4bytes
    static constexpr uint16_t old_lpwrTempB = old_lpwrTempK + 4; // 126 4bytes
    static constexpr uint16_t old_x6Param = old_lpwrTempB + 4; // 130 4bytes
    static constexpr uint16_t old_x6Pow = old_x6Param + 4;     // 134 1byte
    static constexpr uint16_t old_x5Param = old_x6Pow + 1;     // 135 4bytes
    static constexpr uint16_t old_x5Pow = old_x5Param + 4;     // 139 1byte
    static constexpr uint16_t old_x4Param = old_x5Pow + 1;     // 140 4bytes
    static constexpr uint16_t old_x4Pow = old_x4Param + 4;     // 144 1byte
    static constexpr uint16_t old_x3Param = old_x4Pow + 1;     // 145 4bytes
    static constexpr uint16_t old_x3Pow = old_x3Param + 4;     // 149 1byte
    static constexpr uint16_t old_x2Param = old_x3Pow + 1;     // 150 4bytes;
    static constexpr uint16_t old_x2Pow = old_x2Param + 4;     // 154 1byte
    static constexpr uint16_t old_x1Param = old_x2Pow + 1;     // 155 4bytes
    static constexpr uint16_t old_x1Pow = old_x1Param + 4;     // 159 1bytes
    static constexpr uint16_t old_x0Param = old_x1Pow + 1;     // 160 4bytes
    static constexpr uint16_t old_x0Pow = old_x0Param + 4;     // 164 1byte
    static constexpr uint16_t old_piX3Param = old_x0Pow + 1;   // 165 4byte
    static constexpr uint16_t old_piX3Pow = old_piX3Param + 4; // 169 1byte
    static constexpr uint16_t old_piX2Param = old_piX3Pow + 1; // 170 4byte
    static constexpr uint16_t old_piX2Pow = old_piX2Param + 4; // 174 1byte
    static constexpr uint16_t old_piX1Param = old_piX2Pow + 1; // 175 4byte
    static constexpr uint16_t old_piX1Pow = old_piX1Param + 4; // 179 1byte
    static constexpr uint16_t old_piX0Param = old_piX1Pow + 1; // 180 4byte
    static constexpr uint16_t old_piX0Pow = old_piX0Param + 4; // 184 1byte
    static constexpr uint16_t old_txPowerTargetDefaultVoa = old_piX0Pow + 1;      // 185 1byte
    static constexpr uint16_t old_txDefaultMsb = old_txPowerTargetDefaultVoa + 1; // 186 1byte
    static constexpr uint16_t old_rxLosSrc = old_txDefaultMsb + 1;  // 187
    static constexpr uint16_t old_rxLosAssert = old_rxLosSrc + 4; // 191
    static constexpr uint16_t old_rxLosDeassert = old_rxLosAssert + 4; // 195
    static constexpr uint16_t old_txPowerTarget = old_rxLosDeassert + 4; // 199
    static constexpr uint16_t old_txPowerVoaTarget = old_txPowerTarget + 4; // no use
    static constexpr uint16_t old_vb_x_k = old_txPowerVoaTarget + 2;
    static constexpr uint16_t old_vb_x_b = old_vb_x_k + 4; 
    static constexpr uint16_t old_vb_y_k = old_vb_x_b + 4;
    static constexpr uint16_t old_vb_y_b = old_vb_y_k + 4;
    static constexpr uint16_t old_rx_voa = old_vb_y_b + 4;
    static constexpr uint16_t old_vga = old_rx_voa + 2;
    static constexpr uint16_t old_itla_default_power = old_vga + 4;
    static constexpr uint16_t old_dsp_vdd = old_itla_default_power + 4;
    static constexpr uint16_t old_dsp_use_channel_1 = old_dsp_vdd + 2;
    static constexpr uint16_t old_dsp_use_channel_2 = old_dsp_use_channel_1 + 1;
    static constexpr uint16_t old_dsp_mode = old_dsp_use_channel_2 + 1;

    static constexpr uint16_t old_default_ph_xi_dac = old_dsp_mode + 1;
    static constexpr uint16_t old_default_ph_xq_dac = old_default_ph_xi_dac + 4;
    static constexpr uint16_t old_default_ph_xp_dac = old_default_ph_xq_dac + 4;
    static constexpr uint16_t old_default_ph_yi_dac = old_default_ph_xp_dac + 4;
    static constexpr uint16_t old_default_ph_yq_dac = old_default_ph_yi_dac + 4;
    static constexpr uint16_t old_default_ph_yp_dac = old_default_ph_yq_dac + 4;
    static constexpr uint16_t old_default_peak_detector_0 = old_default_ph_yp_dac + 4;
    static constexpr uint16_t old_default_peak_detector_1 = old_default_peak_detector_0 + 2;
    static constexpr uint16_t old_default_peak_detector_2 = old_default_peak_detector_1 + 2;
    static constexpr uint16_t old_default_peak_detector_3 = old_default_peak_detector_2 + 2;
    static constexpr uint16_t old_txPowerTargetDefaultVoa_K = old_default_peak_detector_3 + 2;
    // end
#endif

    /**
     * @brief erase given sector.
     *
     * After calling this command the client must call wip() until it returns false.
     *
     * @param index, sector index, 0 based.
     * @return true, erase successfully.
     * @return false, failed.
     */
    bool erase_sector(U32 index);

    /**
     * @brief program data into FLASH.
     *
     * the target FLASH space(block/sector/page) should have been erased before programmed.
     *
     * @param address, given address of FLASH;
     * @param data, given data;
     * @param count, given data length, in bytes.
     * @return U32, the byte number which had been successfully programmed.
     */
    U32 program(U32 address, const U8 *data, U32 count);

    /**
     * @brief read data from FLASH.
     *
     * @param address, given address of FLASH;
     * @param data, pointer to the read data buffer;
     * @param count, how many bytes to read;
     * @return U32, how many bytes read.
     */
    U32 read(U32 address, U8 *data, U32 count);
    U32 hsread(U32 address, U8 *data, U32 count);

    U32 cfg_table_read(U32 address, U8 *data, U32 count) {
        // read(CFG_TABLE_START_ADDR + address, data, count);
        read(address, data, count);
    }

    bool wip(void); //WIP(write in progress)
    void wait_wip(); //wait until wip()==false

    void id(U8 *);
    U8 status(void);
    U8 configuration(void);
    void configuration(U8);

    int tx(const uint8_t *, size_t);
    int rx(uint8_t *, size_t);
    int trx(const uint8_t *, size_t, uint8_t *, size_t);

    uint32_t get_fw_start_address();
    uint32_t get_fw_stored_address();
    bool erase_stored_fw_image(uint32_t siz);
    bool check_nvr_crc();

    uint32_t crc32(uint32_t start_addr, size_t len);

    S25FL064(mcu::spi::SPI_BasicMaster &, utils::rtos::mutex &, mcu::gpio::ID );
    ~S25FL064() = default;

    

  protected:
    enum class Fault {
        BAD_ADDRESS,
        WRITE_FAILED,
        WIP_TIMEOUT,
    };

    static constexpr U32 PAGE_MASK = 0xFF;
    static constexpr U32 MAXIMUM_PAGE_PROGRAM_PERIOD = 5;
    static constexpr U8 WRITE_ENABLE = 0x06;
    static constexpr U8 WRITE_DISABLE = 0x04;
    static constexpr U8 READ_IDENTIFICATION = 0x9F;
    static constexpr U8 READ_STATUS = 0x05;
    static constexpr U8 READ_CONFIGURATION = 0x05;
    static constexpr U8 WRITE_STATUS = 0x01;
    static constexpr U8 READ_DATA = 0x03;
    static constexpr U8 READ_DATA_FAST = 0x0B;
    static constexpr U8 PAGE_PROGRAM = 0x02;
    static constexpr U8 SECTOR_ERASE = 0x20;
    static constexpr U8 STATUS_WRITE_IN_PROGRESS = 1 << 0;
    static constexpr U8 STATUS_WRITE_ENABLED = 1 << 1;
    ///< enable write of FLASH
    void enable_write(void);

    void mark(Fault);

    ///< Only write the amount of data that will fit on the page contained by the
    ///< given address. Return the number bytes actually programmed.
    U32 program_page(U32 address, const U8 *data, U32 count);

    U32 _faults;

    ///< All commands begin with a token. Some require a big endian 24-bit
    ///< address.
    struct Preamble {
        union {
            U8 bytes[sizeof(U32)];
            U32 word;
        } tx, rx;
    } _preamble;

  private:
    mcu::spi::SPI_BasicMaster &_spi;
    utils::rtos::mutex &_mutex;
    mcu::gpio::Pin _cs;

};


} // namespace flash
} // namespace bd

extern bd::flash::S25FL064 s25fl064;
