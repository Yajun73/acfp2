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

DDM_GLOBAL ddm_global;

DDM_MCU_FLASH_COMMON *ddm_mcu_flash_common_ptr = (DDM_MCU_FLASH_COMMON*)mcu::flash::FLASH::CONFIG_TABLE_COMMON_ADDR_ON_MCU; // mcu_flash_cfg
DDM_MCU_FLASH_OTHER *ddm_mcu_flash_other_ptr = (DDM_MCU_FLASH_OTHER*)mcu::flash::FLASH::CONFIG_TABLE_OTHER_ADDR_ON_MCU; // mcu_flash_cfg

#if 0    
//14 bit adc table, need to translate to 16bit table(multiply 4)
// const uint16_t temp_table[] = {16194,16049,15902,15751,15596,15438,15278,15114,14947,14777,//-10 ~ -1
//                                14604,//0
//                                14429,14251,14071,13889,13704,13518,13330,13140,12949,12756,// 1-10
//                                12563,12368,12173,11977,11781,11584,11388,11191,10995,10799,//11-20
//                                10603,10409,10215,10022,9830,9640,9451,9264,9078,8894,//21-30
//                                8712,8531,8353,8177,8003,7832,7663,7496,7332,7170,//31-40
//                                7011,6854,6700,6549,6400,6254,6111,5970,5832,5697,//41-50
//                                5565,5435,5308,5183,5061,4942,4825,4711,4599,4490,//51-60
//                                4384,4280,4178,4078,3981,3886,3794,3704,3615,3529,//61-70
//                                3445,3364,3284,3206,3130,3056,2984,2913,2844,2778,//71-80
//                                2712,2649,2587,2526,2467,2410,2354,2300,2247,2195,//81-90
//                                2144,2095,2047,2001,1955,1911,1868,1826,1785,1745};//91-100

//14 bit adc table, need to translate to 16bit table(multiply 4)
const uint16_t temp_table[] = {13495, 13374, 13251, 13125, 12997, 12865, 12731, 12595, 12455, 12314, //-10 ~ -1
                               12170,                                                                //0
                               12024, 11876, 11726, 11574, 11420, 11265, 11108, 10950, 10791, 10630, // 1-10
                               10469, 10307, 10144, 9981, 9817, 9654, 9490, 9326, 9162, 8999,        //11-20
                               8836, 8674, 8512, 8352, 8192, 8033, 7876, 7720, 7565, 7412,           //21-30
                               7260, 7110, 6961, 6814, 6670, 6527, 6386, 6247, 6110, 5975,           //31-40
                               5842, 5712, 5584, 5457, 5333, 5212, 5092, 4975, 4860, 4748,           //41-50
                               4637, 4529, 4423, 4319, 4218, 4118, 4021, 3926, 3833, 3742,           //51-60
                               3653, 3566, 3481, 3399, 3318, 3239, 3162, 3086, 3013, 2941,           //61-70
                               2871, 2803, 2736, 2672, 2608, 2546, 2486, 2428, 2370, 2315,           //71-80
                               2260, 2207, 2156, 2105, 2056, 2008, 1962, 1916, 1872, 1829,           //81-90
                               1787, 1746, 1706, 1667, 1629, 1592, 1556, 1521, 1487, 1454};          //91-100

float DDM::tempCal(uint16_t tempAdc) {
    int i = 0;
    if (tempAdc > (temp_table[i] * 4)) { //14 bit adc table, need to translate to 16bit table(multiply 4)
        return -10.0;
    }
    float temp;
    while (i < 110) {
        if ((tempAdc <= (temp_table[i] * 4)) && (tempAdc >= (temp_table[i + 1] * 4))) { //14 bit adc table, need to translate to 16bit table(multiply 4)
            temp = -10.0 + i + (((temp_table[i] * 4) - float(tempAdc)) / ((temp_table[i] * 4) - (temp_table[i + 1] * 4)));
            return temp;
        }
        i++;
    }
    return 100.0;
}
#endif

float DDM::get_voa_by_target(float x_dbm) {
    auto output = txPowerTargetDefaultVoa_K * (x_dbm - txPowerTarget_static) + txPowerTargetDefaultVoa;
    if (output < 0.0f) {
        output = 0.0f;
    } else if (output > 7.0f) {
        output = 7.0f;
    }
    return output;
}

float DDM::getDDMTxPower() {
    app::vio::AIN tx_adc(app::vio::AIN::ID::TX_MPD_DC_ADC);
    auto dbm = txK * tx_adc.dval() + txB;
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
    float dbm = rxK * rx_adc.dval() + rxB; //  unit: dbm
    if (dbm < rxLosAssert - 2) {
        return -40.0f;
    }
    return dbm;
}

float DDM::getDDMVcc() {
    app::vio::AIN mon_3v3(app::vio::AIN::ID::MCU1INTERNAL_IOVDD0);
    return (float)(vccK * float(mon_3v3.dval()) + vccB); // unit: V
}

float DDM::getDDMCaseTemperature() {
    float temperature, floatValue;
    if (0 == tempSrc) { // Case Temp
        app::vio::AIN case_temp(app::vio::AIN::ID::CASE_THM_ADC);
        temperature = case_temp.aval();
    } else if (1 == tempSrc) { // PCB Temp
        app::vio::AIN pcb_temp(app::vio::AIN::ID::PCB_TEMP_ADC);
        temperature = pcb_temp.aval();
    }

    if (task_fsm.is_txOffOrAbove()) {
        floatValue = tempK * temperature + tempB;
    } else {
        floatValue = 1.0f * temperature + 0.0;
    }
    return floatValue;

    // constexpr float TEMP_POINT = 40.f;
    // constexpr float TEMP_SLOPE = 0.39305f;
    // floatValue = tempK * temperature + tempB;
    // if (floatValue < TEMP_POINT && !DDMCaseTemperatureIsAdjusted) {
    //     floatValue += (TEMP_POINT - floatValue) * TEMP_SLOPE;
    // } else {
    //     DDMCaseTemperatureIsAdjusted = true;
    // }
    // return floatValue;
}

void DDM::checkCaseTemperature(float temp) {
    static uint8_t retry_time = 0;
    if (ddm_global.temp_protect_enable != 1)
        return;
    if (temp > ddm_global.max_module_case_temp) {
        retry_time++;
    #if HAS_LOGGER
        logger.log_HTP(app::msa::FAULT_CASE_TEMP, retry_time, temp);
    #endif
        if (retry_time > 3) {
            utils::debug::write_log("case temp ot,%d,%d", (int)(temp), (int)ddm_global.max_module_case_temp);
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_CASE_TEMP, 0xB024, app::msa::FAULT_CASE_TEMP, 1, false);
            task_fsm.goto_fault();
        }
    } else {
        retry_time = 0;
    }
}

