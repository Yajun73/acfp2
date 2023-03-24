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
*                 (c) 2020 NeoPhotonics Copyright                    *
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
 * @brief common header file for a_cfp2eo project.
 *
 */

#pragma once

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
#include "util_rtos.h"
#include "util_abc_dma.h"

#define ITLA_RST_LOWPWR 1   //1:ReSeT Itla in lowpwr  0: only DIS itla in lowpwr
#define HAS_ODCC        1
#define EN_CDB_CRC      0
#define MCUFLASH_STATE  1   // 1: mcu_flash 0: ex-flash

#define DEBUG_FAULT_HOLDON_POWER    0       //for debug ,assert 0 in release version
// #define STRESS_TEST     1

#define HAS_IMC         1
#define HAS_DSP         1
#define HAS_CDM         1
#define HAS_ITLA        1
#define HAS_527x        1
#define HAS_5592        1
#define HAS_5668        1
#define HAS_LTC         1
#define HAS_S25FL064    1

#define HAS_PLA0_INT    1
#define HAS_TXDIS_INT   1
#define HAS_LOWPWR_INT  1

#define HAS_EFLASH      0
#if defined(MCU_MAIN)
#define HAS_LOGGER      1
#elif defined(MCU_ABC)
#define HAS_LOGGER      0
#endif

#define HAS_IMC_PIN             1
#define HAS_IMC_CRC             1

#define HAS_MODULE_HITLESS      1
#define HAS_CASETEMP_AVERAGE    1
#define REDEFINE_9008           1
#define REDEFINE_9012           1
#define HAS_DSP_FW_TYPE_CHECK   1
#define HAS_WDT_BREATH          1  // watch dog
#define HAS_IMC_NOTIFY          1

#if defined(MCU_MAIN)
#define HAS_DSP_DELAY           1
#define DSP_DELAY_MS            10
#define HAS_QUICK_LOF           1
#define HAS_UPLOAD              1 
#define HAS_OTUC1               0 
#define SIOP_CTRL_LOOP_EN       1
#define TRACE_TONE_EN           0
#define HAS_ETHERNET            1
#define HAS_EQ_BALANCE          1

#define HAS_OSNR_CALIBRATION    1
#define HAS_OSNR_CALI_EVM       1
#define HAS_ITLA_DOWNLOAD       1

#define HAS_SOA_PW_CTRL_LOOP    1
#define HAS_DSP_HLU_Upgrade     1
#define HAS_OHA                 1
#define SEPARATE_PRBS_PCS       1
#define USE_GLOBAL_RXPOWER      1
#define HAS_PDL_CALIB           1
#endif

#define HAS_DATA_COHERENCY          1
#define DATA_COHERENCY_TIMEOUT      20  //ms
#define MULTI_WORD_WRITE_DIS_ISR    1   //1: disable ISR() during multiword writing

#define TIMING_DEBUG            0

#define HAS_SOP_AVERAGE         1
#define HAS_ITLA_DELAY          0  //will cause bug in switch channel

namespace a_cfp2 {
    
constexpr uint8_t NO_SWAP = 0;
constexpr uint8_t SWAP_TO_A = 1;
constexpr uint8_t SWAP_TO_B = 2;

extern uint16_t reset_state;

#if defined(MCU_MAIN)
#if HAS_EFLASH
extern utils::rtos::mutex eflash_mutex;
extern utils::rtos::mutex efelog_mutex;
extern utils::rtos::mutex elog_mutex;
#endif
extern utils::rtos::mutex main_i2c0_mutex;
extern utils::rtos::mutex main_i2c2_mutex;
extern utils::rtos::mutex main_spi0_mutex;
extern utils::rtos::mutex main_spi2_mutex;
#elif defined(MCU_ABC) // MCU_ABC
extern utils::rtos::mutex abc_i2c0_mutex;
extern utils::rtos::mutex abc_i2c2_mutex;
#endif
// void Reset_State(void);

struct hitless_t {
    uint32_t magic_word;
    uint32_t magic_version;
};
constexpr uint32_t HITLESS_MAGIC_WORD = 0xfdfdfdfd;
constexpr uint32_t HITLESS_MAGIC_VERSION = 0x20221103;


extern bool hitless_flag;
extern hitless_t hitless_state;
extern bool trial_run_state_flag;
extern uint8_t trial_run_swap_flag;

}  // namespace a_cfp2