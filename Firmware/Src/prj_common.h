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

#define TRACE_TONE_EN 1

// #define STRESS_TEST 1

#define USING_DSP_CANOPUS 1
#define USING_DSP_DENEB   0
#if !(USING_DSP_CANOPUS^USING_DSP_DENEB)
#error "Error dsp type"
#endif

#if defined(MCU_MAIN)
#define HAS_LOGGER 1
#else
#define HAS_LOGGER 0
#endif

#define HAS_DSP_DELAY 1
#define DSP_DELAY_MS 10
#define HAS_QUICK_LOF 1
#define HAS_UPLOAD 1 
#define HAS_DYNAMIC_CONFIG 1 
#define HAS_OTUC1 1 
#define SIOP_CTRL_LOOP_EN 1
#define HAS_OLD_CONFIG_TABLE 0
#define HAS_ETHERNET 0
#define HAS_HARDCODE_HIGH_TERPERATURE_PROTECTION 0
#define HAS_EQ_BALANCE 1

#define HAS_OSNR_CALIBRATION 1

namespace a_cfp2 {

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
void image_copy(void);
void run_inactive_image(uint8_t);
void commit_image(bool active, bool trial = false);
void increase_log_page(void);

constexpr uint32_t ACTIVE_IMAGE_BASE = 0x00000000;
constexpr uint32_t INACTIVE_IMAGE_BASE = 0x00080000;
constexpr uint32_t ACTIVE_IMAGE_KEY1_ADDRESS = 0x0007FFC0;
constexpr uint32_t ACTIVE_IMAGE_KEY2_ADDRESS = 0x0007FFC8;
constexpr uint32_t INACTIVE_IMAGE_KEY1_ADDRESS = 0x000FFFC0;
constexpr uint32_t INACTIVE_IMAGE_KEY2_ADDRESS = 0x000FFFC8;

constexpr uint32_t ACTIVE_IMAGE_SIZE_ADDRESS = 63*8*1024;
constexpr uint32_t ACTIVE_IMAGE_CRC32_ADDRESS = 63*8*1024 + 8;
constexpr uint32_t ACTIVE_IMAGE_TRIAL_ADDRESS = 63*8*1024 + 16;
constexpr uint32_t ACTIVE_IMAGE_LOG_ADDRESS = 62*8*1024 + 0;

constexpr uint32_t INACTIVE_IMAGE_SIZE_ADDRESS = 63*8*1024 + INACTIVE_IMAGE_BASE;
constexpr uint32_t INACTIVE_IMAGE_CRC32_ADDRESS = 63*8*1024 + 8 + INACTIVE_IMAGE_BASE;
constexpr uint32_t INACTIVE_IMAGE_TRIAL_ADDRESS = 63*8*1024 + 16 + INACTIVE_IMAGE_BASE;
constexpr uint32_t INACTIVE_IMAGE_LOG_ADDRESS = 62*8*1024 + 0 + INACTIVE_IMAGE_BASE;

constexpr uint32_t IMAGE_TRIALRUN_FLAG = 0x5aa5a55a;

enum class AwsRemoteDspMode {
   MSA_MODE = 0,
   AWS_APPLICATION_MODE,
   DEBUG_MODE,
   RPC_MODE
};

// namespace version {

// bool image_exists(uint32_t baseaddr);

// inline bool __attribute__((always_inline)) Active_exists() {
//     return image_exists(ACTIVE_IMAGE_BASE);
// }

// inline bool __attribute__((always_inline)) Inactive_exists() {
//     return image_exists(INACTIVE_IMAGE_BASE);
// }

// uint32_t image_version(uint32_t baseaddr);

// //version Major/Minor/BuildNum
// inline uint32_t __attribute__((always_inline)) Active_version() {
//     return image_version(ACTIVE_IMAGE_BASE);
// }

// inline uint32_t __attribute__((always_inline)) Inactive_version() {
//     return image_version(INACTIVE_IMAGE_BASE);
// }

// }  // namespace version

struct hitless_t {
    uint32_t magic_word;
    uint32_t magic_version;
};
constexpr uint32_t HITLESS_MAGIC_WORD = 0x20201102;
constexpr uint32_t HITLESS_MAGIC_VERSION = 0xfdfdfdf0;


extern bool hitless_flag;
extern hitless_t hitless_state;

}  // namespace a_cfp2