void DDM::checkLaserTemperature(float temp) {
    static uint8_t retry_time = 0;
    if (ddm_global.temp_protect_enable != 1)
        return;
    if (temp > ddm_global.max_laser_case_temp) {
        retry_time++;
    #if HAS_LOGGER
        logger.log_HTP(app::msa::FAULT_LASER_TEMP, retry_time, temp);
    #endif
        if (retry_time > 3) {
            utils::debug::write_log("laser temp ot,%d,%d", (int)(temp), (int)ddm_global.max_laser_case_temp);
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

    sys_msa.internal_write(0x900E, (int16_t)(rsp->temperature_id_0 / 4.f * 256.f));
    sys_msa.internal_write(0x900F, (int16_t)(rsp->temperature_id_1 / 4.f * 256.f));
    sys_msa.internal_write(0x9010, (int16_t)(rsp->temperature_id_2 / 4.f * 256.f));
    sys_msa.internal_write(0x9011, (int16_t)(rsp->temperature_id_3 / 4.f * 256.f));

    sys_msa.internal_write(0x9090, (int16_t)(rsp->temperature_id_0 * 256 / 4));
    sys_msa.internal_write(0x9091, (int16_t)(rsp->temperature_id_1 * 256 / 4));
    sys_msa.internal_write(0x9092, (int16_t)(rsp->temperature_id_2 * 256 / 4));
    sys_msa.internal_write(0x9093, (int16_t)(rsp->temperature_id_3 * 256 / 4));

    static uint8_t retry_time = 0;
    if (ddm_global.temp_protect_enable != 1) {
        return;
    }
    
    float temp = app::ddm::DDM::getSignFloat(rsp->temperature_id_1, 11, 2); // use temperature_id_1 LRX
    if (temp > ddm_global.max_dsp_junction_temp) {
        retry_time++;
    #if HAS_LOGGER
        logger.log_HTP(app::msa::FAULT_DSP_JUN_TEMP, retry_time, temp);
    #endif
        if (retry_time > 3) {
            utils::debug::write_log("dsp junc,%x,%d,%d", rsp->temperature_id_1, (int)(temp * 100), (int)ddm_global.max_dsp_junction_temp * 100);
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
    if (sys_ddm.dsp_mode == ec::dsp::dsp_mode::DSP_MODE_400ZR)
        return;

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
        uint8_t dual = sys_ddm.htx_mapping[framers[i]];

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
}

#if HAS_ETHERNET
void DDM::getEthernetAlarms() {
    IPHI_GetEthernetAlarms_rsp_t _poll_slow_buf;
    IPHI_GetEthernetAlarms_rsp_t *ethernet_alarms_rsp;
    if (!dsp_canopus.isReady()) {
        return;
    }

    uint8_t signal_type = app::msa::MSA::detect_signal_type();
    if (signal_type == IPHI_SIGNAL_TYPE_ST_100GEBA ||  signal_type == IPHI_SIGNAL_TYPE_ST_100GEBJSR || signal_type == IPHI_SIGNAL_TYPE_ST_100GEBJLR) {
        for (int i = 0; i < 4; i++) {
            if ((ec::dsp::dsp_mode::DSP_MODE_200G_QPSK == sys_ddm.dsp_mode) || (sys_ddm.dsp_mode == ec::dsp::dsp_mode::DSP_MODE_16QAM_PS)) {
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

    if (signal_type == IPHI_SIGNAL_TYPE_ST_400GE) {
        ethernet_alarms_rsp = dsp_canopus.GetEthernetAlarms(IPHI_FRAMER_CHANNEL_FRAMER_X00GE, 1, (IPHI_GetEthernetAlarms_rsp_t *)&_poll_slow_buf); // Ingress
        if (ethernet_alarms_rsp != NULL) {
            sys_msa.internal_write_bit(0x90BA, 0, ethernet_alarms_rsp->pcs_align_status_n ? 1 : 0);
            sys_msa.internal_write_bit(0x90BA, 1, ethernet_alarms_rsp->pcs_lf_detected ? 1 : 0);
            sys_msa.internal_write_bit(0x90BA, 2, ethernet_alarms_rsp->pcs_rf_detected ? 1 : 0);
            sys_msa.internal_write_bit(0x90BA, 3, ethernet_alarms_rsp->pcs_hi_ber ? 1 : 0);
            sys_msa.internal_write_bit(0x90BA, 4, ethernet_alarms_rsp->pcs_hi_ser ? 1 : 0);
        }
        ethernet_alarms_rsp = dsp_canopus.GetEthernetAlarms(IPHI_FRAMER_CHANNEL_FRAMER_X00GE, 2, (IPHI_GetEthernetAlarms_rsp_t *)&_poll_slow_buf); // Engress
        if (ethernet_alarms_rsp != NULL) {
            sys_msa.internal_write_bit(0x90BA, 5, ethernet_alarms_rsp->pcs_align_status_n ? 1 : 0);
            sys_msa.internal_write_bit(0x90BA, 6, ethernet_alarms_rsp->pcs_lf_detected ? 1 : 0);
            sys_msa.internal_write_bit(0x90BA, 7, ethernet_alarms_rsp->pcs_rf_detected ? 1 : 0);
            sys_msa.internal_write_bit(0x90BA, 8, ethernet_alarms_rsp->pcs_hi_ber ? 1 : 0);
            sys_msa.internal_write_bit(0x90BA, 9, ethernet_alarms_rsp->pcs_hi_ser ? 1 : 0);
        }
    }    
}
#endif

void DDM::get_dsp_ism_status() {
    uint32_t value;
    IPHI_ReadRegister_rsp_t _poll_slow_buf;
    IPHI_ReadRegister_rsp_t *rsp;
    if (!dsp_canopus.isReady()) {
        return;
    }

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
        siopDbm = x6Param * pow(10, (double)x6Pow) * pow((double)vol, 6.0) +
                  x5Param * pow(10, (double)x5Pow) * pow((double)vol, 5.0) +
                  x4Param * pow(10, (double)x4Pow) * pow((double)vol, 4.0) +
                  x3Param * pow(10, (double)x3Pow) * pow((double)vol, 3.0) +
                  x2Param * pow(10, (double)x2Pow) * pow((double)vol, 2.0) +
                  x1Param * pow(10, (double)x1Pow) * pow((double)vol, 1.0) +
                  x0Param * pow(10, (double)x0Pow);
        // utils::debug::printf("tiaGainXI=%x, siopDbm=%10.4f, vol=%10.4f\n", tiaGainXI, siopDbm, vol);
    } else {
        return -40;
        // return -40 * 100;
        // app::vio::AIN icr_pi_xi(app::vio::AIN::ID::PI_XI);
        // uint16_t x = icr_pi_xi.dval();
        // vol = icr_pi_xi.aval(); //(x / 4095.0) * 3.0;
        // siopDbm = piX3Param * pow(10, (double)piX3Pow) * pow((double)vol, 3.0) +
        //           piX2Param * pow(10, (double)piX2Pow) * pow((double)vol, 2.0) +
        //           piX1Param * pow(10, (double)piX1Pow) * pow((double)vol, 1.0) +
        //           piX0Param * pow(10, (double)piX0Pow);
        // utils::debug::printf("pi_xi, tiaGainXI=%x, dval=%x, siopDbm=%10.4f, vol=%10.4f\n", tiaGainXI, x, siopDbm, vol);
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

#if HAS_OSNR_CALIBRATION
float DDM::linear_n(float *x, float *y, float input, uint16_t len) {
    float output;
    int i;
    if (input < x[len-1]) //min: x[len-1]
        // output = y[len-1]; //method 1
        output = y[len-1] + (y[len-1] - y[len-2]) * (input - x[len-1]) / (x[len-1] - x[len-2]); //method 2
    else if (input > x[0]) // max: x[0]
        // output = y[0];  //method 1
        output = y[0] + (y[0] - y[1]) * (input - x[0]) / (x[0] - x[1]); //method 2
    else {
        for (i = 0; i < len-1; i++) {
            if (x[i] >= input && x[i + 1] <= input) {
                output = y[i + 1] + (y[i] - y[i + 1]) * (input - x[i + 1]) / (x[i] - x[i + 1]);
                break;
            }
        }
    }
    return output;
}

float DDM::get_min_osnr() {
    float min_osnr = 13.5;
    if (ec::dsp::dsp_mode::DSP_MODE_200G_QPSK == sys_ddm.dsp_mode) {
        min_osnr = 13.5;
    } else if (ec::dsp::dsp_mode::DSP_MODE_16QAM_PS == sys_ddm.dsp_mode) {
        min_osnr = 15.5;
    } else if (ec::dsp::dsp_mode::DSP_MODE_400G_16QAM == sys_ddm.dsp_mode) {
        min_osnr = 21.5;
    } else if (ec::dsp::dsp_mode::DSP_MODE_400G_16QAM_PS == sys_ddm.dsp_mode) {
        min_osnr = 19.7;
    }
    return min_osnr;
}

float DDM::OSNR_calc() {
    if (0xff != app::msa::MSA::read_sub(0x9007, app::msa::MSA::REG_TYPE::VENDOR_PRIVATE)) {
        // debug_printf("dsp unlocked\n");
        return 0;
    }
    if (sys_ddm.ddm_OSNR_CalibNum() == -1) { // invalid config params
        return -1;
    }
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
//    debug_printf("mseValue: %.5f\n", mseValue);
//    debug_printf("siopValue: %.5f\n", siopValue);
    float osnr_arr[4];
    float siop_arr[4];
    for(uint8_t i = 0; i < sys_ddm.ddm_OSNR_CalibNum(); i++) {
        siop_arr[i] =   sys_ddm.ddm_OSNR_SIOP(i);
        osnr_arr[i] =   sys_ddm.ddm_OSNR_xPARAM(i,4)* pow((double)mseValue, 4.0) +
                        sys_ddm.ddm_OSNR_xPARAM(i,3)* pow((double)mseValue, 3.0) +
                        sys_ddm.ddm_OSNR_xPARAM(i,2)* pow((double)mseValue, 2.0) +
                        sys_ddm.ddm_OSNR_xPARAM(i,1)* pow((double)mseValue, 1.0) +
                        sys_ddm.ddm_OSNR_xPARAM(i,0);
    }

    osnr_Value = linear_n(siop_arr, osnr_arr, siopValue, sys_ddm.ddm_OSNR_CalibNum());
    //ADD osnr range(min and max) 
    if (osnr_Value < get_min_osnr()) osnr_Value = get_min_osnr();
    if (osnr_Value > 35) osnr_Value = 35;
    return osnr_Value;
}
#endif //end of #if HAS_OSNR_CALIBRATION

void DDM::erase_mcu_rom(bool clear_common) {
    uint32_t addr = clear_common ? 0x3E000 : 0x3F000;
    for (int i = 0; i < 2; i++) {
        while (FeeSta() & 0x01);
        FeePErs(addr + i * 2048);
        while (FeeSta() & 0x01);
    }    
}

void DDM::move_nvr_common_to_mcu_rom() {
    erase_mcu_rom(true); // clear nvr and common
    uint64_t temp;
    if (sys_msa.nvrDownloaded) {
        for (int i = 0; i < 64; i++) { // 0x200 = 64 * 8 bytes
            s25fl064.read(bd::flash::S25FL064::NVR_DATA_ADDR + i * 8, (uint8_t *)&temp, 8);
            FeeWr(mcu::flash::FLASH::NVR_ADDR_ON_MCU + i * 8, temp);
            while (FeeSta() & 0x01);
        }
    }

    if (sys_ddm.cfgTableDownloaded) {
        for (int i = 0; i < 512; i++) { // 4k = 512 * 8 bytes
            s25fl064.read(bd::flash::S25FL064::CFG_START_ADDR_COMMON + i * 8, (uint8_t *)&temp, 8); // old is CFG_TABLE_START_ADDR
            FeeWr(mcu::flash::FLASH::CONFIG_TABLE_COMMON_ADDR_ON_MCU + i * 8, temp);
            while (FeeSta() & 0x01);
            if (i * 8 > sizeof(DDM_MCU_FLASH_COMMON)) break;
        }
#ifdef DEBUG
        utils::debug::printf("common sheet size=%d\n", sizeof(DDM_MCU_FLASH_COMMON));
#endif
    }
}

void DDM::move_other_to_mcu_rom() {
    erase_mcu_rom(false); // clear other param
    uint64_t temp;
    uint32_t startAddr = getStartAddr();
    if (sys_ddm.cfgTableDownloaded) {
        for (int i = 0; i < 512; i++) { // 4k = 512 * 8 bytes
            s25fl064.read(startAddr + i * 8, (uint8_t *)&temp, 8);
            FeeWr(mcu::flash::FLASH::CONFIG_TABLE_OTHER_ADDR_ON_MCU + i * 8, temp);
            while (FeeSta() & 0x01);
            if (i * 8 > sizeof(DDM_MCU_FLASH_OTHER)) break;
        }
#ifdef DEBUG
        utils::debug::printf("other sheet size=%d\n", sizeof(DDM_MCU_FLASH_OTHER));
#endif
        sys_msa.internal_write(0x9276, ddm_other_RAW(SIOP_High_Alarm));  // siop high alarm threshold      
        sys_msa.internal_write(0x9277, ddm_other_RAW(SIOP_High_Warning));  // siop high warning threshold      
        sys_msa.internal_write(0x9278, ddm_other_RAW(SIOP_Low_Warning));  // siop low warning threshold      
        sys_msa.internal_write(0x9279, ddm_other_RAW(SIOP_Low_Alarm));  // siop low alarm threshold    

        sys_msa.internal_write(0x9068, ddm_other_RAW(siop_att.SIOP_TARGET));  // siop rxvoa target      
    }
}

#if HAS_EQ_BALANCE
void DDM::calc_eq_xy(int32_t frequency, float *y, float *x) {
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
}
#endif

DDM::DDM() {

#if HAS_HARDCODE_HIGH_TERPERATURE_PROTECTION  
    ddm_global.temp_protect_enable = 1;
    ddm_global.max_dsp_junction_temp = 100;            
    ddm_global.max_laser_case_temp = 82;            
    ddm_global.max_module_case_temp = 77;            
#endif

    uint8_t flag;
    s25fl064.read(bd::flash::S25FL064::NVR_DATA_FLAG, &flag, 1);
    sys_msa.nvrDownloaded = 0x5a == flag;

    s25fl064.read(bd::flash::S25FL064::CFG_TABLE_DATA_FLAG, &flag, 1);
    sys_ddm.cfgTableDownloaded = 0x5a == flag;

    if (is_hitless) {
        move_nvr_common_to_mcu_rom();
        move_other_to_mcu_rom();
        return;
    }
    rxLosEn = true;
    magic_version = DDM_MAGIC_VERSION;

    // uint8_t flag;
    // s25fl064.read(bd::flash::S25FL064::CFG_TABLE_DATA_FLAG, &flag, 1);
    // cfgTableDownloaded = 0x5a == flag ? true : false;

    if (isSingleConfig()) {
#if HAS_OLD_CONFIG_TABLE        
        InitializeOld();
        avs_ratio = sys_ddm.dsp_mode == ec::dsp::dsp_mode::DSP_MODE_200G_QPSK ? 35 : 60;
#else
        utils::debug::write_log("old config");                
#endif        
    } else {
        initializeCommon();
        initializeOther(true);
        initializeGlobal();        
    }
    // module_hardware_is_modified();
}

void DDM::initializeGlobal() {
    memset((void *)&ddm_global, 0, sizeof(ddm_global));

#if HAS_HARDCODE_HIGH_TERPERATURE_PROTECTION  
    ddm_global.temp_protect_enable = 1;
    ddm_global.max_dsp_junction_temp = 100;            
    ddm_global.max_laser_case_temp = 82;            
    ddm_global.max_module_case_temp = 77;            
#endif

    if (isSingleConfig())
        return;
    uint32_t startAddr = bd::flash::S25FL064::CFG_START_ADDR_COMMON;

    ddm_global.dsp_version_id = getConfigInt<uint8_t>(startAddr, bd::flash::S25FL064::dsp_version_id, 1, 1, 0x1);

#if !HAS_HARDCODE_HIGH_TERPERATURE_PROTECTION    
    ddm_global.temp_protect_enable = getConfigInt<uint8_t>(startAddr, bd::flash::S25FL064::temp_protect_enable, 1, 1, 0);
    ddm_global.max_dsp_junction_temp = getConfigFloat(startAddr, bd::flash::S25FL064::max_dsp_junction_temp, 2, 100, (float)105.0f);
    ddm_global.max_laser_case_temp = getConfigFloat(startAddr, bd::flash::S25FL064::max_laser_case_temp, 2, 100, (float)85.0f);
    ddm_global.max_module_case_temp = getConfigFloat(startAddr, bd::flash::S25FL064::max_module_case_temp, 2, 100, (float)80.0f);
    if (ddm_global.temp_protect_enable == 0xff)
        ddm_global.temp_protect_enable = 0;
    if (ddm_global.max_dsp_junction_temp < 10 || ddm_global.max_dsp_junction_temp > 250)
        ddm_global.max_dsp_junction_temp = 105;
    if (ddm_global.max_laser_case_temp < 10 || ddm_global.max_laser_case_temp > 250)
        ddm_global.max_laser_case_temp = 85;
    if (ddm_global.max_module_case_temp < 10 || ddm_global.max_module_case_temp > 250)
        ddm_global.max_module_case_temp = 80;
#endif      

    sys_msa.internal_write_bit(0x90B7, 2, dsp_is_S02() ? 1 : 0);
}

bool DDM::isSingleConfig() {
    uint32_t startAddr = bd::flash::S25FL064::CFG_START_ADDR_COMMON;
    crc32_common = getConfigInt<uint32_t>(startAddr, bd::flash::S25FL064::crc32_common, 4, 1, 0xffffffff);
    // cfg_version = getConfigInt<uint32_t>(startAddr, bd::flash::S25FL064::cfg_version, 4, 1, 0xffffffff);
    return crc32_common == 0xffffffff;
}

template <typename T, typename U>
constexpr size_t offsetOf(U T::*member) {
    return (char *)&((T *)nullptr->*member) - (char *)nullptr;
}

const DDM_PARAM common_params[] = {
    {DDM_FLD(bd::flash::S25FL064::crc32_common, &DDM::crc32_common, 0, 4, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::cfg_version, &DDM::cfg_version, 0, 4, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::txK, &DDM::txK, 0, 4, IS_FLOAT, 7), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::txB, &DDM::txB, 0, 4, IS_FLOAT, 7), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::rxK, &DDM::rxK, 0, 4, IS_FLOAT, 7), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::rxB, &DDM::rxB, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::vccK, &DDM::vccK, 0, 4, IS_FLOAT, 7), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::vccB, &DDM::vccB, 0, 4, IS_FLOAT, 5), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::tempK, &DDM::tempK, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::tempB, &DDM::tempB, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::lpwrTempK, &DDM::lpwrTempK, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::lpwrTempB, &DDM::lpwrTempB, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::tempSrc, &DDM::tempSrc, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::x6Param, &DDM::x6Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::x5Param, &DDM::x5Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::x4Param, &DDM::x4Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::x3Param, &DDM::x3Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::x2Param, &DDM::x2Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::x1Param, &DDM::x1Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::x0Param, &DDM::x0Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::piX3Param, &DDM::piX3Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::piX2Param, &DDM::piX2Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::piX1Param, &DDM::piX1Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::piX0Param, &DDM::piX0Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::x6Pow, &DDM::x6Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::x5Pow, &DDM::x5Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::x4Pow, &DDM::x4Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::x3Pow, &DDM::x3Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::x2Pow, &DDM::x2Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::x1Pow, &DDM::x1Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::x0Pow, &DDM::x0Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::piX3Pow, &DDM::piX3Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::piX2Pow, &DDM::piX2Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::piX1Pow, &DDM::piX1Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::piX0Pow, &DDM::piX0Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::dsp_mode, &DDM::dsp_mode, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::rxLosSrc, &DDM::rxLosSrc, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::rxLosAssert, &DDM::rxLosAssert, 0, 4, IS_FLOAT, 4), -33.0f},
    {DDM_FLD(bd::flash::S25FL064::rxLosDeassert, &DDM::rxLosDeassert, 0, 4, IS_FLOAT, 4), -30.0f},

    // on-demand
    {DDM_FLD(bd::flash::S25FL064::coefficients_0, &DDM::host_ingress_filter_coefficients, 0, 2, IS_INT, 0), -50},       //host_ingress_filter_coefficients[0][0]
    {DDM_FLD(bd::flash::S25FL064::coefficients_1, &DDM::host_ingress_filter_coefficients, 1, 2, IS_INT, 0), 700},       //host_ingress_filter_coefficients[0][1]
    {DDM_FLD(bd::flash::S25FL064::coefficients_2, &DDM::host_ingress_filter_coefficients, 2, 2, IS_INT, 0), 50},        //host_ingress_filter_coefficients[0][2]
    {DDM_FLD(bd::flash::S25FL064::low_eye, &DDM::low_eye, 0, 2, IS_INT, 0), 1000},                                      //low_eye[0]
    {DDM_FLD(bd::flash::S25FL064::high_eye, &DDM::high_eye, 0, 2, IS_INT, 0), 2000},                                    //high_eye[0]
    {DDM_FLD(bd::flash::S25FL064::coefficients_0 + 10, &DDM::host_ingress_filter_coefficients, 3, 2, IS_INT, 0), -50},  //host_ingress_filter_coefficients[1][0]
    {DDM_FLD(bd::flash::S25FL064::coefficients_1 + 10, &DDM::host_ingress_filter_coefficients, 4, 2, IS_INT, 0), 700},  //host_ingress_filter_coefficients[1][1]
    {DDM_FLD(bd::flash::S25FL064::coefficients_2 + 10, &DDM::host_ingress_filter_coefficients, 5, 2, IS_INT, 0), 50},   //host_ingress_filter_coefficients[1][2]
    {DDM_FLD(bd::flash::S25FL064::low_eye + 10, &DDM::low_eye, 1, 2, IS_INT, 0), 1000},                                 //low_eye[1]
    {DDM_FLD(bd::flash::S25FL064::high_eye + 10, &DDM::high_eye, 1, 2, IS_INT, 0), 2000},                               //high_eye[1]
    {DDM_FLD(bd::flash::S25FL064::coefficients_0 + 20, &DDM::host_ingress_filter_coefficients, 6, 2, IS_INT, 0), -50},  //host_ingress_filter_coefficients[2][0]
    {DDM_FLD(bd::flash::S25FL064::coefficients_1 + 20, &DDM::host_ingress_filter_coefficients, 7, 2, IS_INT, 0), 700},  //host_ingress_filter_coefficients[2][1]
    {DDM_FLD(bd::flash::S25FL064::coefficients_2 + 20, &DDM::host_ingress_filter_coefficients, 8, 2, IS_INT, 0), 50},   //host_ingress_filter_coefficients[2][2]
    {DDM_FLD(bd::flash::S25FL064::low_eye + 20, &DDM::low_eye, 2, 2, IS_INT, 0), 1000},                                 //low_eye[2]
    {DDM_FLD(bd::flash::S25FL064::high_eye + 20, &DDM::high_eye, 2, 2, IS_INT, 0), 2000},                               //high_eye[2]
    {DDM_FLD(bd::flash::S25FL064::coefficients_0 + 30, &DDM::host_ingress_filter_coefficients, 9, 2, IS_INT, 0), -50},  //host_ingress_filter_coefficients[3][0]
    {DDM_FLD(bd::flash::S25FL064::coefficients_1 + 30, &DDM::host_ingress_filter_coefficients, 10, 2, IS_INT, 0), 700}, //host_ingress_filter_coefficients[3][1]
    {DDM_FLD(bd::flash::S25FL064::coefficients_2 + 30, &DDM::host_ingress_filter_coefficients, 11, 2, IS_INT, 0), 50},  //host_ingress_filter_coefficients[3][2]
    {DDM_FLD(bd::flash::S25FL064::low_eye + 30, &DDM::low_eye, 3, 2, IS_INT, 0), 1000},                                 //low_eye[3]
    {DDM_FLD(bd::flash::S25FL064::high_eye + 30, &DDM::high_eye, 3, 2, IS_INT, 0), 2000},                               //high_eye[3]
    {DDM_FLD(bd::flash::S25FL064::coefficients_0 + 40, &DDM::host_ingress_filter_coefficients, 12, 2, IS_INT, 0), -50}, //host_ingress_filter_coefficients[4][0]
    {DDM_FLD(bd::flash::S25FL064::coefficients_1 + 40, &DDM::host_ingress_filter_coefficients, 13, 2, IS_INT, 0), 700}, //host_ingress_filter_coefficients[4][1]
    {DDM_FLD(bd::flash::S25FL064::coefficients_2 + 40, &DDM::host_ingress_filter_coefficients, 14, 2, IS_INT, 0), 50},  //host_ingress_filter_coefficients[4][2]
    {DDM_FLD(bd::flash::S25FL064::low_eye + 40, &DDM::low_eye, 4, 2, IS_INT, 0), 1000},                                 //low_eye[4]
    {DDM_FLD(bd::flash::S25FL064::high_eye + 40, &DDM::high_eye, 4, 2, IS_INT, 0), 2000},                               //high_eye[4]
    {DDM_FLD(bd::flash::S25FL064::coefficients_0 + 50, &DDM::host_ingress_filter_coefficients, 15, 2, IS_INT, 0), -50}, //host_ingress_filter_coefficients[5][0]
    {DDM_FLD(bd::flash::S25FL064::coefficients_1 + 50, &DDM::host_ingress_filter_coefficients, 16, 2, IS_INT, 0), 700}, //host_ingress_filter_coefficients[5][1]
    {DDM_FLD(bd::flash::S25FL064::coefficients_2 + 50, &DDM::host_ingress_filter_coefficients, 17, 2, IS_INT, 0), 50},  //host_ingress_filter_coefficients[5][2]
    {DDM_FLD(bd::flash::S25FL064::low_eye + 50, &DDM::low_eye, 5, 2, IS_INT, 0), 1000},                                 //low_eye[5]
    {DDM_FLD(bd::flash::S25FL064::high_eye + 50, &DDM::high_eye, 5, 2, IS_INT, 0), 2000},                               //high_eye[5]
    {DDM_FLD(bd::flash::S25FL064::coefficients_0 + 60, &DDM::host_ingress_filter_coefficients, 18, 2, IS_INT, 0), -50}, //host_ingress_filter_coefficients[6][0]
    {DDM_FLD(bd::flash::S25FL064::coefficients_1 + 60, &DDM::host_ingress_filter_coefficients, 19, 2, IS_INT, 0), 700}, //host_ingress_filter_coefficients[6][1]
    {DDM_FLD(bd::flash::S25FL064::coefficients_2 + 60, &DDM::host_ingress_filter_coefficients, 20, 2, IS_INT, 0), 50},  //host_ingress_filter_coefficients[6][2]
    {DDM_FLD(bd::flash::S25FL064::low_eye + 60, &DDM::low_eye, 6, 2, IS_INT, 0), 1000},                                 //low_eye[6]
    {DDM_FLD(bd::flash::S25FL064::high_eye + 60, &DDM::high_eye, 6, 2, IS_INT, 0), 2000},                               //high_eye[6]
    {DDM_FLD(bd::flash::S25FL064::coefficients_0 + 70, &DDM::host_ingress_filter_coefficients, 21, 2, IS_INT, 0), -50}, //host_ingress_filter_coefficients[7][0]
    {DDM_FLD(bd::flash::S25FL064::coefficients_1 + 70, &DDM::host_ingress_filter_coefficients, 22, 2, IS_INT, 0), 700}, //host_ingress_filter_coefficients[7][1]
    {DDM_FLD(bd::flash::S25FL064::coefficients_2 + 70, &DDM::host_ingress_filter_coefficients, 23, 2, IS_INT, 0), 50},  //host_ingress_filter_coefficients[7][2]
    {DDM_FLD(bd::flash::S25FL064::low_eye + 70, &DDM::low_eye, 7, 2, IS_INT, 0), 1000},                                 //low_eye[7]
    {DDM_FLD(bd::flash::S25FL064::high_eye + 70, &DDM::high_eye, 7, 2, IS_INT, 0), 2000},                               //high_eye[7]

#if TRACE_TONE_EN
    {DDM_FLD(bd::flash::S25FL064::trace_tone_enable, &DDM::trace_tone_enable, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::mi_control_mode_sel, &DDM::mi_control_mode_sel, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::mi_control_loop_enable, &DDM::mi_control_loop_enable, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::mi_target, &DDM::mi_target, 0, 1, IS_INT, 0), 5},
    {DDM_FLD(bd::flash::S25FL064::mi_target_error, &DDM::mi_target_error, 0, 1, IS_INT, 0), 5},
#endif    
};

void DDM::initializeCommon() {
    // utils::debug::printf("DDM::initializeCommon\n");
    uint32_t startAddr = bd::flash::S25FL064::CFG_START_ADDR_COMMON;
    load_from_cfg(startAddr, common_params, sizeof(common_params) / sizeof(DDM_PARAM));
    dsp_mode = dsp_mode > 0xf ? 0 : dsp_mode;
    
    move_nvr_common_to_mcu_rom();
}

const DDM_PARAM other_params[] = {
    {DDM_FLD(bd::flash::S25FL064::crc32_other, &DDM::crc32_other, 0, 4, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::hrx_mapping_0, &DDM::hrx_mapping, 0, 1, IS_INT, 0), 1}, // hrx_mapping[0]
    {DDM_FLD(bd::flash::S25FL064::hrx_mapping_1, &DDM::hrx_mapping, 1, 1, IS_INT, 0), 0}, // hrx_mapping[1]
    {DDM_FLD(bd::flash::S25FL064::hrx_mapping_2, &DDM::hrx_mapping, 2, 1, IS_INT, 0), 2}, // hrx_mapping[2]
    {DDM_FLD(bd::flash::S25FL064::hrx_mapping_3, &DDM::hrx_mapping, 3, 1, IS_INT, 0), 3}, // hrx_mapping[3]
    {DDM_FLD(bd::flash::S25FL064::htx_mapping_0, &DDM::htx_mapping, 0, 1, IS_INT, 0), 1},
    {DDM_FLD(bd::flash::S25FL064::htx_mapping_1, &DDM::htx_mapping, 1, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::htx_mapping_2, &DDM::htx_mapping, 2, 1, IS_INT, 0), 2},
    {DDM_FLD(bd::flash::S25FL064::htx_mapping_3, &DDM::htx_mapping, 3, 1, IS_INT, 0), 3},
    {DDM_FLD(bd::flash::S25FL064::path, &DDM::path, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::line_fec, &DDM::line_fec, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::pilot_symbol_separation, &DDM::pilot_symbol_separation, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::line_shaping, &DDM::line_shaping, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::line_modulation, &DDM::line_modulation, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::bcd_mode, &DDM::bcd_mode, 0, 4, IS_INT, 0), 17000},
    {DDM_FLD(bd::flash::S25FL064::ltx_osr, &DDM::ltx_osr, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::lrx_osr, &DDM::lrx_osr, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::reference_clock, &DDM::reference_clock, 0, 4, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::signal_type_0, &DDM::signal_type, 0, 1, IS_INT, 0), 0}, // signal_type[0]
    {DDM_FLD(bd::flash::S25FL064::signal_type_1, &DDM::signal_type, 1, 1, IS_INT, 0), 0}, // signal_type[1]
    {DDM_FLD(bd::flash::S25FL064::signal_type_2, &DDM::signal_type, 2, 1, IS_INT, 0), 0}, // signal_type[2]
    {DDM_FLD(bd::flash::S25FL064::signal_type_3, &DDM::signal_type, 3, 1, IS_INT, 0), 0}, // signal_type[3]
    {DDM_FLD(bd::flash::S25FL064::line_mapping_0, &DDM::line_mapping, 0, 1, IS_INT, 0), 0}, // line_mapping[0]
    {DDM_FLD(bd::flash::S25FL064::line_mapping_1, &DDM::line_mapping, 1, 1, IS_INT, 0), 0}, // line_mapping[1]
    {DDM_FLD(bd::flash::S25FL064::line_mapping_2, &DDM::line_mapping, 2, 1, IS_INT, 0), 0}, // line_mapping[2]
    {DDM_FLD(bd::flash::S25FL064::line_mapping_3, &DDM::line_mapping, 3, 1, IS_INT, 0), 0}, // line_mapping[3]
    {DDM_FLD(bd::flash::S25FL064::host_modulation, &DDM::host_modulation, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::lane0_hi_roll_off_factor, &DDM::roll_off_factor, 0, 1, IS_INT, 0), 0},                    //roll_off_factor[0]
    {DDM_FLD(bd::flash::S25FL064::lane0_hi_pulse_shaping_filter, &DDM::pulse_shaping_filter, 0, 1, IS_INT, 0), 0},          //pulse_shaping_filter[0]
    {DDM_FLD(bd::flash::S25FL064::lane1_hq_roll_off_factor, &DDM::roll_off_factor, 1, 1, IS_INT, 0), 0},                    //roll_off_factor[1]
    {DDM_FLD(bd::flash::S25FL064::lane1_hq_pulse_shaping_filter, &DDM::pulse_shaping_filter, 1, 1, IS_INT, 0), 0},          //pulse_shaping_filter[1]
    {DDM_FLD(bd::flash::S25FL064::lane2_vi_roll_off_factor, &DDM::roll_off_factor, 2, 1, IS_INT, 0), 0},                    //roll_off_factor[2]
    {DDM_FLD(bd::flash::S25FL064::lane2_vi_pulse_shaping_filter, &DDM::pulse_shaping_filter, 2, 1, IS_INT, 0), 0},          //pulse_shaping_filter[2]
    {DDM_FLD(bd::flash::S25FL064::lane3_vq_roll_off_factor, &DDM::roll_off_factor, 3, 1, IS_INT, 0), 0},                    //roll_off_factor[3]
    {DDM_FLD(bd::flash::S25FL064::lane3_vq_pulse_shaping_filter, &DDM::pulse_shaping_filter, 3, 1, IS_INT, 0), 0},          //pulse_shaping_filter[3]
    {DDM_FLD(bd::flash::S25FL064::lane0_hi_amplitude, &DDM::amplitude, 0, 2, IS_INT, 0), 0},                                //amplitude[0]
    {DDM_FLD(bd::flash::S25FL064::lane1_hq_amplitude, &DDM::amplitude, 1, 2, IS_INT, 0), 0},                                //amplitude[1]
    {DDM_FLD(bd::flash::S25FL064::lane2_vi_amplitude, &DDM::amplitude, 2, 2, IS_INT, 0), 0},                                //amplitude[2]
    {DDM_FLD(bd::flash::S25FL064::lane3_vq_amplitude, &DDM::amplitude, 3, 2, IS_INT, 0), 0},                                //amplitude[3]
    {DDM_FLD(bd::flash::S25FL064::lane0_hi_skew, &DDM::skew, 0, 2, IS_INT, 0), 0},                                          //skew[0]
    {DDM_FLD(bd::flash::S25FL064::lane1_hq_skew, &DDM::skew, 1, 2, IS_INT, 0), 0},                                          //skew[1]
    {DDM_FLD(bd::flash::S25FL064::lane2_vi_skew, &DDM::skew, 2, 2, IS_INT, 0), 0},                                          //skew[2]
    {DDM_FLD(bd::flash::S25FL064::lane3_vq_skew, &DDM::skew, 3, 2, IS_INT, 0), 0},                                          //skew[3]
    {DDM_FLD(bd::flash::S25FL064::lane0_hi_enable, &DDM::high_sr_pre_emphasis_enable, 0, 1, IS_INT, 0), 0},                 //high_sr_pre_emphasis_enable[0]
    {DDM_FLD(bd::flash::S25FL064::lane0_hi_coefficients_28, &DDM::high_sr_pre_emphasis_coefficients, 0, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[0][0]
    {DDM_FLD(bd::flash::S25FL064::lane0_hi_coefficients_29, &DDM::high_sr_pre_emphasis_coefficients, 1, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[0][1]
    {DDM_FLD(bd::flash::S25FL064::lane0_hi_coefficients_30, &DDM::high_sr_pre_emphasis_coefficients, 2, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[0][2]
    {DDM_FLD(bd::flash::S25FL064::lane1_hq_enable, &DDM::high_sr_pre_emphasis_enable, 1, 1, IS_INT, 0), 0},                 //high_sr_pre_emphasis_enable[1]
    {DDM_FLD(bd::flash::S25FL064::lane1_hq_coefficients_28, &DDM::high_sr_pre_emphasis_coefficients, 7, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[1][0]
    {DDM_FLD(bd::flash::S25FL064::lane1_hq_coefficients_29, &DDM::high_sr_pre_emphasis_coefficients, 8, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[1][1]
    {DDM_FLD(bd::flash::S25FL064::lane1_hq_coefficients_30, &DDM::high_sr_pre_emphasis_coefficients, 9, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[1][2]
    {DDM_FLD(bd::flash::S25FL064::lane2_vi_enable, &DDM::high_sr_pre_emphasis_enable, 2, 1, IS_INT, 0), 0},                 //high_sr_pre_emphasis_enable[2]
    {DDM_FLD(bd::flash::S25FL064::lane2_vi_coefficients_28, &DDM::high_sr_pre_emphasis_coefficients, 14, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[2][0]
    {DDM_FLD(bd::flash::S25FL064::lane2_vi_coefficients_29, &DDM::high_sr_pre_emphasis_coefficients, 15, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[2][1]
    {DDM_FLD(bd::flash::S25FL064::lane2_vi_coefficients_30, &DDM::high_sr_pre_emphasis_coefficients, 16, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[2][2]
    {DDM_FLD(bd::flash::S25FL064::lane3_vq_enable, &DDM::high_sr_pre_emphasis_enable, 3, 1, IS_INT, 0), 0},                 //high_sr_pre_emphasis_enable[3]
    {DDM_FLD(bd::flash::S25FL064::lane3_vq_coefficients_28, &DDM::high_sr_pre_emphasis_coefficients, 21, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[3][0]
    {DDM_FLD(bd::flash::S25FL064::lane3_vq_coefficients_29, &DDM::high_sr_pre_emphasis_coefficients, 22, 1, IS_INT, 0), 0}, //high_sr_pre_emphasis_coefficients[3][1]
    {DDM_FLD(bd::flash::S25FL064::lane3_vq_coefficients_30, &DDM::high_sr_pre_emphasis_coefficients, 23, 1, IS_INT, 0), 0}, //high_sr_pre_emphasis_coefficients[3][2]
    {DDM_FLD(bd::flash::S25FL064::polarization_h_skew_phase_i, &DDM::polarization_h_skew_phase_i, 0, 2, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::polarization_v_skew_phase_i, &DDM::polarization_v_skew_phase_i, 0, 2, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::host_ingress_lane_polarity, &DDM::host_ingress_lane_polarity, 0, 1, IS_INT, 0), 0x99},
    {DDM_FLD(bd::flash::S25FL064::deleted_coefficients_0, &DDM::deleted_host_ingress_filter_coefficients, 0, 2, IS_INT, 0), -50}, //deleted_host_ingress_filter_coefficients[0]
    {DDM_FLD(bd::flash::S25FL064::deleted_coefficients_1, &DDM::deleted_host_ingress_filter_coefficients, 1, 2, IS_INT, 0), 700}, //deleted_host_ingress_filter_coefficients[1]
    {DDM_FLD(bd::flash::S25FL064::deleted_coefficients_2, &DDM::deleted_host_ingress_filter_coefficients, 2, 2, IS_INT, 0), 50},  //deleted_host_ingress_filter_coefficients[2]
    {DDM_FLD(bd::flash::S25FL064::deleted_low_eye, &DDM::deleted_low_eye, 0, 2, IS_INT, 0), 1000},                                //deleted_low_eye
    {DDM_FLD(bd::flash::S25FL064::deleted_high_eye, &DDM::deleted_high_eye, 0, 2, IS_INT, 0), 2000},                              //deleted_high_eye
    {DDM_FLD(bd::flash::S25FL064::tecTargetTempLsb, &DDM::tecTargetTempLsb, 0, 2, IS_FLOAT, 2), 52.0f},
    {DDM_FLD(bd::flash::S25FL064::vGain1Lsb, &DDM::vGain, 0, 2, IS_INT, 0), 120}, //vGain[0]
    {DDM_FLD(bd::flash::S25FL064::vGain2Lsb, &DDM::vGain, 1, 2, IS_INT, 0), 120}, //vGain[1]
    {DDM_FLD(bd::flash::S25FL064::vGain3Lsb, &DDM::vGain, 2, 2, IS_INT, 0), 120}, //vGain[2]
    {DDM_FLD(bd::flash::S25FL064::vGain4Lsb, &DDM::vGain, 3, 2, IS_INT, 0), 120}, //vGain[3]
    {DDM_FLD(bd::flash::S25FL064::vPeak1Lsb, &DDM::vPeak, 0, 2, IS_INT, 0), 0},   //vPeak[0]
    {DDM_FLD(bd::flash::S25FL064::vPeak2Lsb, &DDM::vPeak, 1, 2, IS_INT, 0), 0},   //vPeak[1]
    {DDM_FLD(bd::flash::S25FL064::vPeak3Lsb, &DDM::vPeak, 2, 2, IS_INT, 0), 0},   //vPeak[2]
    {DDM_FLD(bd::flash::S25FL064::vPeak4Lsb, &DDM::vPeak, 3, 2, IS_INT, 0), 0},   //vPeak[3]
    {DDM_FLD(bd::flash::S25FL064::vBxLsb, &DDM::VBx, 0, 2, IS_FLOAT, 2), 8.5f},
    {DDM_FLD(bd::flash::S25FL064::vByLsb, &DDM::VBy, 0, 2, IS_FLOAT, 2), 8.5f},
    {DDM_FLD(bd::flash::S25FL064::eqxLsb, &DDM::EQx, 0, 2, IS_FLOAT, 2), 8.5f},
    {DDM_FLD(bd::flash::S25FL064::eqyLsb, &DDM::EQy, 0, 2, IS_FLOAT, 2), 8.5f},
    {DDM_FLD(bd::flash::S25FL064::vDrLsb, &DDM::VDr, 0, 2, IS_FLOAT, 2), 4.5f},
    {DDM_FLD(bd::flash::S25FL064::oaHiLsb, &DDM::oaHiLsb, 0, 2, IS_FLOAT, 2), 0.8f},
    {DDM_FLD(bd::flash::S25FL064::oaHqLsb, &DDM::oaHqLsb, 0, 2, IS_FLOAT, 2), 0.8f},
    {DDM_FLD(bd::flash::S25FL064::oaViLsb, &DDM::oaViLsb, 0, 2, IS_FLOAT, 2), 0.8f},
    {DDM_FLD(bd::flash::S25FL064::oaVqLsb, &DDM::oaVqLsb, 0, 2, IS_FLOAT, 2), 0.8f},
    {DDM_FLD(bd::flash::S25FL064::txPowerTargetDefaultVoa, &DDM::txPowerTargetDefaultVoa, 0, 2, IS_FLOAT, 3), 6.5f},
    {DDM_FLD(bd::flash::S25FL064::txPowerTarget, &DDM::txPowerTarget, 0, 4, IS_FLOAT, 4), -9.0f},
    {DDM_FLD(bd::flash::S25FL064::txPowerVoaTarget, &DDM::txPowerVoaTarget, 0, 2, IS_INT, 0), 0x412}, // no use
    {DDM_FLD(bd::flash::S25FL064::vb_x_k, &DDM::vb_x_k, 0, 4, IS_FLOAT, 6), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::vb_x_b, &DDM::vb_x_b, 0, 4, IS_FLOAT, 4), 8.5f},
    {DDM_FLD(bd::flash::S25FL064::vb_y_k, &DDM::vb_y_k, 0, 4, IS_FLOAT, 6), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::vb_y_b, &DDM::vb_y_b, 0, 4, IS_FLOAT, 4), 8.5f},
    {DDM_FLD(bd::flash::S25FL064::rx_voa, &DDM::rx_voa, 0, 2, IS_FLOAT, 2), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::vga, &DDM::vga, 0, 4, IS_FLOAT, 2), 1200.0f},
    {DDM_FLD(bd::flash::S25FL064::itla_default_power, &DDM::itla_default_power, 0, 4, IS_FLOAT, 2), 17.0f},
    {DDM_FLD(bd::flash::S25FL064::dsp_vdd, &DDM::dsp_vdd, 0, 2, IS_INT, 0), 2380},
    {DDM_FLD(bd::flash::S25FL064::dsp_use_channel_1, &DDM::dsp_use_channel_1, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::dsp_use_channel_2, &DDM::dsp_use_channel_2, 0, 1, IS_INT, 0), 2},
    {DDM_FLD(bd::flash::S25FL064::default_ph_xi_dac, &DDM::default_ph_xi_dac, 0, 4, IS_FLOAT, 4), 2.0f},
    {DDM_FLD(bd::flash::S25FL064::default_ph_xq_dac, &DDM::default_ph_xq_dac, 0, 4, IS_FLOAT, 4), 2.0f},
    {DDM_FLD(bd::flash::S25FL064::default_ph_xp_dac, &DDM::default_ph_xp_dac, 0, 4, IS_FLOAT, 4), 2.0f},
    {DDM_FLD(bd::flash::S25FL064::default_ph_yi_dac, &DDM::default_ph_yi_dac, 0, 4, IS_FLOAT, 4), 2.0f},
    {DDM_FLD(bd::flash::S25FL064::default_ph_yq_dac, &DDM::default_ph_yq_dac, 0, 4, IS_FLOAT, 4), 2.0f},
    {DDM_FLD(bd::flash::S25FL064::default_ph_yp_dac, &DDM::default_ph_yp_dac, 0, 4, IS_FLOAT, 4), 2.0f},
    {DDM_FLD(bd::flash::S25FL064::default_peak_detector_0, &DDM::default_peak_detector, 0, 2, IS_INT, 0), 0}, // default_peak_detector[0]
    {DDM_FLD(bd::flash::S25FL064::default_peak_detector_1, &DDM::default_peak_detector, 1, 2, IS_INT, 0), 0}, // default_peak_detector[0]
    {DDM_FLD(bd::flash::S25FL064::default_peak_detector_2, &DDM::default_peak_detector, 2, 2, IS_INT, 0), 0}, // default_peak_detector[0]
    {DDM_FLD(bd::flash::S25FL064::default_peak_detector_3, &DDM::default_peak_detector, 3, 2, IS_INT, 0), 0}, // default_peak_detector[0]
    {DDM_FLD(bd::flash::S25FL064::txPowerTargetDefaultVoa_K, &DDM::txPowerTargetDefaultVoa_K, 0, 4, IS_FLOAT, 4), -0.1261},
    {DDM_FLD(bd::flash::S25FL064::avs_ratio, &DDM::avs_ratio, 0, 1, IS_INT, 0), 60},
#if TRACE_TONE_EN    
    {DDM_FLD(bd::flash::S25FL064::mi_coefficient_k_5, &DDM::mi_coefficient_k_5, 0, 4, IS_FLOAT, 4), 0.5471},
    {DDM_FLD(bd::flash::S25FL064::mi_coefficient_b_5, &DDM::mi_coefficient_b_5, 0, 4, IS_FLOAT, 4), 0.02},
    {DDM_FLD(bd::flash::S25FL064::mi_coefficient_k_10, &DDM::mi_coefficient_k_10, 0, 4, IS_FLOAT, 4), 0.5339},
    {DDM_FLD(bd::flash::S25FL064::mi_coefficient_b_10, &DDM::mi_coefficient_b_10, 0, 4, IS_FLOAT, 4), 0.04},
#endif    
};

uint32_t DDM::getStartAddr() {
    uint32_t startAddr;
    if (dsp_mode == ec::dsp::dsp_mode::DSP_MODE_16QAM_PS) {
        startAddr = bd::flash::S25FL064::CFG_START_ADDR_16QAM_PS;
    } else if (dsp_mode == ec::dsp::dsp_mode::DSP_MODE_200G_QPSK) {
        startAddr = bd::flash::S25FL064::CFG_START_ADDR_200G_QPSK;
    } else {
        startAddr = bd::flash::S25FL064::CFG_START_ADDR_200G_QPSK;
    }
    return startAddr;
}

void DDM::initializeOther(bool overwrite_all) {
    uint32_t startAddr = getStartAddr();
    load_from_cfg(startAddr, other_params, sizeof(other_params) / sizeof(DDM_PARAM));
    move_other_to_mcu_rom();

#if HAS_DYNAMIC_CONFIG
    uint32_t dynamic_bcd_mode = sys_msa.read_dynamic_config_item(bd::flash::S25FL064::MSA_DYNAMIC_CONFIG_ITEM_BCD_MODE_OFFSET, bd::flash::S25FL064::MSA_DYNAMIC_CONFIG_ITEM_BCD_MODE_LEN);
    if (dynamic_bcd_mode != 0xffffffff) {
        bcd_mode = dynamic_bcd_mode;
    }
#endif            

    if (0xff == hrx_mapping[0] && 0xff == hrx_mapping[1] && 0xff == hrx_mapping[2] && 0xff == hrx_mapping[3]) {
        hrx_mapping[0] = 1;
        hrx_mapping[1] = 0;
        hrx_mapping[2] = 2;
        hrx_mapping[3] = 3;
        htx_mapping[0] = 1;
        htx_mapping[1] = 0;
        htx_mapping[2] = 2;
        htx_mapping[3] = 3;
    }
    for (int i = 0; i < 4; i++) {
        if (signal_type[i]) {
            if (signal_type[i] == CANOPUS_IPHI_SIGNAL_TYPE_ST_OTL) {
                line_mapping[i] = CANOPUS_IPHI_LINE_MAPPING_GMP_CP;
            } else if (signal_type[i] == CANOPUS_IPHI_SIGNAL_TYPE_ST_FLEXO) {
                line_mapping[i] = CANOPUS_IPHI_LINE_MAPPING_GMP_P;
            } 
        }
    }
    if (0xff == host_ingress_lane_polarity)
        host_ingress_lane_polarity = 0x99;

    if (0xffff == deleted_host_ingress_filter_coefficients[0] && 0xffff == deleted_host_ingress_filter_coefficients[1] && 0xffff == deleted_host_ingress_filter_coefficients[2]) {
        deleted_host_ingress_filter_coefficients[0] = -50;
        deleted_host_ingress_filter_coefficients[1] = 700;
        deleted_host_ingress_filter_coefficients[2] = 50;
    }
    if (0xffff == deleted_low_eye)
        deleted_low_eye = 1000;
    if (0xffff == deleted_high_eye)
        deleted_high_eye = 2000;

    // on-demand begin
    if (low_eye[7] == 0xffff && high_eye[7] == 0xffff) {
        for (uint8_t lane = 0; lane < 8; lane++) {
            host_ingress_filter_coefficients[lane][0] = deleted_host_ingress_filter_coefficients[0];
            host_ingress_filter_coefficients[lane][1] = deleted_host_ingress_filter_coefficients[1];
            host_ingress_filter_coefficients[lane][2] = deleted_host_ingress_filter_coefficients[2];
            low_eye[lane] = deleted_low_eye;
            high_eye[lane] = deleted_high_eye;
        }
    }
    for (uint8_t lane = 0; lane < 8; lane++) {
        if (low_eye[lane] < 500 || low_eye[lane] > 1500) {
            low_eye[lane] = 1000;
        }
        if (high_eye[lane] < 1500 || high_eye[lane] > 2500) {
            high_eye[lane] = 2000;
        }
    }
    for (uint8_t lane = 0; lane < 4; lane++) {
        high_sr_pre_emphasis_coefficients[lane][3] = 0; 
        high_sr_pre_emphasis_coefficients[lane][4] = 0;
        high_sr_pre_emphasis_coefficients[lane][5] = 0;
        high_sr_pre_emphasis_coefficients[lane][6] = 0;
    }
    // on-demand end

    if (tecTargetTempLsb < 0.01f)
        tecTargetTempLsb = (float)52.0f;

    if (0xffff == vGain[0] && 0xffff == vGain[1] && 0xffff == vGain[2] && 0xffff == vGain[3]) {
        vGain[0] = 120;
        vGain[1] = 120;
        vGain[2] = 120;
        vGain[3] = 120;
    }

    if (txPowerTargetDefaultVoa < 0.0001f) {
        txPowerTargetDefaultVoa = 6.5f;
    }
    txPowerTarget_static = txPowerTarget;
    if (0 >= itla_default_power)
        itla_default_power = 17.0f;

    if (0 == dsp_vdd)
        dsp_vdd = 2380;
    dsp_vdd = dsp_vdd > 2867  ? 2380 : dsp_vdd; //2662->2867 max 0.65v->0.7v

    dsp_use_channel_1 = dsp_use_channel_1 > 3 ? 0 : dsp_use_channel_1;
    dsp_use_channel_2 = dsp_use_channel_2 > 3 ? 2 : dsp_use_channel_2;
    if (dsp_use_channel_1 == dsp_use_channel_2) {
        dsp_use_channel_1 = 0;
        dsp_use_channel_2 = 2;
    }

    default_ph_xi_dac = default_ph_xi_dac < 0 ? 2.0 : default_ph_xi_dac;
    if (0 == txPowerTargetDefaultVoa_K)
        txPowerTargetDefaultVoa_K = (float)-0.1261;

    if (avs_ratio == 0 || avs_ratio >= 250) {
        avs_ratio = sys_ddm.dsp_mode == ec::dsp::dsp_mode::DSP_MODE_200G_QPSK ? 35 : 60;
    }

    uint8_t lrx_agc_sig_ref_hi = getConfigInt(startAddr, bd::flash::S25FL064::lrx_agc_sig_ref_hi, 1, 1, (uint8_t)24);
    uint8_t lrx_agc_sig_ref_hq = getConfigInt(startAddr, bd::flash::S25FL064::lrx_agc_sig_ref_hq, 1, 1, (uint8_t)24);
    uint8_t lrx_agc_sig_ref_vi = getConfigInt(startAddr, bd::flash::S25FL064::lrx_agc_sig_ref_vi, 1, 1, (uint8_t)24);
    uint8_t lrx_agc_sig_ref_vq = getConfigInt(startAddr, bd::flash::S25FL064::lrx_agc_sig_ref_vq, 1, 1, (uint8_t)24);
    if (255 == lrx_agc_sig_ref_hi)
        lrx_agc_sig_ref_hi = 24;
    if (255 == lrx_agc_sig_ref_hq)
        lrx_agc_sig_ref_hq = 24;
    if (255 == lrx_agc_sig_ref_vi)
        lrx_agc_sig_ref_vi = 24;
    if (255 == lrx_agc_sig_ref_vq)
        lrx_agc_sig_ref_vq = 24;
    sys_msa.internal_write(0x9078, (lrx_agc_sig_ref_hq << 8) | lrx_agc_sig_ref_hi);
    sys_msa.internal_write(0x9079, (lrx_agc_sig_ref_vq << 8) | lrx_agc_sig_ref_vi);

    uint8_t lrx_los_sig_thres_hi = getConfigInt(startAddr, bd::flash::S25FL064::lrx_los_sig_thres_hi, 1, 1, (uint8_t)5);
    uint8_t lrx_los_sig_thres_hq = getConfigInt(startAddr, bd::flash::S25FL064::lrx_los_sig_thres_hq, 1, 1, (uint8_t)5);
    uint8_t lrx_los_sig_thres_vi = getConfigInt(startAddr, bd::flash::S25FL064::lrx_los_sig_thres_vi, 1, 1, (uint8_t)5);
    uint8_t lrx_los_sig_thres_vq = getConfigInt(startAddr, bd::flash::S25FL064::lrx_los_sig_thres_vq, 1, 1, (uint8_t)5);
    if (255 == lrx_los_sig_thres_hi)
        lrx_los_sig_thres_hi = 5;
    if (255 == lrx_los_sig_thres_hq)
        lrx_los_sig_thres_hq = 5;
    if (255 == lrx_los_sig_thres_vi)
        lrx_los_sig_thres_vi = 5;
    if (255 == lrx_los_sig_thres_vq)
        lrx_los_sig_thres_vq = 5;
    sys_msa.internal_write(0x907E, (lrx_los_sig_thres_hq << 8) | lrx_los_sig_thres_hi);
    sys_msa.internal_write(0x907F, (lrx_los_sig_thres_vq << 8) | lrx_los_sig_thres_vi);

    uint8_t new_x0Pow = getConfigInt<uint8_t>(startAddr, bd::flash::S25FL064::new_x0Pow, 1, 1, 0xff);
    uint8_t new_piX0Pow = getConfigInt<uint8_t>(startAddr, bd::flash::S25FL064::new_piX0Pow, 1, 1, 0xff);
    if (new_x0Pow != 0xff || new_piX0Pow != 0xff) {
        x6Param = getConfigFloat(startAddr, bd::flash::S25FL064::new_x6Param, 4, 10000, 0.0f);
        x5Param = getConfigFloat(startAddr, bd::flash::S25FL064::new_x5Param, 4, 10000, 0.0f);
        x4Param = getConfigFloat(startAddr, bd::flash::S25FL064::new_x4Param, 4, 10000, 0.0f);
        x3Param = getConfigFloat(startAddr, bd::flash::S25FL064::new_x3Param, 4, 10000, 0.0f);
        x2Param = getConfigFloat(startAddr, bd::flash::S25FL064::new_x2Param, 4, 10000, 0.0f);
        x1Param = getConfigFloat(startAddr, bd::flash::S25FL064::new_x1Param, 4, 10000, 0.0f);
        x0Param = getConfigFloat(startAddr, bd::flash::S25FL064::new_x0Param, 4, 10000, 0.0f);
        piX3Param = getConfigFloat(startAddr, bd::flash::S25FL064::new_piX3Param, 4, 10000, 0.0f);
        piX2Param = getConfigFloat(startAddr, bd::flash::S25FL064::new_piX2Param, 4, 10000, 0.0f);
        piX1Param = getConfigFloat(startAddr, bd::flash::S25FL064::new_piX1Param, 4, 10000, 0.0f);
        piX0Param = getConfigFloat(startAddr, bd::flash::S25FL064::new_piX0Param, 4, 10000, 0.0f);
        x6Pow = getConfigInt(startAddr, bd::flash::S25FL064::new_x6Pow, 1, 1, (uint8_t)0);
        x5Pow = getConfigInt(startAddr, bd::flash::S25FL064::new_x5Pow, 1, 1, (uint8_t)0);
        x4Pow = getConfigInt(startAddr, bd::flash::S25FL064::new_x4Pow, 1, 1, (uint8_t)0);
        x3Pow = getConfigInt(startAddr, bd::flash::S25FL064::new_x3Pow, 1, 1, (uint8_t)0);
        x2Pow = getConfigInt(startAddr, bd::flash::S25FL064::new_x2Pow, 1, 1, (uint8_t)0);
        x1Pow = getConfigInt(startAddr, bd::flash::S25FL064::new_x1Pow, 1, 1, (uint8_t)0);
        x0Pow = getConfigInt(startAddr, bd::flash::S25FL064::new_x0Pow, 1, 1, (uint8_t)0);
        piX3Pow = getConfigInt(startAddr, bd::flash::S25FL064::new_piX3Pow, 1, 1, (uint8_t)0);
        piX2Pow = getConfigInt(startAddr, bd::flash::S25FL064::new_piX2Pow, 1, 1, (uint8_t)0);
        piX1Pow = getConfigInt(startAddr, bd::flash::S25FL064::new_piX1Pow, 1, 1, (uint8_t)0);
        piX0Pow = getConfigInt(startAddr, bd::flash::S25FL064::new_piX0Pow, 1, 1, (uint8_t)0);
    }

    if (mi_control_mode_sel == 0xff && mi_target == 0xff) {
        trace_tone_enable = 0;
        mi_control_mode_sel = 1;
        mi_control_loop_enable = 0;
        mi_target = 5;
        mi_target_error = 5;
    }
    uint32_t b_5 = getConfigInt<uint32_t>(startAddr, bd::flash::S25FL064::mi_coefficient_b_5, 4, 1, 0xffffffff);
    if (b_5 == 0xffffffff) {
        // if (sys_ddm.dsp_mode == ec::dsp::dsp_mode::DSP_MODE_200G_QPSK || 
        //     sys_ddm.dsp_mode == ec::dsp::dsp_mode::DSP_MODE_16QAM_PS ||
        //     sys_ddm.dsp_mode == ec::dsp::dsp_mode::DSP_MODE_400G_16QAM) {
        //  }        
        mi_coefficient_k_5 = 0.5471f;
        mi_coefficient_b_5 = 0.02f;
        mi_coefficient_k_10 = 0.5339f;
        mi_coefficient_b_10 = 0.04f;
    }

    loadRegisterFromConfig(overwrite_all); // place at the end
}

bool DDM::dsp_is_S02() {
    return ddm_global.dsp_version_id == 2;
}

uint32_t DDM::ddm_pow10(uint8_t n) {
    uint32_t m = 1;
    for (uint8_t i = 0; i < n; i++) {
        m *= 10;
    }
    return m;
}

void DDM::load_from_cfg(const uint32_t startAddr, const DDM_PARAM *ddm_param, size_t len) {
    const DDM_PARAM *pcfg = ddm_param;
    for (int i = 0; i < len; i++) {
        uint16_t flash_offset = pcfg->fld >> 23;
        uint16_t mem_offset = pcfg->fld >> 11 & 0xfff;
        uint8_t bytes_len = (pcfg->fld >> 5 & 0x3) + 1;
        bool float_flag = pcfg->fld >> 4 & 0x1;
        uint8_t fixed_point = pcfg->fld >> 0 & 0xf;
        if (!float_flag) {
            switch (bytes_len) {
            case 4: {
                int v = getConfigInt(startAddr, flash_offset, bytes_len, ddm_pow10(fixed_point), (uint32_t)(pcfg->defaultValue));
                memcpy((void *)((char *)this + mem_offset), &v, sizeof(int));
            } break;
            case 2: {
                uint16_t tmp = getConfigInt<int16_t>(startAddr, flash_offset, bytes_len, ddm_pow10(fixed_point), pcfg->defaultValue);
                uint16_t v = getConfigInt(startAddr, flash_offset, bytes_len, ddm_pow10(fixed_point), (uint16_t)(pcfg->defaultValue));
                memcpy((void *)((char *)this + mem_offset), &v, sizeof(uint16_t));
            } break;
            case 1: {
                uint8_t v = getConfigInt(startAddr, flash_offset, bytes_len, ddm_pow10(fixed_point), (uint8_t)(pcfg->defaultValue));
                memcpy((void *)((char *)this + mem_offset), &v, sizeof(uint8_t));
            } break;
            }
        } else {
            auto v = getConfigFloat(startAddr, flash_offset, bytes_len, ddm_pow10(fixed_point), pcfg->defaultValue);
            memcpy((void *)((char *)this + mem_offset), &v, sizeof(int));
        }
        pcfg++;
    }
}

#if HAS_OLD_CONFIG_TABLE 
const DDM_PARAM other_params_old[] = {
    {DDM_FLD(bd::flash::S25FL064::old_txK, &DDM::txK, 0, 4, IS_FLOAT, 7), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_txB, &DDM::txB, 0, 4, IS_FLOAT, 7), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_rxK, &DDM::rxK, 0, 4, IS_FLOAT, 7), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_rxB, &DDM::rxB, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_vccK, &DDM::vccK, 0, 4, IS_FLOAT, 7), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_vccB, &DDM::vccB, 0, 4, IS_FLOAT, 5), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_tempK, &DDM::tempK, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_tempB, &DDM::tempB, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_lpwrTempK, &DDM::lpwrTempK, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_lpwrTempB, &DDM::lpwrTempB, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_tempSrc, &DDM::tempSrc, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_x6Param, &DDM::x6Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_x5Param, &DDM::x5Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_x4Param, &DDM::x4Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_x3Param, &DDM::x3Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_x2Param, &DDM::x2Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_x1Param, &DDM::x1Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_x0Param, &DDM::x0Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_piX3Param, &DDM::piX3Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_piX2Param, &DDM::piX2Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_piX1Param, &DDM::piX1Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_piX0Param, &DDM::piX0Param, 0, 4, IS_FLOAT, 4), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_x6Pow, &DDM::x6Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_x5Pow, &DDM::x5Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_x4Pow, &DDM::x4Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_x3Pow, &DDM::x3Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_x2Pow, &DDM::x2Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_x1Pow, &DDM::x1Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_x0Pow, &DDM::x0Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_piX3Pow, &DDM::piX3Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_piX2Pow, &DDM::piX2Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_piX1Pow, &DDM::piX1Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_piX0Pow, &DDM::piX0Pow, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_rxLosSrc, &DDM::rxLosSrc, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_rxLosAssert, &DDM::rxLosAssert, 0, 4, IS_FLOAT, 4), -33.0f},
    {DDM_FLD(bd::flash::S25FL064::old_rxLosDeassert, &DDM::rxLosDeassert, 0, 4, IS_FLOAT, 4), -30.0f},
    {DDM_FLD(bd::flash::S25FL064::old_txPowerTarget, &DDM::txPowerTarget, 0, 4, IS_FLOAT, 4), -9.0f},
    {DDM_FLD(bd::flash::S25FL064::old_txPowerVoaTarget, &DDM::txPowerVoaTarget, 0, 2, IS_INT, 0), 0x412}, // no use
    {DDM_FLD(bd::flash::S25FL064::old_hrx_mapping_0, &DDM::hrx_mapping, 0, 1, IS_INT, 0), 0},             // hrx_mapping[0]
    {DDM_FLD(bd::flash::S25FL064::old_hrx_mapping_1, &DDM::hrx_mapping, 1, 1, IS_INT, 0), 2},             // hrx_mapping[1]
    {DDM_FLD(bd::flash::S25FL064::old_hrx_mapping_2, &DDM::hrx_mapping, 2, 1, IS_INT, 0), 1},             // hrx_mapping[2]
    {DDM_FLD(bd::flash::S25FL064::old_hrx_mapping_3, &DDM::hrx_mapping, 3, 1, IS_INT, 0), 3},             // hrx_mapping[3]
    {DDM_FLD(bd::flash::S25FL064::old_htx_mapping_0, &DDM::htx_mapping, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_htx_mapping_1, &DDM::htx_mapping, 1, 1, IS_INT, 0), 2},
    {DDM_FLD(bd::flash::S25FL064::old_htx_mapping_2, &DDM::htx_mapping, 2, 1, IS_INT, 0), 1},
    {DDM_FLD(bd::flash::S25FL064::old_htx_mapping_3, &DDM::htx_mapping, 3, 1, IS_INT, 0), 3},
    {DDM_FLD(bd::flash::S25FL064::old_path, &DDM::path, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_line_fec, &DDM::line_fec, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_pilot_symbol_separation, &DDM::pilot_symbol_separation, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_line_shaping, &DDM::line_shaping, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_line_modulation, &DDM::line_modulation, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_bcd_mode, &DDM::bcd_mode, 0, 4, IS_INT, 0), 17000},
    {DDM_FLD(bd::flash::S25FL064::old_ltx_osr, &DDM::ltx_osr, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_lrx_osr, &DDM::lrx_osr, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_reference_clock, &DDM::reference_clock, 0, 4, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_signal_type_0, &DDM::signal_type, 0, 1, IS_INT, 0), 0}, // signal_type[0]
    {DDM_FLD(bd::flash::S25FL064::old_signal_type_1, &DDM::signal_type, 1, 1, IS_INT, 0), 0}, // signal_type[1]
    {DDM_FLD(bd::flash::S25FL064::old_signal_type_2, &DDM::signal_type, 2, 1, IS_INT, 0), 0}, // signal_type[2]
    {DDM_FLD(bd::flash::S25FL064::old_signal_type_3, &DDM::signal_type, 3, 1, IS_INT, 0), 0}, // signal_type[3]
    {DDM_FLD(bd::flash::S25FL064::old_host_modulation, &DDM::host_modulation, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_lane0_hi_roll_off_factor, &DDM::roll_off_factor, 0, 1, IS_INT, 0), 0},                    //roll_off_factor[0]
    {DDM_FLD(bd::flash::S25FL064::old_lane0_hi_pulse_shaping_filter, &DDM::pulse_shaping_filter, 0, 1, IS_INT, 0), 0},          //pulse_shaping_filter[0]
    {DDM_FLD(bd::flash::S25FL064::old_lane1_hq_roll_off_factor, &DDM::roll_off_factor, 1, 1, IS_INT, 0), 0},                    //roll_off_factor[1]
    {DDM_FLD(bd::flash::S25FL064::old_lane1_hq_pulse_shaping_filter, &DDM::pulse_shaping_filter, 1, 1, IS_INT, 0), 0},          //pulse_shaping_filter[1]
    {DDM_FLD(bd::flash::S25FL064::old_lane2_vi_roll_off_factor, &DDM::roll_off_factor, 2, 1, IS_INT, 0), 0},                    //roll_off_factor[2]
    {DDM_FLD(bd::flash::S25FL064::old_lane2_vi_pulse_shaping_filter, &DDM::pulse_shaping_filter, 2, 1, IS_INT, 0), 0},          //pulse_shaping_filter[2]
    {DDM_FLD(bd::flash::S25FL064::old_lane3_vq_roll_off_factor, &DDM::roll_off_factor, 3, 1, IS_INT, 0), 0},                    //roll_off_factor[3]
    {DDM_FLD(bd::flash::S25FL064::old_lane3_vq_pulse_shaping_filter, &DDM::pulse_shaping_filter, 3, 1, IS_INT, 0), 0},          //pulse_shaping_filter[3]
    {DDM_FLD(bd::flash::S25FL064::old_lane0_hi_amplitude, &DDM::amplitude, 0, 2, IS_INT, 0), 0},                                //amplitude[0]
    {DDM_FLD(bd::flash::S25FL064::old_lane1_hq_amplitude, &DDM::amplitude, 1, 2, IS_INT, 0), 0},                                //amplitude[1]
    {DDM_FLD(bd::flash::S25FL064::old_lane2_vi_amplitude, &DDM::amplitude, 2, 2, IS_INT, 0), 0},                                //amplitude[2]
    {DDM_FLD(bd::flash::S25FL064::old_lane3_vq_amplitude, &DDM::amplitude, 3, 2, IS_INT, 0), 0},                                //amplitude[3]
    {DDM_FLD(bd::flash::S25FL064::old_lane0_hi_skew, &DDM::skew, 0, 2, IS_INT, 0), 0},                                          //skew[0]
    {DDM_FLD(bd::flash::S25FL064::old_lane1_hq_skew, &DDM::skew, 1, 2, IS_INT, 0), 0},                                          //skew[1]
    {DDM_FLD(bd::flash::S25FL064::old_lane2_vi_skew, &DDM::skew, 2, 2, IS_INT, 0), 0},                                          //skew[2]
    {DDM_FLD(bd::flash::S25FL064::old_lane3_vq_skew, &DDM::skew, 3, 2, IS_INT, 0), 0},                                          //skew[3]
    {DDM_FLD(bd::flash::S25FL064::old_lane0_hi_enable, &DDM::high_sr_pre_emphasis_enable, 0, 1, IS_INT, 0), 0},                 //high_sr_pre_emphasis_enable[0]
    {DDM_FLD(bd::flash::S25FL064::old_lane0_hi_coefficients_28, &DDM::high_sr_pre_emphasis_coefficients, 0, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[0][0]
    {DDM_FLD(bd::flash::S25FL064::old_lane0_hi_coefficients_29, &DDM::high_sr_pre_emphasis_coefficients, 1, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[0][1]
    {DDM_FLD(bd::flash::S25FL064::old_lane0_hi_coefficients_30, &DDM::high_sr_pre_emphasis_coefficients, 2, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[0][2]
    {DDM_FLD(bd::flash::S25FL064::old_lane1_hq_enable, &DDM::high_sr_pre_emphasis_enable, 1, 1, IS_INT, 0), 0},                 //high_sr_pre_emphasis_enable[1]
    {DDM_FLD(bd::flash::S25FL064::old_lane1_hq_coefficients_28, &DDM::high_sr_pre_emphasis_coefficients, 7, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[1][0]
    {DDM_FLD(bd::flash::S25FL064::old_lane1_hq_coefficients_29, &DDM::high_sr_pre_emphasis_coefficients, 8, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[1][1]
    {DDM_FLD(bd::flash::S25FL064::old_lane1_hq_coefficients_30, &DDM::high_sr_pre_emphasis_coefficients, 9, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[1][2]
    {DDM_FLD(bd::flash::S25FL064::old_lane2_vi_enable, &DDM::high_sr_pre_emphasis_enable, 2, 1, IS_INT, 0), 0},                 //high_sr_pre_emphasis_enable[2]
    {DDM_FLD(bd::flash::S25FL064::old_lane2_vi_coefficients_28, &DDM::high_sr_pre_emphasis_coefficients, 14, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[1][0]
    {DDM_FLD(bd::flash::S25FL064::old_lane2_vi_coefficients_29, &DDM::high_sr_pre_emphasis_coefficients, 15, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[1][1]
    {DDM_FLD(bd::flash::S25FL064::old_lane2_vi_coefficients_30, &DDM::high_sr_pre_emphasis_coefficients, 16, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[1][2]
    {DDM_FLD(bd::flash::S25FL064::old_lane3_vq_enable, &DDM::high_sr_pre_emphasis_enable, 3, 1, IS_INT, 0), 0},                 //high_sr_pre_emphasis_enable[3]
    {DDM_FLD(bd::flash::S25FL064::old_lane3_vq_coefficients_28, &DDM::high_sr_pre_emphasis_coefficients, 21, 1, IS_INT, 0), 0},  //high_sr_pre_emphasis_coefficients[1][0]
    {DDM_FLD(bd::flash::S25FL064::old_lane3_vq_coefficients_29, &DDM::high_sr_pre_emphasis_coefficients, 22, 1, IS_INT, 0), 0}, //high_sr_pre_emphasis_coefficients[1][1]
    {DDM_FLD(bd::flash::S25FL064::old_lane3_vq_coefficients_30, &DDM::high_sr_pre_emphasis_coefficients, 23, 1, IS_INT, 0), 0}, //high_sr_pre_emphasis_coefficients[1][2]
    {DDM_FLD(bd::flash::S25FL064::old_polarization_h_skew_phase_i, &DDM::polarization_h_skew_phase_i, 0, 2, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_polarization_v_skew_phase_i, &DDM::polarization_v_skew_phase_i, 0, 2, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_host_ingress_lane_polarity, &DDM::host_ingress_lane_polarity, 0, 1, IS_INT, 0), 0x99},
    {DDM_FLD(bd::flash::S25FL064::old_vBxLsb, &DDM::VBx, 0, 2, IS_FLOAT, 2), 8.5f},
    {DDM_FLD(bd::flash::S25FL064::old_vByLsb, &DDM::VBy, 0, 2, IS_FLOAT, 2), 8.5f},
    {DDM_FLD(bd::flash::S25FL064::old_eqxLsb, &DDM::EQx, 0, 2, IS_FLOAT, 2), 8.5f},
    {DDM_FLD(bd::flash::S25FL064::old_eqyLsb, &DDM::EQy, 0, 2, IS_FLOAT, 2), 8.5f},
    {DDM_FLD(bd::flash::S25FL064::old_vDrLsb, &DDM::VDr, 0, 2, IS_FLOAT, 2), 4.5f},
    {DDM_FLD(bd::flash::S25FL064::old_tecTargetTempLsb, &DDM::tecTargetTempLsb, 0, 2, IS_FLOAT, 2), 52.0f},
    {DDM_FLD(bd::flash::S25FL064::old_vGain1Lsb, &DDM::vGain, 0, 2, IS_INT, 0), 120}, //vGain[0]
    {DDM_FLD(bd::flash::S25FL064::old_vGain2Lsb, &DDM::vGain, 1, 2, IS_INT, 0), 120}, //vGain[1]
    {DDM_FLD(bd::flash::S25FL064::old_vGain3Lsb, &DDM::vGain, 2, 2, IS_INT, 0), 120}, //vGain[2]
    {DDM_FLD(bd::flash::S25FL064::old_vGain4Lsb, &DDM::vGain, 3, 2, IS_INT, 0), 120}, //vGain[3]
    {DDM_FLD(bd::flash::S25FL064::old_vPeak1Lsb, &DDM::vPeak, 0, 2, IS_INT, 0), 0},   //vPeak[0]
    {DDM_FLD(bd::flash::S25FL064::old_vPeak2Lsb, &DDM::vPeak, 1, 2, IS_INT, 0), 0},   //vPeak[1]
    {DDM_FLD(bd::flash::S25FL064::old_vPeak3Lsb, &DDM::vPeak, 2, 2, IS_INT, 0), 0},   //vPeak[2]
    {DDM_FLD(bd::flash::S25FL064::old_vPeak4Lsb, &DDM::vPeak, 3, 2, IS_INT, 0), 0},   //vPeak[3]
    {DDM_FLD(bd::flash::S25FL064::old_oaHiLsb, &DDM::oaHiLsb, 0, 2, IS_FLOAT, 2), 0.8f},
    {DDM_FLD(bd::flash::S25FL064::old_oaHqLsb, &DDM::oaHqLsb, 0, 2, IS_FLOAT, 2), 0.8f},
    {DDM_FLD(bd::flash::S25FL064::old_oaViLsb, &DDM::oaViLsb, 0, 2, IS_FLOAT, 2), 0.8f},
    {DDM_FLD(bd::flash::S25FL064::old_oaVqLsb, &DDM::oaVqLsb, 0, 2, IS_FLOAT, 2), 0.8f},
    {DDM_FLD(bd::flash::S25FL064::old_txPowerTargetDefaultVoa, &DDM::txPowerTargetDefaultVoa, 0, 2, IS_FLOAT, 3), 6.5f},
    {DDM_FLD(bd::flash::S25FL064::old_vb_x_k, &DDM::vb_x_k, 0, 4, IS_FLOAT, 6), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_vb_x_b, &DDM::vb_x_b, 0, 4, IS_FLOAT, 4), 8.5f},
    {DDM_FLD(bd::flash::S25FL064::old_vb_y_k, &DDM::vb_y_k, 0, 4, IS_FLOAT, 6), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_vb_y_b, &DDM::vb_y_b, 0, 4, IS_FLOAT, 4), 8.5f},
    {DDM_FLD(bd::flash::S25FL064::old_rx_voa, &DDM::rx_voa, 0, 2, IS_FLOAT, 2), 0.0f},
    {DDM_FLD(bd::flash::S25FL064::old_vga, &DDM::vga, 0, 4, IS_FLOAT, 2), 1200.0f},
    {DDM_FLD(bd::flash::S25FL064::old_itla_default_power, &DDM::itla_default_power, 0, 4, IS_FLOAT, 2), 17.0f},
    {DDM_FLD(bd::flash::S25FL064::old_dsp_vdd, &DDM::dsp_vdd, 0, 2, IS_INT, 0), 2380},
    {DDM_FLD(bd::flash::S25FL064::old_dsp_use_channel_1, &DDM::dsp_use_channel_1, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_dsp_use_channel_2, &DDM::dsp_use_channel_2, 0, 1, IS_INT, 0), 2},
    {DDM_FLD(bd::flash::S25FL064::old_dsp_mode, &DDM::dsp_mode, 0, 1, IS_INT, 0), 0},
    {DDM_FLD(bd::flash::S25FL064::old_default_ph_xi_dac, &DDM::default_ph_xi_dac, 0, 4, IS_FLOAT, 4), 2.0f},
    {DDM_FLD(bd::flash::S25FL064::old_default_ph_xq_dac, &DDM::default_ph_xq_dac, 0, 4, IS_FLOAT, 4), 2.0f},
    {DDM_FLD(bd::flash::S25FL064::old_default_ph_xp_dac, &DDM::default_ph_xp_dac, 0, 4, IS_FLOAT, 4), 2.0f},
    {DDM_FLD(bd::flash::S25FL064::old_default_ph_yi_dac, &DDM::default_ph_yi_dac, 0, 4, IS_FLOAT, 4), 2.0f},
    {DDM_FLD(bd::flash::S25FL064::old_default_ph_yq_dac, &DDM::default_ph_yq_dac, 0, 4, IS_FLOAT, 4), 2.0f},
    {DDM_FLD(bd::flash::S25FL064::old_default_ph_yp_dac, &DDM::default_ph_yp_dac, 0, 4, IS_FLOAT, 4), 2.0f},
    {DDM_FLD(bd::flash::S25FL064::old_default_peak_detector_0, &DDM::default_peak_detector, 0, 2, IS_INT, 0), 0}, // default_peak_detector[0]
    {DDM_FLD(bd::flash::S25FL064::old_default_peak_detector_1, &DDM::default_peak_detector, 1, 2, IS_INT, 0), 0}, // default_peak_detector[0]
    {DDM_FLD(bd::flash::S25FL064::old_default_peak_detector_2, &DDM::default_peak_detector, 2, 2, IS_INT, 0), 0}, // default_peak_detector[0]
    {DDM_FLD(bd::flash::S25FL064::old_default_peak_detector_3, &DDM::default_peak_detector, 3, 2, IS_INT, 0), 0}, // default_peak_detector[0]
    {DDM_FLD(bd::flash::S25FL064::old_txPowerTargetDefaultVoa_K, &DDM::txPowerTargetDefaultVoa_K, 0, 4, IS_FLOAT, 4), -0.1261},
};

void DDM::InitializeOld() {
    // utils::debug::printf("DDM::InitializeOld\n");

    uint8_t flag;
    s25fl064.read(bd::flash::S25FL064::CFG_TABLE_DATA_FLAG, &flag, 1);
    cfgTableDownloaded = 0x5a == flag ? true : false;

    uint32_t startAddr = bd::flash::S25FL064::CFG_TABLE_START_ADDR;
    load_from_cfg(startAddr, other_params_old, sizeof(other_params_old) / sizeof(DDM_PARAM));
    txPowerTarget_static = txPowerTarget;
    for (int i = 0; i < 4; i++) {
        if (signal_type[i]) {
            line_mapping[i] = signal_type[i] == IPHI_SIGNAL_TYPE_ST_OTL ? IPHI_LINE_MAPPING_GMP_CP : IPHI_LINE_MAPPING_GMP_P;
        }
    }
    if (txPowerTargetDefaultVoa < 0.0001f) {
        txPowerTargetDefaultVoa = 6.5f;
    }
    dsp_vdd = dsp_vdd > 2867 ? 2380 : dsp_vdd; // max 0.7v // old max 0.65v        
    dsp_use_channel_1 = dsp_use_channel_1 > 3 ? 0 : dsp_use_channel_1;
    dsp_use_channel_2 = dsp_use_channel_2 > 3 ? 2 : dsp_use_channel_2;
    if (dsp_use_channel_1 == dsp_use_channel_2) {
        dsp_use_channel_1 = 0;
        dsp_use_channel_2 = 2;
    }
    dsp_mode = dsp_mode > 0xf ? 0 : dsp_mode;

    default_ph_xi_dac = default_ph_xi_dac < 0 ? 2.0 : default_ph_xi_dac;
    if (avs_ratio == 0 || avs_ratio >= 250)
        avs_ratio = 60;

    // on-demand begin
    for (uint8_t lane = 0; lane < 4; lane++) {
        high_sr_pre_emphasis_coefficients[lane][3] = 0; 
        high_sr_pre_emphasis_coefficients[lane][4] = 0;
        high_sr_pre_emphasis_coefficients[lane][5] = 0;
        high_sr_pre_emphasis_coefficients[lane][6] = 0;
    }
    // on-demand end

    loadRegisterFromConfig(true);
}
#endif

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

bool DDM::set_host_lane_use_flag() {
    uint8_t idx;
#ifdef DEBUG
    utils::debug::printf("set_host_lane_use_flag = %d, %d\n", dsp_use_channel_1, dsp_use_channel_2);
#endif
    if (dsp_mode == ec::dsp::dsp_mode::DSP_MODE_400ZR ||
        dsp_mode == ec::dsp::dsp_mode::DSP_MODE_400G_16QAM ||
        dsp_mode == ec::dsp::dsp_mode::DSP_MODE_400G_16QAM_PS ||
        CANOPUS_IPHI_HOST_MODULATION_HM_NRZ == HOST_MODULATION(sys_msa.read(0x900B))) {
        for (int i = 0; i < 8; i++) {
            tx_host_lane_use_flag[i] = 1;
        }
        app::msa::MSA::internal_write_bits(0x90CF, 0xff << 0, 0xff << 0);
        return true;
    }

    uint8_t hrx_mapping[4];
    uint8_t htx_mapping[4];
    for (int dual = 0; dual < 4; dual++) {
        uint16_t regv = sys_msa.read(0x9020 + dual);
        htx_mapping[dual] = (regv >> 8) & 0x3;
        hrx_mapping[dual] = (regv >> 10) & 0x3;
    }

    for (int i = 0; i < 8; i++) {
        tx_host_lane_use_flag[i] = 0;
    }
    app::msa::MSA::internal_write_bits(0x90CF, 0xff << 0, 0 << 0);

    idx = 2 * htx_mapping[dsp_use_channel_1];
    tx_host_lane_use_flag[idx] = 1;
    tx_host_lane_use_flag[idx + 1] = 1;
    app::msa::MSA::internal_write_bits(0x90CF, 0b11 << idx, 0b11 << idx);

    idx = 2 * htx_mapping[dsp_use_channel_2];
    tx_host_lane_use_flag[idx] = 1;
    tx_host_lane_use_flag[idx + 1] = 1;
    app::msa::MSA::internal_write_bits(0x90CF, 0b11 << idx, 0b11 << idx);
#ifdef DEBUG
    for (int i = 0; i < 8; i++) {
        utils::debug::printf("%d", tx_host_lane_use_flag[i]);
    }
#endif
    return true;
}

template <typename T>
T DDM::getConfigInt(uint32_t startAddr, uint32_t offset, uint8_t len, uint32_t ratio, T defaultValue) {
    T val;
    if (cfgTableDownloaded) {
        s25fl064.cfg_table_read(startAddr + offset, (uint8_t *)&val, len);
        return (T)(val / ratio);
    }
    return defaultValue;
}

int16_t DDM::getConfigInt16(uint32_t startAddr, uint32_t offset, uint8_t len, uint32_t ratio, int16_t defaultValue) {
    int16_t val;
    if (cfgTableDownloaded) {
        s25fl064.cfg_table_read(startAddr + offset, (uint8_t *)&val, len);
        return (int16_t)(val / ratio);
    }
    return defaultValue;
}

uint16_t DDM::getConfigUInt16(uint32_t startAddr, uint32_t offset, uint8_t len, uint32_t ratio, uint16_t defaultValue) {
    uint16_t val;
    if (cfgTableDownloaded) {
        s25fl064.cfg_table_read(startAddr + offset, (uint8_t *)&val, len);
        return (uint16_t)(val / ratio);
    }
    return defaultValue;
}

float DDM::getConfigFloat(uint32_t startAddr, uint32_t offset, uint8_t len, uint32_t ratio, float defaultValue) {
    if (cfgTableDownloaded) {
        if (len == 4) {
            int32_t val;
            s25fl064.cfg_table_read(startAddr + offset, (uint8_t *)&val, len);
            if (val == 0xffffffff) {
                return defaultValue;
            }
            return (float)((float)val / (float)ratio);
        }
        if (len == 2) {
            int16_t val;
            s25fl064.cfg_table_read(startAddr + offset, (uint8_t *)&val, len);
            if (val == 0xffff) {
                return defaultValue;
            }
            return (float)((float)val / (float)ratio);
        }
    }
    return defaultValue;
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

} // namespace ddm
} // namespace app
