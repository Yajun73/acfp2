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

//#define FOR_ZTE 1
#define FOR_FIBERHOME 1

#define TRACE_TONE_EN 0

#define MCUFLASH_STATE  1   // mcu_flash or ex-flash

// #define STRESS_TEST 1
#define HAS_IMC         0
#define HAS_DSP         0
#define HAS_CDM         0
#define HAS_ITLA        0
#define HAS_527x        0
#define HAS_5592        0
#define HAS_5668        0
#define HAS_LTC         0
#define HAS_S25FL064    0

#if defined(MCU_MAIN)

#define HAS_TASK_PDIP       1
#define HAS_TASK_DIP        1
#define HAS_TASK_DDB        1
#define HAS_TASK_APC        0
#define HAS_TASK_TEC        0
#define HAS_TASK_FSM        0
#define HAS_TASK_TraceTone  0
#define HAS_TASK_PM         0
#define HAS_TASK_POLLING    0
#define HAS_TASK_POLLSLOW   0

#elif defined(MCU_ABC)
#define HAS_TASK_ABC_POLL   0
#define HAS_TASK_ABC_CTRL   0
#define HAS_TASK_DDB        1
#endif

#define USING_DSP_CANOPUS 1
#define USING_DSP_DENEB   0
#if !(USING_DSP_CANOPUS^USING_DSP_DENEB)
#error "Error dsp type"
#endif

#if defined(MCU_MAIN)
#define HAS_LOGGER 0
#else
#define HAS_LOGGER 0
#endif

#define HAS_DSP_DELAY 1
#define DSP_DELAY_MS 10
#define HAS_QUICK_LOF 1
#define HAS_UPLOAD 1 
#define HAS_DYNAMIC_CONFIG 0
#define HAS_OTUC1 1 
#define SIOP_CTRL_LOOP_EN 1

#define HAS_ETHERNET 0
#define HAS_HARDCODE_HIGH_TERPERATURE_PROTECTION 0
#define HAS_EQ_BALANCE 0

#define HAS_OSNR_CALIBRATION 0


namespace a_cfp2 {

extern utils::rtos::mutex eflash_mutex;
extern utils::rtos::mutex efelog_mutex;
extern utils::rtos::mutex elog_mutex;

extern uint16_t reset_state;
#ifdef MCU_MAIN
extern utils::rtos::mutex main_i2c0_mutex;
extern utils::rtos::mutex main_i2c2_mutex;
extern utils::rtos::mutex main_spi0_mutex;
extern utils::rtos::mutex main_spi2_mutex;
#else // MCU_ABC
extern utils::rtos::mutex abc_i2c0_mutex;
extern utils::rtos::mutex abc_i2c2_mutex;
#endif
// void Reset_State(void);
// void increase_log_page(void);

enum class AwsRemoteDspMode {
   MSA_MODE = 0,
   AWS_APPLICATION_MODE,
   DEBUG_MODE,
   RPC_MODE
};


struct hitless_t {
    uint32_t magic_word;
    uint32_t magic_version;
};
constexpr uint32_t HITLESS_MAGIC_WORD = 0x20201102;
constexpr uint32_t HITLESS_MAGIC_VERSION = 0xfdfdfdf0;


extern bool hitless_flag;
extern hitless_t hitless_state;
extern bool trial_run_state_flag;
extern bool trial_run_swap_flag;

}  // namespace a_cfp2