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
#include "bd_ad5668.h"
#include "util_abc.h"
#endif

#ifdef DEBUG_RTOS
#include <debugio.h>
#endif

using namespace ec::dsp; // in order to solve register.cpp include m200.h

namespace app {
namespace msa {

const uint16_t MODULE_VR1_MASK[0x80] = //one by one address, 0xB000 to 0xB07F
    {
        // 0       1       2       3       4       5       6       7       8       9       A       B       C       D       E      F
        0x0000, 0x0000, 0x0000, 0x0000, 0x01DC, 0xFF00, 0xFF00, 0xFF00, 0xFF00, 0xFF00, 0xFF00, 0xC000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, //0
        0x00FF, 0x0000, 0x0000, 0x0000, 0x881F, 0xFDFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, //1
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFE01, 0x5803, 0xFF9D, 0xF000, 0xFF00, 0x0000, 0xFFFF, 0xFFFF, //2
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0x0000, 0x0000, 0x0000, 0x0000, //3
        0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0700, 0x8000, 0x7FFF, 0x0FFF, 0xFFFF, 0xFFFF, //4
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000, 0xFFFF, 0xFFFF, 0x3FFF, 0xC3FF, 0x3FFF, 0xC3FF, 0xFFFF, 0xFFFF, //5
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, //6
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0xFFFF, 0xFFFF, 0xFFFF, //7
};

const uint16_t VENDOR_PRIVATE_MASK[0x80] = //one by one address, 0x9000 to 0x907F, 1:mask 0:unmask
    {
        // 0       1       2       3       4       5       6       7       8       9       A       B       C       D       E      F
        0xFFFF,//0x9000
        0xFFFF, //0x9001
        0xFFFF, //0x9002
        0xFFFF, //0x9003
        0xFFFF, //0x9004
        0xFFFF, //0x9005
        0xFFFF, //0x9006
        0xFFFF, //0x9007
        0xFFFF, //0x9008
        0xFFFF, // 9009
        0xFFFF, // 900A
        0xFFFF, // 900B
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF, // 900F
        0xFFFF, // 9010
        0xFFFF,
        0x0000,
        0x0000,
        0x0000, //todo 0x9014
        0x0000,
        0xFFFF, // 9016
        0x0000, // 9017
        0x0000, // 9018
        0x0000, // 9019
        0x0000, // 901A
        0x0000, 
        0x0000, // 901C
        0x0000, // 901D
        0x0000,
        0x0000, // 901F
        0x0000, // 9020
        0x0000,
        0x0000,
        0x0000, // 9023
        0x0000,
        0x0000,
        0x0000,
        0x0000,
        0x0000,
        0x0000,
        0x0000,
        0x0000,
        0x0000,
        0x0000,
        0x0000,
        0x0000, // 902F
        0xFFFF, // 9030
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF, // 903F
        0xFFFF, // 9040
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF, // 904F
        0xFFFF, // 9050
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF, // 905E, little ver
        0xFFFF, // 905F, RW but self clear
        0xFFFF, // 9060
        0xFFFF, 
        0xFFFF,
        0xFFFF, // 9063
        0xFFFF, // 9064
        0xFFFF,
        0xFFFF,
        0xFFFF, // 9067
        0xFFFF, // 9068
        0xFFFF, // 9069
        0xFFFF, // 906A
        0xFFFF,
        0xFFFF,
        0xFFFF, // 906D
        0xFFFF,  
        0xFFFF, // 906F
        0xFFFF, // 9070
        0xFFFF, // 9071
        0xFFFF, // 9072
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xFFFF, // 907F
};


const uint16_t NETWORK_VR1_MASK[24] = //every one 16 addresses, 0xB180-0xB2FF
    {
        0xFFFF, //B180
        0xFFFF, //B190
        0xFFFF, //B1A0
        0xFFFF, //B1B0
        0xFFFF, //B1C0
        0xFFFF, //B1D0
        0x0000, //B1E0
        0x0000, //B1F0
        0x1F21, //B200
        0xFFFF, //B210
        0xFFFF, //B220
        0x0000, //B230
        0xFFFF, //B240
        0xFFFF, //B250
        0xFFFF, //B260
        0x0000, //B270
        0xFFFF, //B280
        0xFFFF, //B290 reserved below
        0xFFFF, //B2A0
        0xFFFF, //B2B0
        0xFFFF, //B2C0
        0xFFFF, //B2D0
        0xFFFF, //B2E0
        0xFFFF, //B2F0
};

const uint16_t NETWORK_VR2_MASK[48] = //every one 16 addresses,  0xB300-0xB5FF
    {
        0x0000, //B300
        0xFFFF, //B310
        0xFFFF, //B320
        0xFFFF, //B330
        0xFFFF, //B340
        0xFFFF, //B350
        0xFFFF, //B360
        0xFFFF, //B370
        0xFFFF, //B380
        0xFFFF, //B390
        0xFFFF, //B3A0
        0xFFFF, //B3B0
        0xFFFF, //B3C0
        0xFFFF, //B3D0
        0xFFFF, //B3E0
        0xFFFF, //B3F0
        0x1800, //B400
        0x0000, //B410
        0x1800, //B420
        0x0000, //B430
        0x0000, //B440
        0xFFFF, //B450
        0xFFFF, //B460
        0xFFFF, //B470
        0xFFFF, //B480
        0xFFFF, //B490 RESERVED
        0xFFFF, //B4A0
        0xFFFF, //B4B0
        0xFFFF, //B4C0
        0xFFFF, //B4D0
        0xFFFF, //B4E0
        0xFFFF, //B4F0
        0xFFFF, //B500
        0xFFFF, //B510
        0xFFFF, //B520
        0xFFFF, //B530
        0xFFFF, //B540
        0xFFFF, //B550
        0xFFFF, //B560
        0xFFFF, //B570
        0xFFFF, //B580
        0xFFFF, //B590
        0x0000, //B5A0
        0xFFFF, //B5B0
        0xFFFF, //B5C0,
        0xFFFF, //B5D0
        0xFFFF, //B5E0
        0xFFFF, //B5F0
};

const uint16_t HOST_VR1_MASK[32] = {
    //every one 16 addresses,  0xB600-0xB7FF
    //B600    B610    B620    B630    B640    B650    B660    B670    B680    B690    B6A0    B6B0    B6C0    B6D0    B6E0    B6F0
    0xFFFF,
    0xFFFF,
    0xFFFC,
    0xFFFF,
    0x00F0, // 0x20F0, 0x60F0,
    0xFFFF,
    0xFFFF,
    0x0000,
    0xFFFF,
    0xFFFF,
    0xFFFF,
    0x0000,
    0xFFFF,
    0xFFFF,
    0xFFFF,
    0xFFFF,

    //B700    B710    B720    B730    B740    B750    B760    B770    B780    B790    B7A0    B7B0    B7C0    B7D0    B7E0    B7F0
    0xFFFF,
    0xFFFF,
    0x0000,
    0xFFFF,
    0xFFFF,
    0xFFFF,
    0xFFFF,
    0xFFFF,
    0xFFFF,
    0xFFFF,
    0xFFFF,
    0xFFFF,
    0xFFFF,
    0xFFFF,
    0xFFFF,
    0xFFFF,
};

//SC BOOB-BIT11, B010-BIT15 BIT8, B04A-BIT15, BO4C-BIT15
//Module VR1 COR B022-B027, B054,
//NETWORK VR1 COR B1B0-B1DF, B220-B22F, B260-B26F,
//NETWORK VR2 COR B590-B59F,
//HOST VR1 COR B610-B61F, B660-B66F, B6A0-B6AF, B710-B71F,
const uint8_t CFP_NVR1_VAL[128] = { //0x8000
    // 0    1     2     3     4     5     6     7      8     9     A     B     C     D     E     F
    0x11, 0xce, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x18, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x01, 0xee, 0x43, 0xf5, 0xa2, 0x00, 0x26, 0x52, 0xf0, 0x0c, 0x02, 0x00, 0x00, 0x00, 0x46,
    0x00, 0x4E, 0x65, 0x6F, 0x50, 0x68, 0x6F, 0x74, 0x6F, 0x6E, 0x69, 0x63, 0x73, 0x20, 0x20, 0x20, // .Newphotonics...
    0x20, 0x00, 0x0f, 0x06, 0x43, 0x68, 0x61, 0x6D, 0x65, 0x6C, 0x65, 0x6F, 0x6E, 0x20, 0x20, 0x20, // ....Chameleon...
    0x20, 0x20, 0x20, 0x20, 0x41, 0x30, 0x32, 0x31, 0x39, 0x36, 0x32, 0x30, 0x30, 0x30, 0x32, 0x20, // ....A021 9620002.
    0x20, 0x20, 0x20, 0x20, 0x32, 0x30, 0x31, 0x37, 0x30, 0x39, 0x30, 0x36, 0x30, 0x30, 0x30, 0x30, // ....2017 09060000
    0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x0a, 0x1a, 0x00, 0x01, 0x00, 0x02, 0x04, 0x03, // 00000000
    0x0d, 0xff, 0xb4, 0x01, 0xff, 0x00, 0x0a, 0x01, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x03, 0xa0, 0xD1};

const uint8_t CFP_NVR2_VAL[128] = {                                                                 //0x8080
    0x49, 0x00, 0x46, 0x00, 0x00, 0x00, 0xff, 0xfd, 0x8a, 0xac, 0x84, 0xd0, 0x7d, 0x00, 0xff, 0xff, // vccLowAlarm 0x7b, 0x0c,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x06, 0xa4, 0x06, 0x72, 0x03, 0xb6, 0x03, 0x84, 0x58, 0x00, 0x55, 0x00, 0xfb, 0x00, 0xf8, 0x00, // laser tx pwr, temp
    0x27, 0x10, 0x22, 0xd0, 0x00, 0x9e, 0x00, 0x8d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x06, 0xa4, 0x06, 0x72, 0x03, 0xb6, 0x03, 0x84, 0x58, 0x00, 0x55, 0x00, 0xfb, 0x00, 0xf8, 0x00, // laser rx pwr, temp
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x87};

const uint8_t CFP_NVR3_VAL[128] = { //0x8100
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

const uint8_t CFP_NVR4_VAL[128] = { //0x8180
    0x00, 0x00, 0x03, 0x00, 0x0f, 0xa0, 0x09, 0x60, 0x07, 0xd0, 0x00, 0xbe, 0x34, 0xbc, 0x00, 0xc4,
    0x34, 0xbc, 0x18, 0x6a, 0x18, 0x6a, 0xfe, 0x36, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xc2, 0xc2, 0x04, 0x21, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xCF};

REG_MULTI reg_multi[] = {
    {0x905A, 1, 0},   //ADDR, set, ID ,     framer0  direct 0
    {0x905B, 2, 0},   //ADDR, clear, ID,    framer0  direct 0
    {0x905C, 1, 1},     //framer0  direct 1             
    {0x905D, 2, 1},     //framer0  direct 1
    {0x905E, 1, 2},     //framer1  direct 0
    {0x905F, 2, 2},
    {0x9060, 1, 3},
    {0x9061, 2, 3},
    {0x9062, 1, 4},
    {0x9063, 2, 4},
    {0x9064, 1, 5},   //ADDR, TYPE, ID
    {0x9065, 2, 5},   //ADDR, TYPE, ID
    {0x9066, 1, 6},
    {0x9067, 2, 6},
    {0x9068, 1, 7},
    {0x9069, 2, 7},
    {0x906A, 1, 8},
    {0x906B, 2, 8},
    {0x906C, 1, 9},
    {0x906D, 2, 9},

};

// REG_CALLBACK LIST
REG_CALLBACK reg_cb[] = {
/*0x9000 - 0x9100*/
    {0x9000, cb_9000},
    {0x9002, cb_9002},
    {0x9003, cb_9003},
    // {0x9004, cb_9004}, 
    {0x9005, cb_9005},
    // {0x9006, cb_9006},
    {0x900A, cb_900A}, // RSVD
    {0x900B, cb_900B},
    {0x9010, cb_9010},
    {0x9011, cb_9011},
    {0x9012, cb_9012},
    {0x9013, cb_9013},
    {0x9014, cb_9014},
    {0x9015, cb_9015},
    {0x9016, cb_9016},
    
    {0x9018, cb_9018},
    {0x901A, cb_901A},
    {0x901B, cb_901B},
    {0x901C, cb_901C},
    {0x904F, cb_904F},

    // {0x9074, cb_9074},
/*0x9200 - 0x9400*/
/*0x9600 - 0x9700 */
    {0x9600, cb_9600},      
    {0x9601, cb_9601},
    {0x9602, cb_9602},
    {0x9603, cb_9603},
    {0x9604, cb_9604},
    {0x9607, cb_9607},
    {0x9608, cb_9608},
    {0x9609, cb_9609},
    {0x960A, cb_960A},
    {0x9610, cb_9610},
    {0x9611, cb_9611},

/*0x9700 - 0x9800 */

/*0x9800 - 0x9C00 */

/*0xB000 - 0xB100*/
    {0xB04C, cb_B04C},
    {0xB04D, cb_B04D},
    {0xB001, cb_B001},
    {0xB004, cb_B004},
    // {0xB005, cb_B005},
    // {0xB006, cb_B006},
    // {0xB007, cb_B007},
    {0xB008, cb_B008},
    {0xB009, cb_B009},
    {0xB00A, cb_B00A},
    {0xB00B, cb_B00B},
    {0xB010, cb_B010},
    // {0xB011, cb_B011},
    // {0xB012, cb_B012},
    // {0xB013, cb_B013},
    // {0xB014, cb_B014},
// #if((HAS_UPLOAD == 1) && !defined(DEBUG)) // debug version has no upload for limited flash size
#if (HAS_UPLOAD == 1)
    {0xB04A, cb_B04A},
#endif
/*0xB400 - 0xB500*/
    {0xB400, cb_B400},
    {0xB410, cb_B410},
    {0xB420, cb_B420},
    {0xB430, cb_B430},
    {0xB440, cb_B440},
/*0xD000 - 0xD400  */
/*0xD400 - 0xD800  */

    {0xD44B, cb_D44B},
/*0xD800 - 0xDA00  */
    {0xD800, cb_D800},
    {0xD801, cb_D801},
    {0xD802, cb_D802}, 
    {0xD803, cb_D803}, // test
};

/****** Register Initializing******/
/*0x9000 - 0x9400 Initialize*/
// void init_9000() {
//     MSA::internal_write(0x9000, sys_msa.anyNvrPasswordIsVerified() << 0);
// }

void init_9001() {
    uint16_t ret = sys_ddm.ddm_common_inram.dsp_type;  // 0: Canopus 1: Deneb
    MSA::internal_write(0x9001, ret);
}

void init_9002() {
    uint16_t val = 0;
    if(!sys_ddm.cfg_val_arr_is_valid((uint8_t*)sys_ddm.ddm_other_inram.hrx_mapping, 0, 3, IS_INT16, 4)
        || !sys_ddm.cfg_val_arr_is_valid((uint8_t*)sys_ddm.ddm_other_inram.htx_mapping, 0, 3, IS_INT16, 4)) { 
        return;
    }
    for (int i =0;i<4;i++ ){
        val |= ((sys_ddm.ddm_other_inram.htx_mapping[i] & 0x3) << (i*2));       //Host Ingress htx_mapping
        val |= ((sys_ddm.ddm_other_inram.hrx_mapping[i] & 0x3) << (8 + i*2));   //Host Egress  hrx_mapping
    }
    MSA::internal_write(0x9002, val);
}

void init_9003() {
    uint16_t val = 0;
    if(!sys_ddm.cfg_val_arr_is_valid((uint8_t*)sys_ddm.ddm_other_inram.signal_type, 0, 7, IS_INT16, 4)) { 
        return;
    }
    for (int i =0;i<4;i++ ){
        val |= ((sys_ddm.ddm_other_inram.signal_type[i] & 0xf) << (i*4));
        // sys_ddm.dsp_used_framer[i] = (0 == sys_ddm.ddm_other_inram.signal_type[i]? 0 : 1); //initialize used_framer
 
    }
    MSA::internal_write(0x9003, val);
}

void init_9004() {
    uint16_t val = 0;
    if(!sys_ddm.cfg_val_arr_is_valid((uint8_t*)sys_ddm.ddm_other_inram.line_mapping, 0, 7, IS_INT16, 4)) { 
        return;
    }
    for (int i =0;i<4;i++ ){
        val |= ((sys_ddm.ddm_other_inram.line_mapping[i] & 0xf) << (i*4)); 
    }
    MSA::internal_write(0x9004, val);
}

void init_9005() {
    uint16_t val = 0;
    val = (uint16_t)((sys_ddm.ddm_other_inram.bcd_mode / 10) & 0xffff);  //BCD MODE /10 
    MSA::internal_write(0x9005, val);
}

void init_9006() {
    uint16_t val = 0;
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{  
        val = sys_ddm.ddm_other_inram.line_fec & 0x00ff;
    } else /*DENEB DSP*/{ 
        val = sys_ddm.ddm_other_inram.line_fec << 8 & 0xff00;
    }
    MSA::internal_write(0x9006, val);
}

void init_900B() {
    uint16_t val = 0;
    val |= ((sys_ddm.ddm_common_inram.dsp_mode & 0xff) << 0);
    val |= ((sys_ddm.ddm_other_inram.lrx_osr & 0x3) << 8);
    val |= ((sys_ddm.ddm_other_inram.ltx_osr & 0x3) << 10);
    val |= ((sys_ddm.ddm_other_inram.host_modulation & 0xf) << 12);
    MSA::internal_write(0x900B, val);
}

void init_900C() {
    if (ec::dsp::dsp_state() < 5) { //DSP FW LOAD
        return;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{      
        canopus::IPHI_ReadFirmwareInformation_rsp_t *rsp = dsp_canopus.ReadFirmwareInformation();
        MSA::internal_write_uint32(0x900c, rsp->dFirmwareVersion, pdBIG_ENDIAN); // 0x900c, 0x900d
#ifdef DEBUG
        utils::debug::printf("dsp=%x \n", rsp->dFirmwareVersion);
#endif
    } else /*DENEB DSP*/{         
        deneb::IPHI_ReadFirmwareInformation_rsp_t *rsp = dsp_deneb.ReadFirmwareInformation();
        MSA::internal_write_uint32(0x900c, rsp->dFirmwareVersion, pdBIG_ENDIAN); // 0x900c, 0x900d
#ifdef DEBUG
        utils::debug::printf("dsp=%x \n", rsp->dFirmwareVersion);
#endif
    }

}

void init_9012() {
    uint16_t val = 0;
    val |= ((sys_ddm.ddm_other_inram.host_engress_lane_polarity & 0xff) << 0);
    val |= ((sys_ddm.ddm_other_inram.host_ingress_lane_polarity & 0xff) << 8);
    MSA::internal_write(0x9012, val);
}

void init_901A() {
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{  
        canopus::IPHI_GetLineIngressFleCdRange_rsp_t *rsp;
        rsp = dsp_canopus.GetLineIngressFleCdRange();
        if (rsp != NULL) {
            MSA::internal_write_uint32(0x9017, rsp->min_cd, pdBIG_ENDIAN); // 0x9017, 0x9018
            MSA::internal_write_uint32(0x9019, rsp->max_cd, pdBIG_ENDIAN); // 0x9019, 0x901a
        }
    } else /*DENEB DSP*/{ 
        deneb::IPHI_GetLineIngressFleCdRange_rsp_t *rsp;
        rsp = dsp_deneb.GetLineIngressFleCdRange();
        if (rsp != NULL) {
            MSA::internal_write_uint32(0x9017, rsp->min_cd, pdBIG_ENDIAN); // 0x9017, 0x9018
            MSA::internal_write_uint32(0x9019, rsp->max_cd, pdBIG_ENDIAN); // 0x9019, 0x901a
        }
    }
}
/*0xBxxx Initialize*/
void restore_from_b410(int16_t val) {
    sys_ddm.txPowerTarget = (float)((int16_t)val / 100.0f);
    MSA::internal_write(0xb410, (int16_t)val);
}
/*0xDxxx Initialize*/

/******* Call-Back Function *******/

/*0x9000 - 0x9100*/
bool cb_9000(uint16_t val, uint16_t oldVal) {
    if (!sys_msa.anyNvrPasswordIsVerified()) {
        return false;
    }

    if ((val >> 4 & 1) == 1) { // bit 4 store other regs to flash    
        sys_msa.save_user_nvr();
    }
    if ((val >> 3 & 1) == 1) { // bit 3 reload usernvr regs from flash    
        sys_msa.restore_user_nvr();
    }
    if ((val >> 2 & 1) == 1) { // bit 2 store common regs to flash    
        sys_ddm.store_cfg_common_to_exflash();
        utils::rtos::delay(10);
        sys_ddm.store_cfg_other_to_exflash();
    }
    if ((val >> 1 & 1) == 1) { // bit 1 reload common from flash
        sys_ddm.initializeCommon();
        sys_ddm.initializeOther(true, true);            // re-initialize ram-params and regs ,including 900B    
        // sys_ddm.load_cfg_common_to_mcu_ram();
        // utils::rtos::delay(10);
        // sys_ddm.load_cfg_other_to_mcu_ram();
    }
    MSA::internal_write(0x9000, sys_msa.anyNvrPasswordIsVerified() << 0);
    return true;
}

bool cb_9002(uint16_t val, uint16_t oldVal) {
    if(!task_fsm.is_LowPwr()){
        app::msa::MSA::write_command_error(0x9002, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9002, oldVal);
        return false;
    }
    
    uint16_t htx_mapping_val[4];
    uint16_t hrx_mapping_val[4];
    for (int i =0;i<4;i++ ){
        htx_mapping_val[i] = 0x3 & (val >> (i*2));
        hrx_mapping_val[i] = 0x3 & (val >> (8 + i*2));
    }
    //check data valid
    if(!sys_ddm.cfg_val_arr_is_valid((uint8_t*)htx_mapping_val, 0, 3, IS_INT16, 4)
        || !sys_ddm.cfg_val_arr_is_valid((uint8_t*)hrx_mapping_val, 0, 3, IS_INT16, 4)) { 
        return false;
    }
    memcpy(sys_ddm.ddm_other_inram.hrx_mapping, hrx_mapping_val, sizeof(hrx_mapping_val));    

    MSA::internal_write(0x9002, val);
    return true;    
}

bool cb_9003(uint16_t val, uint16_t oldVal) {
    if(!task_fsm.is_LowPwr()){
        app::msa::MSA::write_command_error(0x9003, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9003, oldVal);
        return false;
    }
    //200g/ 400g    
    uint16_t signal_type_val[4];
    for (int i =0;i<4;i++ ){
        signal_type_val[i] = 0xf & (val >> (i*4));
    }
    //check data valid
    if(!sys_ddm.cfg_val_arr_is_valid((uint8_t*)signal_type_val, 0, 7, IS_INT16, 4)) { 
        return false;
    }

    memcpy(sys_ddm.ddm_other_inram.signal_type, signal_type_val, sizeof(signal_type_val));    
    MSA::internal_write(0x9003, val);
    return true;  
}
#if 0
bool cb_9004(uint16_t val, uint16_t oldVal) {
    if(!task_fsm.is_LowPwr()){
        app::msa::MSA::write_command_error(0x9004, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9004, oldVal);
        return false;
    }
        
    uint16_t line_mapping_val[4];
    for (int i =0;i<4;i++ ){
        line_mapping_val[i] = 0xf & (val >> (i*4));
    }
    //check data valid
    if(!sys_ddm.cfg_val_arr_is_valid((uint8_t*)line_mapping_val, 0, 7, IS_INT16, 4)) { 
        return false;
    }
    
    memcpy(sys_ddm.ddm_other_inram.line_mapping, line_mapping_val, sizeof(line_mapping_val));    
    MSA::internal_write(0x9004, val);
    return true;  
}
#endif

bool cb_9005(uint16_t val, uint16_t oldVal) {
    if(!task_fsm.is_LowPwr()){
        app::msa::MSA::write_command_error(0x9005, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9005, oldVal);
        return false;
    }
    uint16_t bcd_mode_max = 5000; //init default
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        if(sys_ddm.ddm_common_inram.dsp_type == ec::dsp::dsp_mode::CANOPUS_MODE_200G_QPSK
            || sys_ddm.ddm_common_inram.dsp_type == ec::dsp::dsp_mode::CANOPUS_MODE_200G_16QAM_PS) {
            bcd_mode_max = 4000;
        } else if(sys_ddm.ddm_common_inram.dsp_type == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_SDFEC) {
            bcd_mode_max = 4000;
        } else if(sys_ddm.ddm_common_inram.dsp_type == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_67Gbd
            || sys_ddm.ddm_common_inram.dsp_type == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_69Gbd) {
            bcd_mode_max = 3600;
        } else if(sys_ddm.ddm_common_inram.dsp_type == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR_400GE
            || sys_ddm.ddm_common_inram.dsp_type == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR_4x100GE) {
            bcd_mode_max = 5000;
        }
        
    } else /*DENEB DSP*/{ 

    }
    if (val <= bcd_mode_max) {
        sys_ddm.ddm_other_inram.bcd_mode = val;
    }
    sys_msa.internal_write(0x9005, sys_ddm.ddm_other_inram.bcd_mode); 
    return true;
}
#if 0
bool cb_9006(uint16_t val, uint16_t oldVal) {
    if(!task_fsm.is_LowPwr()){
        app::msa::MSA::write_command_error(0x9006, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9006, oldVal);
        return false;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        sys_ddm.ddm_other_inram.line_fec = val & 0xff;
    } else {
        sys_ddm.ddm_other_inram.line_fec = (val >> 8) & 0xff;
    }   
    MSA::internal_write(0x9006, val);
    return true;  
}
#endif

bool cb_900A(uint16_t val, uint16_t oldVal) { // test
    if (!sys_msa.anyNvrPasswordIsVerified()) {
        return false;
    }

    return true;
}

bool cb_900B(uint16_t val, uint16_t oldVal) {
    // if (!sys_msa.vendorNvrPasswordVerified) {
    //     return false;
    // }
    if(!task_fsm.is_LowPwr()){
        app::msa::MSA::write_command_error(0x900B, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x900B, oldVal);
        return false;
    }
    uint16_t dsp_mode_val = ((val >>0) & 0xff);
    uint16_t dsp_mode_min, dsp_mode_max;
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        dsp_mode_min = ec::dsp::dsp_mode::CANOPUS_MODE_200G_QPSK;
        dsp_mode_max = ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR_4x100GE;
    } else /*DENEB DSP*/{ 
        dsp_mode_min = ec::dsp::dsp_mode::DENEB_MODE_400G_16QAM_ZR;
        dsp_mode_max = ec::dsp::dsp_mode::DENEB_MODE_400G_16QAM_OpenRoadm;
    }
    if(sys_ddm.ddm_common_inram.dsp_mode != dsp_mode_val 
        && dsp_mode_val <= dsp_mode_max
        && dsp_mode_val >= dsp_mode_min) { //valid mode, change dsp-mode
        sys_ddm.ddm_common_inram.dsp_mode = dsp_mode_val;
        sys_ddm.initializeOther(true, false);            // re-initialize ram-params and regs ,except 900B
    }
    uint16_t val_set = 0;
    val_set |= ((sys_ddm.ddm_common_inram.dsp_mode & 0xff) << 0);
    val_set |= ((sys_ddm.ddm_other_inram.lrx_osr & 0x3) << 8);
    val_set |= ((sys_ddm.ddm_other_inram.ltx_osr & 0x3) << 10);

    if(sys_ddm.is_above_200G()) {
        sys_ddm.ddm_other_inram.host_modulation = 0;   //only pam4
    } else {
        if(((val >> 12) & 0xf) < 2) { //valid value: 0/1
            sys_ddm.ddm_other_inram.host_modulation = ((val >> 12) & 0xf);
        }
    }
    val_set |= ((sys_ddm.ddm_other_inram.host_modulation & 0xf) << 12);

    MSA::internal_write(0x900B, val_set);
    return true;
}

bool set_4frames_loopback_func(uint16_t addr, uint16_t val, uint16_t oldVal) {
    uint8_t lpbk_mode = val & 0xff;
    uint8_t lpbk_mode_old = oldVal & 0xff;
    uint8_t lpbk_enable_flag = (val >> 8) & 0x1f; //bit 12-8
    
    if (val != oldVal || lpbk_mode <= 8) {
        if (!ec::dsp::dsp_is_ready()) {
            app::msa::MSA::write_command_error(addr, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
            sys_msa.internal_write(addr, oldVal);
            return false;
        }
        if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
            if (lpbk_mode != lpbk_mode_old) { // disable all the old loopback first if the position is changed
                for (uint8_t frame = 0; frame < 4; frame++) {
                    if (sys_ddm.ddm_other_inram.signal_type[frame] == CANOPUS_IPHI_SIGNAL_TYPE_ST_DISABLE) {
                        continue;
                    }
                    dsp_canopus.SetLoopbackMode(lpbk_mode_old, frame, 0);
                    utils::rtos::delay(DSP_DELAY_MS);
                }
            }
            uint8_t last_lpbk_enable_flag = 0;
            for (uint8_t frame = 0; frame < 4; frame++) {
                if (sys_ddm.ddm_other_inram.signal_type[frame] == CANOPUS_IPHI_SIGNAL_TYPE_ST_DISABLE) {
                    continue;
                }
                dsp_canopus.SetLoopbackMode(lpbk_mode, frame, (lpbk_enable_flag >> frame & 1) ? 1 : 0);
                utils::rtos::delay(DSP_DELAY_MS);
                last_lpbk_enable_flag = (lpbk_enable_flag >> frame & 1) ? 1 : 0;
            }
            if (lpbk_enable_flag != 0xf) { // reload the amplitude for it perhaps be changed when loopback is disabled, it is a DSP bug.
                for (uint8_t lane = 0; lane < 4; lane++) {
                    dsp_canopus.SetLineEgressHighSrLaneAmplitude(lane, sys_ddm.ddm_other_inram.lane_amp_atte); //mode
                    utils::rtos::delay(DSP_DELAY_MS);
                }
            }
            if (lpbk_mode == CANOPUS_IPHI_LPBK_MODE_LPBK_HOST_FAR) {
                if (last_lpbk_enable_flag) {
                    dsp_canopus.SetLineIngressSkew(0, 0);
                    dsp_canopus.SetLineIngressSkew(1, 0);
                    for (uint8_t lane = 0; lane < 4; lane++) {
                        dsp_canopus.SetLineEgressHighSrLaneSkew(lane, 0); //mode, highsr: 0-2, low:345
                        utils::rtos::delay(DSP_DELAY_MS);
                    }
                } else {
                    dsp_canopus.SetLineIngressSkew(0, sys_ddm.ddm_other_inram.polarization_h_skew);
                    dsp_canopus.SetLineIngressSkew(1, sys_ddm.ddm_other_inram.polarization_v_skew);
                    for (uint8_t lane = 0; lane < 4; lane++) {
                        dsp_canopus.SetLineEgressHighSrLaneSkew(lane, sys_ddm.ddm_other_inram.lane_skew[lane]);
                        utils::rtos::delay(DSP_DELAY_MS);
                    }
                }
            }
        } else /*DENEB DSP*/{ 
            //TODO
        }
    }
    return true;
}
bool cb_9010(uint16_t val, uint16_t oldVal) {
    return set_4frames_loopback_func(0x9010, val, oldVal);
}

bool cb_9011(uint16_t val, uint16_t oldVal) {
    return set_4frames_loopback_func(0x9011, val, oldVal);
}

bool cb_9012(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()){
        app::msa::MSA::write_command_error(0x9012, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9012, oldVal);
        return false;
    }
    sys_ddm.ddm_other_inram.host_engress_lane_polarity = ((val >> 0) & 0xff);
    sys_ddm.ddm_other_inram.host_ingress_lane_polarity = ((val >> 8) & 0xff);
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        if(((val >> 0) & 0xff) != ((oldVal >> 0) & 0xff)) {
            dsp_canopus.SetHostEgressLanePolarity(sys_ddm.ddm_other_inram.host_engress_lane_polarity);
        }
        if(((val >> 8) & 0xff) != ((oldVal >> 8) & 0xff)) {
            dsp_canopus.SetHostIngressLanePolarity(sys_ddm.ddm_other_inram.host_ingress_lane_polarity);
        }
    } else /*DENEB DSP*/{ 
        //TODO
    }
    
    MSA::internal_write(0x9012, val);
    return true;
}

bool cb_9013(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()){
        app::msa::MSA::write_command_error(0x9013, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9013, oldVal);
        return false;
    }

    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{

    } else /*DENEB DSP*/{ 
        //TODO
    }
    
    MSA::internal_write(0x9013, val);
    return true;
}

bool cb_9014(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()){
        app::msa::MSA::write_command_error(0x9014, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9014, oldVal);
        return false;
    }

    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        for(uint8_t framer=0; framer<4; framer++) {
            uint16_t eth_cfg_val = (val >> (4*framer)) & 0x3;
            uint16_t eth_cfg_oldval = (oldVal >> (4*framer)) & 0x3;
            uint16_t otn_cfg_val = (val >> (4*framer+2)) & 0x1;
            uint16_t otn_cfg_oldval = (oldVal >> (4*framer+2)) & 0x1;
            if (eth_cfg_val != eth_cfg_oldval) {
                dsp_canopus.SetEthernetMaintenanceSignalConfig(framer, (eth_cfg_val >> 1) & 0x1, (eth_cfg_val >> 0) & 0x1);
            }
            if (otn_cfg_val != otn_cfg_oldval) {
                dsp_canopus.SetOtnMaintenanceSignalConfig(framer, otn_cfg_val);
            }
            //OTUC_AIS?
            
        }
    } else /*DENEB DSP*/{ 
        //TODO
    }
    
    MSA::internal_write(0x9014, val);
    return true;
}

bool cb_9015(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()){
        app::msa::MSA::write_command_error(0x9015, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9015, oldVal);
        return false;
    }

    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        for(uint8_t framer=0; framer<5; framer++) { //A/B/C/D/X00GE
            uint16_t mode_val = (val >> (3*framer)) & 0x7;
            uint16_t mode_oldval = (oldVal >> (3*framer)) & 0x7;
            if ((mode_val != mode_oldval) && (mode_val<=5)) {
                dsp_canopus.SetPcsMode(framer, mode_val);
            }            
        }
    } else /*DENEB DSP*/{ 
        //TODO
    }
    
    MSA::internal_write(0x9015, val);
    return true;
}

bool cb_9016(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()){
        app::msa::MSA::write_command_error(0x9016, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9016, oldVal);
        return false;
    }

    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        for(uint8_t framer=0; framer<4; framer++) { //A/B/C/D
            uint16_t marker_val = (val >> (4*framer)) & 0xf;
            uint16_t marker_oldval = (oldVal >> (4*framer)) & 0xf;
            if ((marker_val != marker_oldval) && (marker_val<=4)) {
                dsp_canopus.SetPcsMlgAlignmentMarkers(framer, marker_val);
            }            
        }
    } else /*DENEB DSP*/{ 
        //TODO
    }
    
    MSA::internal_write(0x9016, val);
    return true;
}

bool cb_9018(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()){
        app::msa::MSA::write_command_error(0x9018, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9018, oldVal);
        return false;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
        if (ec::dsp::dsp_is_ready()) {
            int32_t min_cd = (sys_msa.internal_read(0x9017) << 16) | sys_msa.internal_read(0x9018);
            canopus::IPHI_GetLineIngressFleCdRange_rsp_t _buff, *rsp;
            rsp = dsp_canopus.GetLineIngressFleCdRange();
            if (rsp != NULL) {
                dsp_canopus.SetLineIngressFleCdRange(min_cd, rsp->max_cd);
            }
        }
    } else /*DENEB DSP*/{ 
        if (dsp_deneb.isReady()) {
            int32_t min_cd = (sys_msa.internal_read(0x9017) << 16) | sys_msa.internal_read(0x9018);
            deneb::IPHI_GetLineIngressFleCdRange_rsp_t _buff, *rsp;
            rsp = dsp_deneb.GetLineIngressFleCdRange();
            if (rsp != NULL) {
                dsp_deneb.SetLineIngressFleCdRange(min_cd, rsp->max_cd);
            }
        }    
    }
    MSA::internal_write(0x9018, val);
    return true;
}

bool cb_901A(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()){
        app::msa::MSA::write_command_error(0x901A, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x901A, oldVal);
        return false;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
        if (ec::dsp::dsp_is_ready()) {
            int32_t max_cd = (sys_msa.internal_read(0x9019) << 16) | sys_msa.internal_read(0x901A);
            canopus::IPHI_GetLineIngressFleCdRange_rsp_t _buff, *rsp;
            rsp = dsp_canopus.GetLineIngressFleCdRange();
            if (rsp != NULL) {
                dsp_canopus.SetLineIngressFleCdRange(rsp->min_cd, max_cd);
            }
        }
    } else /*DENEB DSP*/{ 
        if (dsp_deneb.isReady()) {
            int32_t max_cd = (sys_msa.internal_read(0x9019) << 16) | sys_msa.internal_read(0x901A);
            deneb::IPHI_GetLineIngressFleCdRange_rsp_t _buff, *rsp;
            rsp = dsp_deneb.GetLineIngressFleCdRange();
            if (rsp != NULL) {
                dsp_deneb.SetLineIngressFleCdRange(rsp->min_cd, max_cd);
            }
        }
    }
    MSA::internal_write(0x901A, val);
    return true;
}

bool cb_901B(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()){
        app::msa::MSA::write_command_error(0x901B, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x901B, oldVal);
        return false;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
        for (uint8_t lane = 0; lane < 4; lane++) {
            uint16_t mute_val = (val >> (lane)) & 0x1;
            uint16_t mute_oldval = (oldVal >> (lane)) & 0x1;
            dsp_canopus.SetLineEgressLaneMute(lane, mute_val);
        }

    } else /*DENEB DSP*/{ 

    }
    MSA::internal_write(0x901B, val);
    return true;
}

bool cb_901C(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()){
        app::msa::MSA::write_command_error(0x901C, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x901C, oldVal);
        return false;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        if(1 == sys_ddm.ddm_other_inram.ltx_osr) {
            if((val>>0) & 0x1) /*bit 0*/{   //write to dsp
                int8_t emphasis[7];
                for (int i=0; i<7; i++) {  
                    emphasis[i] = (int8_t)(sys_msa.internal_read(0x901D + i) & 0xff);
                    // sys_ddm.ddm_other_inram.high_low_sr_pre_emphasis_coeffs[i] = (int16_t)emphasis[i];
                }
                for (int lane = 0; lane < 4; lane++) {
                    
                    dsp_canopus.SetLineEgressHighSrPreEmphasis( lane,
                                                                1,
                                                                emphasis[0],
                                                                emphasis[1],
                                                                emphasis[2],
                                                                emphasis[3],
                                                                emphasis[4],
                                                                emphasis[5],
                                                                emphasis[6]);
                }
            } else if((val>>1) & 0x1) /*bit 1*/{   //read from dsp
                canopus::IPHI_GetLineEgressHighSrPreEmphasis_rsp_t *rsp;
                rsp = dsp_canopus.GetLineEgressHighSrPreEmphasis(0); //4 same lane
                for (int i=0; i<7; i++) {
                    // sys_ddm.ddm_other_inram.high_low_sr_pre_emphasis_coeffs[i] = rsp->coefficients[26+i]; //refresh config or not?
                    sys_msa.internal_write(0x901D+i,  rsp->coefficients[26+i]); //26-32
                }                 
            }
        } else { // ltx_osr = 0/2
            if((val>>0) & 0x1) /*bit 0*/{   //write to dsp
                int16_t coefs[7];
                for (int i=0; i<7; i++) {
                    coefs[i] = sys_msa.internal_read(0x901D + i) & 0x1ff;
                    // sys_ddm.ddm_other_inram.high_low_sr_pre_emphasis_coeffs[i] = coefs[i];
                }
                for (int lane = 0; lane < 4; lane++) {
                    
                    dsp_canopus.SetLineEgressLowSrFilterCoefficients( lane, coefs);
                }
            } else if((val>>1) & 0x1) /*bit 1*/{   //read from dsp
                canopus::IPHI_GetLineEgressLowSrFilterCoefficients_rsp_t *rsp;
                rsp = dsp_canopus.GetLineEgressLowSrFilterCoefficients(0); //4 same lane
                for (int i=0; i<7; i++) {
                    // sys_ddm.ddm_other_inram.high_low_sr_pre_emphasis_coeffs[i] = rsp->coefficients[i]; //refresh config or not?
                    sys_msa.internal_write(0x901D+i,  rsp->coefficients[i]); 
                }                 
            }
        } 

    } else /*DENEB DSP*/{ 

    }
    MSA::internal_write(0x901C, 0);
    return true;
}

bool cb_904F(uint16_t val, uint16_t oldVal) {
    if (!ec::dsp::dsp_is_ready()) {
        app::msa::MSA::write_command_error(0x904F, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x904F, oldVal);
        return false;
    }
    if((val>>0) & 1) {
        memset(sys_msa.pm_count, 0, sizeof(sys_msa.pm_count));
        sys_msa.accum_uncorrect_ingress_allframer_accum = 0 ;
        sys_msa.accum_uncorrect_ingress_allframer = 0 ;
        sys_msa.clear_ErrorCorrection_regs();
    }
    sys_msa.internal_write(0x904F, 0); //self clear
    return true;
}

#if MIS_TOBE_DECIDED
// should delete 9000 ?
bool cb_9000(uint16_t val, uint16_t oldVal) {
    if (val > CANOPUS_IPHI_SIGNAL_TYPE_ST_FLEXO_LITE) {
        MSA::internal_write(0x9000, oldVal);
        return false;
    }

    uint8_t min_unused_channel = get_min_unused_channel();
    uint8_t max_unused_channel = get_max_unused_channel();

    sys_ddm.signal_type[sys_ddm.dsp_use_channel_1] = val; // 1:2xOTU4, 2:1xOTUC2, 3/4/5: 100GE
    sys_ddm.signal_type[sys_ddm.dsp_use_channel_2] = val;
    sys_ddm.signal_type[min_unused_channel] = 0;
    sys_ddm.signal_type[max_unused_channel] = 0;

    for (int dual = 0; dual < 4; dual++) {
        MSA::internal_write_bits(0x9020 + dual, 0xf << 0, sys_ddm.signal_type[dual] << 0);
    }	

    if (val == CANOPUS_IPHI_SIGNAL_TYPE_ST_OTL || val == CANOPUS_IPHI_SIGNAL_TYPE_ST_FLEXO) {
        sys_ddm.line_mapping[sys_ddm.dsp_use_channel_1] = val == CANOPUS_IPHI_SIGNAL_TYPE_ST_OTL ? CANOPUS_IPHI_LINE_MAPPING_GMP_CP : CANOPUS_IPHI_LINE_MAPPING_GMP_P; // 1->6, 2->4
        sys_ddm.line_mapping[sys_ddm.dsp_use_channel_2] = val == CANOPUS_IPHI_SIGNAL_TYPE_ST_OTL ? CANOPUS_IPHI_LINE_MAPPING_GMP_CP : CANOPUS_IPHI_LINE_MAPPING_GMP_P;
        sys_ddm.line_mapping[min_unused_channel] = 0;
        sys_ddm.line_mapping[max_unused_channel] = 0;
        
        for (int dual = 0; dual < 4; dual++) {
            // MSA::internal_write_bits(0x9020 + dual, 0xf << 0, sys_ddm.signal_type[dual] << 0);
            MSA::internal_write_bits(0x9020 + dual, 0xf << 4, sys_ddm.line_mapping[dual] << 4);
        }	
    }
    return true;
}

bool cb_9005(uint16_t val, uint16_t oldVal) {
    uint8_t min_unused_channel = get_min_unused_channel();
    uint8_t max_unused_channel = get_max_unused_channel();
    switch (val) {
    case 1: { // dual 0 + 1
        sys_ddm.ddm_other_inram.hrx_mapping[sys_ddm.dsp_use_channel_1] = 0;
        sys_ddm.ddm_other_inram.hrx_mapping[sys_ddm.dsp_use_channel_2] = 1;
        sys_ddm.ddm_other_inram.hrx_mapping[min_unused_channel] = 2;
        sys_ddm.ddm_other_inram.hrx_mapping[max_unused_channel] = 3;

        sys_ddm.ddm_other_inram.htx_mapping[sys_ddm.dsp_use_channel_1] = 0;
        sys_ddm.ddm_other_inram.htx_mapping[sys_ddm.dsp_use_channel_2] = 1;
        sys_ddm.ddm_other_inram.htx_mapping[min_unused_channel] = 2;
        sys_ddm.ddm_other_inram.htx_mapping[max_unused_channel] = 3;
    } break;
    case 2: { // dual 0 + 2
        sys_ddm.ddm_other_inram.hrx_mapping[sys_ddm.dsp_use_channel_1] = 0;
        sys_ddm.ddm_other_inram.hrx_mapping[sys_ddm.dsp_use_channel_2] = 2;
        sys_ddm.ddm_other_inram.hrx_mapping[min_unused_channel] = 1;
        sys_ddm.ddm_other_inram.hrx_mapping[max_unused_channel] = 3;

        sys_ddm.ddm_other_inram.htx_mapping[sys_ddm.dsp_use_channel_1] = 0;
        sys_ddm.ddm_other_inram.htx_mapping[sys_ddm.dsp_use_channel_2] = 2;
        sys_ddm.ddm_other_inram.htx_mapping[min_unused_channel] = 1;
        sys_ddm.ddm_other_inram.htx_mapping[max_unused_channel] = 3;
    } break;
    case 3: { // dual 0 + 3
        sys_ddm.ddm_other_inram.hrx_mapping[sys_ddm.dsp_use_channel_1] = 0;
        sys_ddm.ddm_other_inram.hrx_mapping[sys_ddm.dsp_use_channel_2] = 3;
        sys_ddm.ddm_other_inram.hrx_mapping[min_unused_channel] = 1;
        sys_ddm.ddm_other_inram.hrx_mapping[max_unused_channel] = 2;

        sys_ddm.ddm_other_inram.htx_mapping[sys_ddm.dsp_use_channel_1] = 0;
        sys_ddm.ddm_other_inram.htx_mapping[sys_ddm.dsp_use_channel_2] = 3;
        sys_ddm.ddm_other_inram.htx_mapping[min_unused_channel] = 1;
        sys_ddm.ddm_other_inram.htx_mapping[max_unused_channel] = 2;
    } break;
    case 4: { // dual 1 + 2
        sys_ddm.ddm_other_inram.hrx_mapping[sys_ddm.dsp_use_channel_1] = 1;
        sys_ddm.ddm_other_inram.hrx_mapping[sys_ddm.dsp_use_channel_2] = 2;
        sys_ddm.ddm_other_inram.hrx_mapping[min_unused_channel] = 0;
        sys_ddm.ddm_other_inram.hrx_mapping[max_unused_channel] = 3;

        sys_ddm.ddm_other_inram.htx_mapping[sys_ddm.dsp_use_channel_1] = 1;
        sys_ddm.ddm_other_inram.htx_mapping[sys_ddm.dsp_use_channel_2] = 2;
        sys_ddm.ddm_other_inram.htx_mapping[min_unused_channel] = 0;
        sys_ddm.ddm_other_inram.htx_mapping[max_unused_channel] = 3;
    } break;
    case 5: { // dual 1 + 3
        sys_ddm.ddm_other_inram.hrx_mapping[sys_ddm.dsp_use_channel_1] = 1;
        sys_ddm.ddm_other_inram.hrx_mapping[sys_ddm.dsp_use_channel_2] = 3;
        sys_ddm.ddm_other_inram.hrx_mapping[min_unused_channel] = 0;
        sys_ddm.ddm_other_inram.hrx_mapping[max_unused_channel] = 2;

        sys_ddm.ddm_other_inram.htx_mapping[sys_ddm.dsp_use_channel_1] = 1;
        sys_ddm.ddm_other_inram.htx_mapping[sys_ddm.dsp_use_channel_2] = 3;
        sys_ddm.ddm_other_inram.htx_mapping[min_unused_channel] = 0;
        sys_ddm.ddm_other_inram.htx_mapping[max_unused_channel] = 2;
    } break;
    case 6: { // dual 2 + 3
        sys_ddm.ddm_other_inram.hrx_mapping[sys_ddm.dsp_use_channel_1] = 2;
        sys_ddm.ddm_other_inram.hrx_mapping[sys_ddm.dsp_use_channel_2] = 3;
        sys_ddm.ddm_other_inram.hrx_mapping[min_unused_channel] = 0;
        sys_ddm.ddm_other_inram.hrx_mapping[max_unused_channel] = 1;

        sys_ddm.ddm_other_inram.htx_mapping[sys_ddm.dsp_use_channel_1] = 2;
        sys_ddm.ddm_other_inram.htx_mapping[sys_ddm.dsp_use_channel_2] = 3;
        sys_ddm.ddm_other_inram.htx_mapping[min_unused_channel] = 0;
        sys_ddm.ddm_other_inram.htx_mapping[max_unused_channel] = 1;
    } break;
    default: {
        MSA::internal_write(0x9005, oldVal);
        return false;
    }
    }
    for (int dual = 0; dual < 4; dual++) {
        MSA::internal_write_bits(0x9020 + dual, 0x3 << 10, sys_ddm.ddm_other_inram.hrx_mapping[dual] << 10);
        MSA::internal_write_bits(0x9020 + dual, 0x3 << 8, sys_ddm.ddm_other_inram.htx_mapping[dual] << 8);
    }	
    // sys_ddm.set_host_lane_use_flag();
    return true;
}

bool cb_9006(uint16_t val, uint16_t oldVal) {
    uint8_t dsp_use_channel_1 = val >> 8;
    uint8_t dsp_use_channel_2 = val & 0xff;
    if (dsp_use_channel_1 > 3 || dsp_use_channel_2 > 3 || dsp_use_channel_1 == dsp_use_channel_2) {
        MSA::internal_write(0x9006, oldVal);
        return false;
    }
    // if (IPHI_HOST_MODULATION_HM_NRZ == sys_ddm.host_modulation) 
    if (CANOPUS_IPHI_HOST_MODULATION_HM_NRZ == HOST_MODULATION(sys_msa.internal_read(0x900B)))
    {
        if (0x0002 != val && 0x0200 != val) {
            MSA::internal_write(0x9006, oldVal);
            return false;
        }
    }

    sys_ddm.dsp_use_channel_1 = dsp_use_channel_1;
    sys_ddm.dsp_use_channel_2 = dsp_use_channel_2;

    uint16_t value;
    value = sys_msa.internal_read(0x9005);
    cb_9005(value, value);
    value = sys_msa.internal_read(0x9000);
    cb_9000(value, value);

    // sys_ddm.set_host_lane_use_flag();
    return true;
}

bool cb_900B(uint16_t val, uint16_t oldVal) {
    uint8_t format = (val >> 8) & 0x0f; // bit 8-11
    uint16_t old_9006_value = sys_msa.internal_read(0x9006);


    if (sys_ddm.dsp_is_S02()) { 
        if (CANOPUS_IPHI_HOST_MODULATION_HM_NRZ == HOST_MODULATION(val)) { 
            if (0x0002 != old_9006_value & 0x0200 != old_9006_value) {
                // old_9006_value = 0x0002;
                cb_9006(0x0002, 0x0002); // force set A + C frame for NRZ 
            }
        }
    } else {
        if (CANOPUS_IPHI_HOST_MODULATION_HM_NRZ == HOST_MODULATION(val)) { // just can use 0:PAM4 if DSP hardware is S01 version
            app::msa::MSA::write_command_error(0x900B, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
            sys_msa.internal_write(0x900B, oldVal);
            return false;
        }
    }

    if (format == 5) { // 16QAM-PS
        sys_ddm.ddm_common_inram.dsp_mode = ec::dsp::dsp_mode::CANOPUS_MODE_200G_16QAM_PS;
        sys_ddm.initializeOther(false);
    } else if (format == 0xf) { // 400ZR
        sys_ddm.ddm_common_inram.dsp_mode = ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR;
        // sys_ddm.initializeOther(false);
        sys_ddm.ddm_other_inram.line_fec = 4; // 1. SDFEC-DC  4. ZR
        sys_ddm.ddm_other_inram.line_shaping = 0;
        sys_ddm.ddm_other_inram.line_modulation = 8;
        sys_ddm.ddm_other_inram.ltx_osr = 0;
        sys_ddm.ddm_other_inram.lrx_osr = 2;
        sys_ddm.signal_type[0] = 6;
        sys_ddm.signal_type[1] = 6;
        sys_ddm.signal_type[2] = 6;
        sys_ddm.signal_type[3] = 6;
        sys_ddm.line_mapping[0] = 0;
        sys_ddm.line_mapping[1] = 0;
        sys_ddm.line_mapping[2] = 0;
        sys_ddm.line_mapping[3] = 0;
        sys_ddm.ddm_other_inram.bcd_mode = 2040;
        return true;
    } else if (format == 4) {
        sys_ddm.ddm_common_inram.dsp_mode = ec::dsp::dsp_mode::CANOPUS_MODE_200G_QPSK;
        sys_ddm.initializeOther(false);
    } else {
        sys_msa.internal_write(0x900b, oldVal);
        return false;
    }

    return true;
}


bool cb_9013(uint16_t val, uint16_t oldVal) {
    sys_ddm.vga = val;

#ifdef DEBUG
    for (int i = -15; i < 50; i++) {
        int priority = NVIC_GetPriority(static_cast<IRQn_Type>(i));
        int enable = NVIC_GetEnableIRQ(static_cast<IRQn_Type>(i));
        if (priority !=0 || enable != 0) {
            utils::debug::printf("id=%d, prio=%d, enable=%d\n", i, priority, enable);
        }
    }
    #if ( configGENERATE_RUN_TIME_STATS == 1 )
    char *pcWriteBuffer = (char*)&(app::debug::DDB::_regs[app::debug::DDB::DDB_SIZE - 0x10]);
    vTaskGetCombinedRunTimeStats(pcWriteBuffer, 1);
    utils::debug::printf("\n %s\n", pcWriteBuffer);    
    #endif    
#endif
    return true;
}



bool cb_9018(uint16_t val, uint16_t oldVal) {
    if (ec::dsp::dsp_is_ready()) {
        int32_t min_cd = (sys_msa.internal_read(0x9017) << 16) | sys_msa.internal_read(0x9018);
        IPHI_GetLineIngressFleCdRange_rsp_t *rsp = dsp_canopus.GetLineIngressFleCdRange();
        dsp_canopus.SetLineIngressFleCdRange(min_cd, rsp->max_cd);
    }
    return true;
}

bool cb_901A(uint16_t val, uint16_t oldVal) {
    if (ec::dsp::dsp_is_ready()) {
        int32_t max_cd = (sys_msa.internal_read(0x9019) << 16) | sys_msa.internal_read(0x901A);
        IPHI_GetLineIngressFleCdRange_rsp_t *rsp = dsp_canopus.GetLineIngressFleCdRange();
        dsp_canopus.SetLineIngressFleCdRange(rsp->min_cd, max_cd);
    }
    return true;
}

bool cb_901D(uint16_t val, uint16_t oldVal) {
    if (!sys_msa.vendorNvrPasswordVerified) {
        sys_msa.internal_write(0x901D, oldVal);
        return false;
    }

    sys_ddm.avs_step = val >> 8;
    sys_ddm.avs_ratio = val & 0xff;
    return true;
}

bool cb_901F(uint16_t val, uint16_t oldVal) {
    if (val >> 0 & 1) { // bit 0
        sys_msa.reset_total_pm_ingress();
        sys_msa.reset_total_pm_egress(0);
        sys_msa.reset_total_pm_egress(1);
        sys_msa.host_frame_tx_prbs_clear(0);
        sys_msa.host_frame_tx_prbs_clear(1);
        sys_msa.host_unframe_tx_prbs_clear();
        sys_msa.network_rx_prbs_clear();        
        sys_msa.internal_write_bit(0x901F, 0, 0); // self clear
    }

    if (val >> 1 & 1) { // bit 1
        sys_msa.host_unframe_tx_prbs_clear();
        sys_msa.internal_write_bit(0x901F, 1, 0); // self clear
    }


    return true;
}


bool cb_902F(uint16_t val, uint16_t oldVal) {
    if (!ec::dsp::dsp_is_ready()) {
        app::msa::MSA::write_command_error(0x902F, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x902F, oldVal);
        return false;
    }

    if ((val >> 0 & 1) != (oldVal >> 0 & 1)) {
        if (val & 0x1) { // bit 0
            dsp_canopus.SetLineIngressFleCdRange(0, 0); // disable CD
        } else if (0 == (val & 0x1)) {
            uint32_t min_cd = (sys_msa.internal_read(0x9017) << 16) | sys_msa.internal_read(0x9018);
            uint32_t max_cd = (sys_msa.internal_read(0x9019) << 16) | sys_msa.internal_read(0x901A);
            dsp_canopus.SetLineIngressFleCdRange(min_cd, max_cd);
        }
    }

    if (val >> 1 & 1) { // bit 1, clear ReadRegister/WriteRegister buffer
        for (int i = 0; i < 0x100; i++) {
            sys_msa.internal_write(COMMON_API_ADDR + i, 0);
        }
        sys_msa.internal_write_bit(0x902F, 1, 0); // self clear
    }

    if (val >> 2 & 1) { // bit 2, ReadRegister
        IPHI_ReadRegister_rsp_t _rsp;
        IPHI_ReadRegister_rsp_t *rsp;
        uint32_t addr = sys_msa.internal_read_uint32(COMMON_API_ADDR, pdBIG_ENDIAN);
        rsp = dsp_canopus.ReadRegister(addr, (IPHI_ReadRegister_rsp_t *)&_rsp);
        sys_msa.internal_write_uint32(COMMON_API_ADDR + 2, rsp->value, pdBIG_ENDIAN);
        sys_msa.internal_write_bit(0x902F, 2, 0);
    }

    if (val >> 3 & 1) { // bit 3, WriteRegister
        uint32_t addr = sys_msa.internal_read_uint32(COMMON_API_ADDR, pdBIG_ENDIAN);
        uint32_t value = sys_msa.internal_read_uint32(COMMON_API_ADDR + 2, pdBIG_ENDIAN);
        dsp_canopus.WriteRegister(addr, value);
        sys_msa.internal_write_bit(0x902F, 3, 0);
    }

#if 0
    if (val >> 4 & 1) { // bit 4, write dsp register to replace ReStartLineIngressDsp
        dsp_canopus.cal_force_chkr(0);
        dsp_canopus.cal_force(0xf001f);
        sys_msa.internal_write_bit(0x902F, 4, 0);
    }
#endif    

#if HAS_OTUC1
    if (val >> 5 & 1) { // bit 5, SetFlexoGroupConfig
        dsp_canopus.SetFlexoGroupConfigWrapper(sys_msa.internal_read(0x9062));
        sys_msa.internal_write_bit(0x902F, 5, 0);
    }
#endif

    if (val >> 6 & 1) {
        IPHI_GetDisruptionTime_rsp_t *rsp = dsp_canopus.GetDisruptionTime();        
        sys_msa.internal_write_uint32(0x9300, rsp->disruption_time, pdBIG_ENDIAN);
        sys_msa.internal_write_bit(0x902F, 6, 0); // self clear
    }

    return true;
}

bool cb_905F(uint16_t regval, uint16_t oldVal) { // RW but self clear
    if (regval & 1) {
        sys_msa.reset_total_pm_ingress();
        sys_msa.network_rx_prbs_clear();
    }
    if (regval >> 1 & 1) { // bit 1, let customer assert this bit to avoid overshoot when reset
        apc.active(false);
        utils::rtos::delay(10);
        app::vio::AOUT tx_voa(app::vio::AOUT::ID::TX_VOA_DAC);
        tx_voa.aval(sys_ddm.tx_voa_shutdown);
        sys_hrc.wait_us(2000 * 1000);
    }
    return true;
}



bool cb_9068(uint16_t val, uint16_t oldVal) {
    int16_t int16Value = (int16_t)val;
    if (int16Value > -600 || int16Value < -1000) {
        app::msa::MSA::write_command_error(0x9068, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_OUT_OF_RANGE, true);
        sys_msa.internal_write(0x9068, oldVal);
        return false;
    }
    return true;
}


#if TRACE_TONE_EN
bool cb_9072(uint16_t val, uint16_t oldVal) {
    sys_ddm.ddm_other_inram.mi_mode_sel = val >> 15;
    sys_ddm.ddm_other_inram.mi_target = (val >> 11) & 0xf;
    sys_ddm.ddm_other_inram.trace_tone_enable = (val >> 10) & 0x1;
    if (!task_fsm.is_Ready()) {
        return true;
    }
    if (sys_ddm.ddm_other_inram.trace_tone_enable) {
        if (sys_ddm.ddm_other_inram.mi_mode_sel) {
            trace_tone.target(sys_ddm.ddm_other_inram.mi_target);
            trace_tone.active(true);
        } else {
            trace_tone.active(false);
            app::vio::AOUT trace_r(app::vio::AOUT::ID::TRACE_R);
            trace_r.dval(val & 0x3ff);
        }
    } else {
        // Set trace_r = 0 to avoid getting big noise on CDM Pilot pin when trace_trone is disabled
        trace_tone.active(false);
        app::vio::AOUT trace_r(app::vio::AOUT::ID::TRACE_R);
        trace_r.aval(0);
        sys_msa.internal_write_bits(0x9072, 0x3ff, 0x0);
    }
    trace_tone.target((val >> 11) & 0xf);
    return true;
}
#endif

bool cb_9073(uint16_t val, uint16_t oldVal) {
    if (ec::dsp::dsp_is_ready()) {
        for (uint8_t i = 0; i < 4; i++) {
            dsp_canopus.SetLineEgressLaneMute(i, (val >> i & 1) ? 1 : 0);
        }
    }
    return true;
}

bool cb_9074(uint16_t val, uint16_t oldVal) {
    sys_ddm.rxLosEn = val ? true : false;
    return true;
}

// FlexO OH configuration read/write control register
bool cb_9075(uint16_t val, uint16_t oldVal) {
    if (!ec::dsp::dsp_is_ready()) {
        sys_msa.internal_write(0x9075, oldVal);
        return false;
    }

    uint32_t phy_map[8];
    uint32_t gid;
    uint8_t pid;
    uint8_t avail;
    uint8_t channel;

    if (val & (1 << 2 /* read bit */)) {
        channel = val & 0x3;
        IPHI_GetFlexOOhpSinkFieldsAccepted_rsp_t *rsp = dsp_canopus.GetFlexOOhpSinkFieldsAccepted(channel);
        gid = rsp->gid_accepted;
        pid = rsp->pid_accepted;
        avail = rsp->avail_accepted;

        sys_msa.internal_write(0x9076, gid & 0xffff);
        sys_msa.internal_bits_write(0x9075, 0xf << 4, (gid >> 16) << 4);
        sys_msa.internal_bits_write(0x9075, 0xff << 8, pid << 8);
        sys_msa.internal_write(0x9077, avail);

        for (int i = 0; i < 8; i++) {
            MSA::internal_write_uint32(0x90D0 + 2 * i, rsp->phy_map_accepted[i], pdBIG_ENDIAN);  //  0x90D0,0x90D1          
        }

        sys_msa.internal_write_bit(0x9075, 2, 0);
    }

    if (val & (1 << 3 /* write bit */)) {
        channel = val & 0x3;
        gid = ((val >> 4) & 0xf) << 16 | sys_msa.internal_read(0x9076);
        pid = val >> 8;
        avail = sys_msa.internal_read(0x9077);
        for (int i = 0; i < 8; i++)
            phy_map[i] = (sys_msa.internal_read(0x90D0 + 2 * i) << 16) | (sys_msa.internal_read(0x90D1 + 2 * i));

        dsp_canopus.SetFlexOOhpSourceMode(channel, phy_map, gid, pid, avail);
        dsp_canopus.SetFlexOOhpSinkFieldsExpected(channel, phy_map, gid, pid);

        sys_msa.internal_write_bit(0x9075, 3, 0);
    }
    return true;
}

bool cb_9078(uint16_t val, uint16_t oldVal) {
    if (!sys_msa.vendorNvrPasswordVerified) {
        sys_msa.internal_write(0x9078, oldVal);
        return false;
    }
    if (ec::dsp::dsp_is_ready()) {
        uint8_t new_hi = val & 0xff;
        uint8_t old_hi = oldVal & 0xff;
        uint8_t new_hq = val >> 8;
        uint8_t old_hq = oldVal >> 8;
        if (new_hi != old_hi) {
            dsp_canopus.SetLineIngressAgcConfig(0, new_hi, 256, 511, 0, 1);
        }
        if (new_hq != old_hq) {
            dsp_canopus.SetLineIngressAgcConfig(1, new_hq, 256, 511, 0, 1);
        }
    }
    return true;
}

bool cb_9079(uint16_t val, uint16_t oldVal) {
    if (!sys_msa.vendorNvrPasswordVerified) {
        sys_msa.internal_write(0x9079, oldVal);
        return false;
    }    
    if (ec::dsp::dsp_is_ready()) {
        uint8_t new_vi = val & 0xff;
        uint8_t old_vi = oldVal & 0xff;
        uint8_t new_vq = val >> 8;
        uint8_t old_vq = oldVal >> 8;
        if (new_vi != old_vi) {
            dsp_canopus.SetLineIngressAgcConfig(2, new_vi, 256, 511, 0, 1);
        }
        if (new_vq != old_vq) {
            dsp_canopus.SetLineIngressAgcConfig(3, new_vq, 256, 511, 0, 1);
        }
    }
    return true;
}

// ad5272 interface
bool cb_907A(uint16_t val, uint16_t oldVal) {
    // utils::imc::IMC_UPGRADE imc_upgrade;
    auto ver = imc_upgrade.version();
    // MSA::internal_write_uint64(0x9001, ver, pdLITTLE_ENDIAN); // refresh abc main mcu image A version, 0x9001, 0x9002, 0x9003, 0x9004
    MSA::internal_write_uint64(0x90FC, ~ver, pdBIG_ENDIAN); // slave mcu FW version 0x90FC/0x90FD(inactive), 0x90FE/0x90FF(active), since V020d35
    return true;
}
    
// tx apc en/dis
bool cb_907B(uint16_t val, uint16_t oldVal) {
    if (!sys_msa.vendorNvrPasswordVerified) {
        sys_msa.internal_write(0x907B, oldVal);
        return false;
    }    
    if (val) {
        apc.active(true);
    } else {
        apc.active(false);
    }
    return true;
}

// htx polarity
bool cb_907C(uint16_t val, uint16_t oldVal) {
    if (ec::dsp::dsp_is_ready()) {
        dsp_canopus.SetHostEgressLanePolarity(val & 0xff); // on-demand
    }
    return true;
}

// hrx polarity
bool cb_907D(uint16_t val, uint16_t oldVal) {
    if (ec::dsp::dsp_is_ready()) {
        dsp_canopus.SetHostIngressLanePolarity(val & 0xff); // on-demand
    }
    return true;
}

bool cb_907E(uint16_t val, uint16_t oldVal) {
    if (ec::dsp::dsp_is_ready()) {
        uint8_t new_hi = val & 0xff;
        uint8_t old_hi = oldVal & 0xff;
        uint8_t new_hq = val >> 8;
        uint8_t old_hq = oldVal >> 8;
        if (new_hi != old_hi) {
            dsp_canopus.SetLineIngressLosConfig(0, new_hi, new_hi + 2, 66, 1, 1);
        }
        if (new_hq != old_hq) {
            dsp_canopus.SetLineIngressLosConfig(1, new_hq, new_hq + 2, 66, 1, 1);
        }
    }
    return true;
}

bool cb_907F(uint16_t val, uint16_t oldVal) {
    if (ec::dsp::dsp_is_ready()) {
        uint8_t new_vi = val & 0xff;
        uint8_t old_vi = oldVal & 0xff;
        uint8_t new_vq = val >> 8;
        uint8_t old_vq = oldVal >> 8;
        if (new_vi != old_vi) {
            dsp_canopus.SetLineIngressLosConfig(2, new_vi, new_vi + 2, 66, 1, 1);
        }
        if (new_vq != old_vq) {
            dsp_canopus.SetLineIngressLosConfig(3, new_vq, new_vq + 2, 66, 1, 1);
        }
    }
    return true;
}



bool cb_90E0(uint16_t val, uint16_t oldVal) {
    uint8_t lane;
    if (val > 0xf) {
        lane = (val >> 4) - 1;
        if (lane > 7) {
            app::msa::MSA::write_command_error(0x90E0, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_OUT_OF_RANGE, true);
            sys_msa.internal_write(0x90E0, oldVal);
            return false;
        }
        if (ec::dsp::dsp_is_ready()) {
            IPHI_GetHostIngressFilterCoefficients_rsp_t *rsp = dsp_canopus.GetHostIngressFilterCoefficients(lane);
            sys_msa.internal_write(0x90E1, rsp->coefficients[0]);
            sys_msa.internal_write(0x90E2, rsp->coefficients[1]);
            sys_msa.internal_write(0x90E3, rsp->coefficients[2]);
            sys_msa.internal_write(0x90E4, rsp->low_eye);
            sys_msa.internal_write(0x90E5, rsp->high_eye);
        } else {
            sys_msa.internal_write(0x90E1, sys_ddm.host_ingress_filter_coefficients[lane][0]);
            sys_msa.internal_write(0x90E2, sys_ddm.host_ingress_filter_coefficients[lane][1]);
            sys_msa.internal_write(0x90E3, sys_ddm.host_ingress_filter_coefficients[lane][2]);
            sys_msa.internal_write(0x90E4, sys_ddm.low_eye[lane]);
            sys_msa.internal_write(0x90E5, sys_ddm.high_eye[lane]);
        }
    } else {
        lane = val - 1;
        if (lane > 7) {
            app::msa::MSA::write_command_error(0x90E0, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_OUT_OF_RANGE, true);
            sys_msa.internal_write(0x90E0, oldVal);
            return false;
        }
        sys_ddm.host_ingress_filter_coefficients[lane][0] = sys_msa.internal_read(0x90E1);
        sys_ddm.host_ingress_filter_coefficients[lane][1] = sys_msa.internal_read(0x90E2);
        sys_ddm.host_ingress_filter_coefficients[lane][2] = sys_msa.internal_read(0x90E3);
        sys_ddm.low_eye[lane] = sys_msa.internal_read(0x90E4);
        sys_ddm.high_eye[lane] = sys_msa.internal_read(0x90E5);
        if (ec::dsp::dsp_is_ready()) {
            dsp_canopus.SetHostIngressFilterCoefficients(lane, sys_ddm.host_ingress_filter_coefficients[lane], sys_ddm.low_eye[lane], sys_ddm.high_eye[lane]);
        } 
    }
    return true;
}

#if HAS_ETHERNET
bool cb_90E6(uint16_t val, uint16_t oldVal) {
    if (!ec::dsp::dsp_is_ready()) {
        sys_msa.internal_write(0x90E6, oldVal);
        return false;
    }
	uint16_t frame_size;
	uint16_t remaining_bytes;
	// uint8_t	data[256];
    uint8_t channel; 
    uint8_t direction;
    uint8_t clean_memory;
    uint64_t mac_source_address; 
    uint64_t mac_source_address_mask;
    uint64_t mac_destination_address;
    uint64_t mac_destination_address_mask; 
    uint16_t mac_ethertype;
    uint16_t mac_ethertype_mask;
    uint16_t ro_start_addr = RO_BLOCK_START_ADDR;
    uint16_t rw_start_addr = RW_BLOCK_START_ADDR;
    if (val & (1 << 6 /* read config bit */)) {
        channel = val & 0x7;
        direction = (val >> 3) & 0x3;
        IPHI_GetEthernetPacketTrapConfig_rsp_t *rsp = dsp_canopus.GetEthernetPacketTrapConfig(channel, direction);
        sys_msa.internal_write(rw_start_addr, rsp->mac_ethertype & 0xffff);
        sys_msa.internal_write(rw_start_addr + 1, rsp->mac_ethertype_mask & 0xffff);
        MSA::internal_write_uint48(rw_start_addr + 2, rsp->mac_source_address, pdLITTLE_ENDIAN);
        MSA::internal_write_uint48(rw_start_addr + 5, rsp->mac_source_address_mask, pdLITTLE_ENDIAN);
        MSA::internal_write_uint48(rw_start_addr + 8, rsp->mac_destination_address, pdLITTLE_ENDIAN);
        MSA::internal_write_uint48(rw_start_addr + 11, rsp->mac_destination_address_mask, pdLITTLE_ENDIAN);
        sys_msa.internal_write_bit(0x90E6, 6, 0);
    }
    
    if (val & (1 << 7 /* write config bit */)) {
        channel = val & 0x7;
        direction = (val >> 3) & 0x3;
        mac_ethertype = bit_rotate(sys_msa.internal_read(rw_start_addr));//todo bit flip
        mac_ethertype_mask = bit_rotate(sys_msa.internal_read(rw_start_addr + 1));
        mac_source_address = (bit_rotate(sys_msa.internal_read(rw_start_addr + 4)) << 32) | (bit_rotate(sys_msa.internal_read(rw_start_addr + 3)) << 16) | bit_rotate(sys_msa.internal_read(rw_start_addr + 2));
        mac_source_address_mask = (bit_rotate(sys_msa.internal_read(rw_start_addr + 7)) << 32) | (bit_rotate(sys_msa.internal_read(rw_start_addr + 6)) << 16) | bit_rotate(sys_msa.internal_read(rw_start_addr + 5));
        mac_destination_address = (bit_rotate(sys_msa.internal_read(rw_start_addr + 10)) << 32) | (bit_rotate(sys_msa.internal_read(rw_start_addr + 9)) << 16) | bit_rotate(sys_msa.internal_read(rw_start_addr + 8));
        mac_destination_address_mask = (bit_rotate(sys_msa.internal_read(rw_start_addr + 13)) << 32) | (bit_rotate(sys_msa.internal_read(rw_start_addr + 12)) << 16) | bit_rotate(sys_msa.internal_read(rw_start_addr + 11));
        dsp_canopus.SetEthernetPacketTrapConfig(channel, direction, mac_source_address, mac_source_address_mask, 
                                                mac_destination_address, mac_destination_address_mask, mac_ethertype, 
                                                mac_ethertype_mask);
        sys_msa.internal_write_bit(0x90E6, 7, 0);
    }    

    if (val & (1 << 8 /* read ethernet packet trap bit */)) {
        channel = val & 0x7;
        direction = (val >> 3) & 0x3;
        clean_memory = (val >> 5) & 0x1;
        IPHI_ReadEthernetPacketTrap_rsp_t *rsp = dsp_canopus.ReadEthernetPacketTrap(channel, direction, clean_memory);
        sys_msa.internal_write(ro_start_addr, rsp->frame_size);
        sys_msa.internal_write(ro_start_addr + 1, rsp->remaining_bytes);
        for(int i = 0; i < 128; i++) {
            sys_msa.internal_write(ro_start_addr + 2 + i, (rsp->data[i + 1] << 8) | rsp->data[i]);
        }
        sys_msa.internal_write_bit(0x90E6, 8, 0);
    }
    sys_msa.internal_write_bits(0x90E6, 0x1F, val);
    return true;
}

uint16_t bit_rotate(uint16_t val) {
    uint8_t val_high = val >> 8;
    uint8_t val_low = val & 0xFF;
    uint8_t val_high_rotate = 0;
    uint8_t val_low_rotate = 0;
    for(int i = 0; i < 8; i++) {
        if(val_high & (0x1 << i))
            val_high_rotate |= (0x80 >> i);
        if(val_low & (0x1 << i))
            val_low_rotate |= (0x80 >> i);
    }
    return (val_high_rotate << 8) | val_low_rotate;
}
#endif //end of HAS_ETHERNET

bool cb_9270(uint16_t regval, uint16_t oldVal) {
    if (regval & 1) {
        sys_msa.reset_total_pm_egress(0);
        sys_msa.host_frame_tx_prbs_clear(0);
        sys_msa.internal_write_bit(0x9270, 0, 0); // self clear        
    }
    return true;
}

bool cb_9271(uint16_t regval, uint16_t oldVal) {
    if (regval & 1) {
        sys_msa.reset_total_pm_egress(1);
        sys_msa.host_frame_tx_prbs_clear(1);
        sys_msa.internal_write_bit(0x9271, 0, 0); // self clear
    }
    return true;
}

void cb_9F02_func(uint16_t regval, uint16_t oldVal) {
    if (regval == oldVal) {
        return;
    }
    uint8_t prbsVal[4] = {0, 3, 5, 7};
    // Generator
    if (sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR) {
        dsp_canopus.SetPcsTestPatternGeneratorConfig(4, CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, 1, regval >> 7 & 1); // bit7: rx Generator
    } else {
        dsp_canopus.SetOtuClientTestPatternGeneratorConfig(
            sys_ddm.dsp_use_channel_1, CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, prbsVal[regval >> 5 & 0b11], 0, regval >> 7 & 1);
        dsp_canopus.SetOtuClientTestPatternGeneratorConfig(
            sys_ddm.dsp_use_channel_2, CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, prbsVal[regval >> 5 & 0b11], 0, regval >> 7 & 1);        
    }

    // Checker
    if (sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR) {
        dsp_canopus.SetPcsTestPatternCheckerConfig(4, CANOPUS_IPHI_DIRECTION_DIRECTION__EGRESS, 1, regval >> 14 & 1); 
    } else {
        dsp_canopus.SetOtuClientTestPatternCheckerConfig(
            sys_ddm.dsp_use_channel_1, CANOPUS_IPHI_DIRECTION_DIRECTION__EGRESS, prbsVal[regval >> 12 & 0b11], regval >> 14 & 1);
        dsp_canopus.SetOtuClientTestPatternCheckerConfig(
            sys_ddm.dsp_use_channel_2, CANOPUS_IPHI_DIRECTION_DIRECTION__EGRESS, prbsVal[regval >> 12 & 0b11], regval >> 14 & 1);

        sys_msa.hostFramePrbsCheckerEn = regval >> 14 & 1;
        if (sys_msa.hostFramePrbsCheckerEn) { // enable host frame checker 
            sys_msa.host_frame_tx_prbs_clear(0);
            sys_msa.host_frame_tx_prbs_clear(1);
        }
        sys_msa.internal_write(0x9214, 0);
        sys_msa.internal_write(0x9215, 0);
    }
    sys_msa.the9F02ValOld = sys_msa.internal_read(0x9F02);
}

bool cb_9F02(uint16_t regval, uint16_t oldVal) { // Host Lane Control like b014
    if (ec::dsp::dsp_is_ready()) {
        cb_9F02_func(regval, oldVal);
    }
    return true;
}
#endif
/*0x9200 - 0x9400*/
/*0x9600 - 0x9700 */

bool cb_9600(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){
        sys_msa.internal_write(0x9600, oldVal);
        return false;        
    }
    if ((val >> 0 & 1) == 1) { // bit 0 Clear Test Pattern all Register Value
        sys_msa.clear_all_9600_test_buffer();
    }
    sys_msa.internal_write(0x9600, 0); //self clear
    return true;
}

bool cb_9601(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){
        sys_msa.internal_write(0x9601, oldVal);
        return false;        
    }
    if(val == oldVal) return true;

    uint8_t framer[4];
    uint8_t enable = (val >> 12) & 1;
    uint8_t keep_incoming_fs = (val >> 11) & 1;
    uint8_t check_direction = ((val >> 4) & 1) ? DSP_PATH_EGRESS: DSP_PATH_INGRESS;  //(0:Ingress(1), 1:Egress(2))
    uint8_t gen_direction = ((val >> 4) & 1) ? DSP_PATH_EGRESS: DSP_PATH_INGRESS;   //(0:Ingress(1), 1:Egress(2))
    uint8_t signal_type = (val & 0xf) > 11 ? (oldVal & 0xf): (val & 0xf);    //max: 11, invalid: keep old setting
    val = (val & (~0xf)) | (signal_type | 0xf);
    memset(sys_ddm.otu_tpcheck_stat_frm_dir, 0, sizeof(sys_ddm.otu_tpcheck_stat_frm_dir)); // clear config 
    for(int i = 0; i < 4; i++) {
        if((val >> (6+i)) & 1) { //FRAMER SELECTED
            framer[i] = i;
            //GetOtuTestPatternCheckerStatistics(PRBS)
            sys_ddm.prbs_pcs_enable = TESTPATTERN_PRBS_ENABLE;
            if(check_direction == DSP_PATH_INGRESS) /*Ingress*/{ 
                sys_ddm.otu_tpcheck_stat_frm_dir[i][0] = 1;  //0:Ingress
                sys_ddm.otu_tpcheck_stat_frm_dir[i][1] = 0;  //1:Egress                
            } else  /*Egress*/{    
                sys_ddm.otu_tpcheck_stat_frm_dir[i][0] = 0;  //0:Ingress
                sys_ddm.otu_tpcheck_stat_frm_dir[i][1] = 1;  //1:Egress
            }

            if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
                dsp_canopus.SetOtuClientTestPatternGeneratorConfig(framer[i],gen_direction,signal_type,keep_incoming_fs,enable);
                utils::rtos::delay(10); //HAS_DSP_DELAY
                dsp_canopus.SetOtuClientTestPatternCheckerConfig(framer[i],check_direction,signal_type,enable);
                utils::rtos::delay(10); //HAS_DSP_DELAY
            } else /*DENEB DSP*/{  
                dsp_deneb.SetOtuClientTestPatternGeneratorConfig(framer[i],gen_direction,signal_type,keep_incoming_fs,enable);
                utils::rtos::delay(10); //HAS_DSP_DELAY
                dsp_deneb.SetOtuClientTestPatternCheckerConfig(framer[i],check_direction,signal_type,enable);
                utils::rtos::delay(10); //HAS_DSP_DELAY            
            }
        }
    }
    sys_msa.internal_write(0x9601, val);
    return true;
}

bool cb_9602(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){
        sys_msa.internal_write(0x9602, oldVal);
        return false;        
    }
    if(val == oldVal) return true;
    uint8_t framer[5];
    uint8_t enable = (val >> 12) & 1;
    uint8_t check_direction = ((val >> 4) & 1) ? DSP_PATH_EGRESS: DSP_PATH_INGRESS;  //(0:Ingress(1), 1:Egress(2))
    uint8_t gen_direction = ((val >> 4) & 1) ? DSP_PATH_EGRESS: DSP_PATH_INGRESS;  //(0:Ingress(1), 1:Egress(2))
    uint8_t signal_type = (val & 0xf) > 2 ? (oldVal & 0xf): (val & 0xf);   //max: 2, invalid: keep old setting
    val = (val & (~0xf)) | (signal_type | 0xf);
    memset(sys_ddm.pcs_tpcheck_stat_frm_dir, 0, sizeof(sys_ddm.pcs_tpcheck_stat_frm_dir)); // clear config
    for(int i = 0; i < 5; i++) {
        if((val >> (6+i)) & 1) {
            framer[i] = i;
            //GetPcsTestPatternCheckerStatistics(PCS)
            sys_ddm.prbs_pcs_enable = TESTPATTERN_PCS_ENABLE;
            if(check_direction == DSP_PATH_INGRESS) /*Ingress*/{ 
                sys_ddm.pcs_tpcheck_stat_frm_dir[i][0] = 1;  //0:Ingress
                sys_ddm.pcs_tpcheck_stat_frm_dir[i][1] = 0;  //1:Egress                
            } else  /*Egress*/{    
                sys_ddm.pcs_tpcheck_stat_frm_dir[i][0] = 0;  //0:Ingress
                sys_ddm.pcs_tpcheck_stat_frm_dir[i][1] = 1;  //1:Egress
            }

            if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
                dsp_canopus.SetPcsTestPatternGeneratorConfig(framer[i],gen_direction,signal_type,enable);
                utils::rtos::delay(10); //HAS_DSP_DELAY
                dsp_canopus.SetPcsTestPatternCheckerConfig(framer[i],check_direction,signal_type,enable);
                utils::rtos::delay(10); //HAS_DSP_DELAY
            } else /*DENEB DSP*/{ 
                dsp_deneb.SetPcsTestPatternGeneratorConfig(framer[i],gen_direction,signal_type,enable);
                utils::rtos::delay(10); //HAS_DSP_DELAY
                dsp_deneb.SetPcsTestPatternCheckerConfig(framer[i],check_direction,signal_type,enable);
                utils::rtos::delay(10); //HAS_DSP_DELAY            
            }
        }
    } 
    sys_msa.internal_write(0x9602, val);
    return true;
}

bool cb_9603(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){
        sys_msa.internal_write(0x9603, oldVal);
        return false;        
    }
    if(val == oldVal) return true;

    uint8_t enable_checker = (val >> 5) & 1;
    uint8_t enable_gen = (val >> 4) & 1;
    uint8_t signal_type = (val & 0xf) > 6 ? (oldVal & 0xf): (val & 0xf);   //max: 6, invalid: keep old setting
    val = (val & (~0xf)) | (signal_type | 0xf);
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        dsp_canopus.SetCoreCfecTestPatternGeneratorConfig(signal_type,enable_gen);
        utils::rtos::delay(10); //HAS_DSP_DELAY
        dsp_canopus.SetCoreCfecTestPatternCheckerConfig(signal_type,enable_checker);
        utils::rtos::delay(10); //HAS_DSP_DELAY
    } else /*DENEB DSP*/{ 
        dsp_deneb.SetCoreCfecTestPatternGeneratorConfig(signal_type,enable_gen);
        utils::rtos::delay(10); //HAS_DSP_DELAY
        dsp_deneb.SetCoreCfecTestPatternCheckerConfig(signal_type,enable_checker);
        utils::rtos::delay(10); //HAS_DSP_DELAY            
    }
    if (1 == enable_gen && 1 == enable_checker ) {
        sys_ddm.core_cfec_enable = true;
    } else {
        sys_ddm.core_cfec_enable = false; //clear flag
    }

    sys_msa.internal_write(0x9603, val);
    return true; 
}

bool cb_9604(uint16_t val, uint16_t oldVal) {
    if(sys_ddm.is_canopus()) {  //only deneb
        return false; 
    }
    if(!ec::dsp::dsp_is_ready()){
        sys_msa.internal_write(0x9604, oldVal);
        return false;        
    }

    if(val == oldVal) return true;

    uint8_t enable_checker = (val >> 5) & 1;
    uint8_t enable_gen = (val >> 4) & 1;
    uint8_t signal_type = (val & 0xf) > 6 ? (oldVal & 0xf): (val & 0xf);   //max: 6, invalid: keep old setting
    val = (val & (~0xf)) | (signal_type | 0xf);

    dsp_deneb.SetCoreOfecTestPatternGeneratorConfig(signal_type,enable_gen);
    utils::rtos::delay(10); //HAS_DSP_DELAY
    dsp_deneb.SetCoreOfecTestPatternCheckerConfig(signal_type,enable_checker);
    utils::rtos::delay(10); //HAS_DSP_DELAY            

    if (1 == enable_gen && 1 == enable_checker ) {
        sys_ddm.core_ofec_enable = true;
    } else {
        sys_ddm.core_ofec_enable = false; //clear flag
    }

    sys_msa.internal_write(0x9604, val);
    return true;  
}
bool cb_9607(uint16_t val, uint16_t oldVal) {
    if(sys_ddm.is_canopus()) {  //only deneb
        return false; 
    }
    if(!ec::dsp::dsp_is_ready()){
        sys_msa.internal_write(0x9607, oldVal);
        return false;        
    }

    if(val == oldVal) return true;
    
    uint8_t enable_checker = (val >> 5) & 1;
    uint8_t enable_gen = (val >> 4) & 1;
    uint32_t prbs_seed = sys_msa.internal_read_uint32(0x9605, pdBIG_ENDIAN);
    uint8_t signal_type = (val & 0xf) > 6 ? (oldVal & 0xf): (val & 0xf);   //max: 6, invalid: keep old setting
    val = (val & (~0xf)) | (signal_type | 0xf);

    dsp_deneb.SetLineOfecFramedTestPatternGeneratorConfig(signal_type, prbs_seed, enable_gen);
    utils::rtos::delay(10); //HAS_DSP_DELAY
    dsp_deneb.SetLineOfecFramedTestPatternCheckerConfig(signal_type, enable_checker);
    utils::rtos::delay(10); //HAS_DSP_DELAY            

    if (1 == enable_gen && 1 == enable_checker ) {
        sys_ddm.line_ofec_enable = true;
    } else {
        sys_ddm.line_ofec_enable = false; //clear flag
    }

    sys_msa.internal_write(0x9607, val);
    return true; 
}

bool cb_9608(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){
        sys_msa.internal_write(0x9608, oldVal);
        return false;        
    }
    if(val == oldVal) return true;

    uint8_t dual[4];
    uint8_t enable_checker = (val >> 5) & 1;
    uint8_t enable_gen = (val >> 4) & 1;
    uint8_t prbs_type = (val & 0xf) > 9 ? (oldVal & 0xf): (val & 0xf);   //max: 9, invalid: keep old setting
    val = (val & (~0xf)) | (prbs_type | 0xf);
    sys_ddm.host_ufrm_enable = false; //clear flag
    for(int i = 0; i < 4; i++) {
        if(((val >> (4+i)) & 1) || sys_ddm.host_egress_dual_use_flag[i] == 1) { //dual SELECTED
            dual[i] = i;
            
            if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
                dsp_canopus.SetHostUnframedTestPatternGeneratorConfig(dual[i] ,prbs_type, prbs_type,enable_gen);
                utils::rtos::delay(10); //HAS_DSP_DELAY
                dsp_canopus.SetHostUnframedTestPatternCheckerConfig(dual[i] ,prbs_type, prbs_type,enable_checker);
                utils::rtos::delay(10); //HAS_DSP_DELAY
            } else /*DENEB DSP*/{  
                dsp_deneb.SetHostUnframedTestPatternGeneratorConfig(dual[i] ,prbs_type, prbs_type,enable_gen);
                utils::rtos::delay(10); //HAS_DSP_DELAY
                dsp_deneb.SetHostUnframedTestPatternCheckerConfig(dual[i] ,prbs_type, prbs_type,enable_checker);
                utils::rtos::delay(10); //HAS_DSP_DELAY            
            }
            //GetHostUnframedTestPatternCheckerStatistics
            sys_ddm.host_ufrm_enable = (1 == enable_gen && 1 == enable_checker );           
        }
    }
    sys_msa.internal_write(0x9608, val);
    return true;   
}

bool cb_9609(uint16_t val, uint16_t oldVal) {
    // if(!ec::dsp::dsp_is_ready()){
    //     sys_msa.internal_write(0x9602, oldVal);
    //     return false;        
    // }

    if(val == oldVal || val > 7) return true; //max: 7, invalid: keep old setting
    uint8_t lane = val;   
    for (int i =0; i<8; i++) {
        sys_ddm.host_ufrm_tpcheck_stat_hostlane[i] = i==lane? 1:0;
    }
    return true;  
}
 
bool cb_960A(uint16_t val, uint16_t oldVal) {
    if(val == oldVal || val > 7) return true; //max: 7, invalid: keep old setting
    uint8_t lane = val;   
    for (int i =0; i<8; i++) {
        // GetHostEgressLaneStatus
        sys_ddm.host_egress_lane_stat_hostlane[i] = i==lane? 1:0;
        // GetHostRxStatus
        sys_ddm.host_rx_stat_hostlane[i] = i==lane? 1:0;
        // GetHostPulseResponse
        sys_ddm.host_pulse_resp_hostlane[i] = i==lane? 1:0;
    }
    //TODO RelinkHostEgress all the lane
    if((val>>8) & 1) {
        for (int i =0; i<8; i++) {
            dsp_canopus.RelinkHostEgress(i);
        }
    }
    //refresh regs
    if((val>>9) & 1){
        sys_ddm.GetHostEgressLaneStatus(); //cb
        sys_ddm.GetHostRxStatus(); //cb
        sys_ddm.GetHostPulseResponse(); //cb
    }
    sys_msa.internal_write(0x960A, val & 0xf); //clear bit 15-8
    return true;
}
 
bool cb_9610(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){
        sys_msa.internal_write(0x9610, oldVal);
        return false;        
    }
    if(val == oldVal) return true;
    if ((val & 0xf) > 7) {
        app::msa::MSA::write_command_error(0x9610, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_OUT_OF_RANGE, true);
        sys_msa.internal_write(0x9610, oldVal);
        return false;
    }
    uint8_t lane;
    lane = val & 0xf;
    if ((val >> 8) == 1) /*Read*/{
        if (ec::dsp::dsp_is_ready()) {
            if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
                canopus::IPHI_GetHostIngressFilterCoefficients_rsp_t *rsp = dsp_canopus.GetHostIngressFilterCoefficients(lane);
                sys_msa.internal_write(0x960B, rsp->coefficients[0]);
                sys_msa.internal_write(0x960C, rsp->coefficients[1]);
                sys_msa.internal_write(0x960D, rsp->coefficients[2]);
                sys_msa.internal_write(0x960E, rsp->low_eye);
                sys_msa.internal_write(0x960F, rsp->high_eye);
            } else /*DENEB DSP*/{
                deneb::IPHI_GetHostIngressFilterCoefficients_rsp_t *rsp = dsp_deneb.GetHostIngressFilterCoefficients(lane);
                sys_msa.internal_write(0x960B, rsp->coefficients[0]);
                sys_msa.internal_write(0x960C, rsp->coefficients[1]);
                sys_msa.internal_write(0x960D, rsp->coefficients[2]);
                sys_msa.internal_write(0x960E, rsp->low_eye);
                sys_msa.internal_write(0x960F, rsp->high_eye); 
            } 
        } else {
            sys_msa.internal_write(0x960B, sys_ddm.host_ingress_filter_coefficients[lane][0]);
            sys_msa.internal_write(0x960C, sys_ddm.host_ingress_filter_coefficients[lane][1]);
            sys_msa.internal_write(0x960D, sys_ddm.host_ingress_filter_coefficients[lane][2]);
            sys_msa.internal_write(0x960E, sys_ddm.low_eye);
            sys_msa.internal_write(0x960F, sys_ddm.high_eye);
        }
    } else if ((val >> 8) == 0) /*Write*/{
        #if 0
        //refresh global params
        sys_ddm.host_ingress_filter_coefficients[lane][0] = sys_msa.internal_read(0x960B);
        sys_ddm.host_ingress_filter_coefficients[lane][1] = sys_msa.internal_read(0x960C);
        sys_ddm.host_ingress_filter_coefficients[lane][2] = sys_msa.internal_read(0x960D);
        sys_ddm.low_eye = sys_msa.internal_read(0x960E);
        sys_ddm.high_eye = sys_msa.internal_read(0x960F);
        if (ec::dsp::dsp_is_ready()) {
            if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
                dsp_canopus.SetHostIngressFilterCoefficients(lane, sys_ddm.host_ingress_filter_coefficients[lane], sys_ddm.low_eye, sys_ddm.high_eye);
            } else /*DENEB DSP*/{
                dsp_deneb.SetHostIngressFilterCoefficients(lane, sys_ddm.host_ingress_filter_coefficients[lane], sys_ddm.low_eye, sys_ddm.high_eye);
            }
        }
        #else
        //donot refresh global params
        int16_t coefficients[8][3];
        uint16_t low_eye;
        uint16_t high_eye;
        coefficients[lane][0] = sys_msa.internal_read(0x960B);
        coefficients[lane][1] = sys_msa.internal_read(0x960C);
        coefficients[lane][2] = sys_msa.internal_read(0x960D);
        low_eye = sys_msa.internal_read(0x960E);
        low_eye = sys_msa.internal_read(0x960F);
        if (ec::dsp::dsp_is_ready()) {
            if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
                dsp_canopus.SetHostIngressFilterCoefficients(lane, coefficients[lane], low_eye, high_eye);
            } else /*DENEB DSP*/{
                dsp_deneb.SetHostIngressFilterCoefficients(lane, coefficients[lane], low_eye, high_eye);
            }
        }
        #endif    
    }
    return true;
}


bool cb_9611(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){
        sys_msa.internal_write(0x9611, oldVal);
        return false;        
    }
    if(val == oldVal) return true;
    if (val & 1) {
        if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
            canopus::IPHI_GetDisruptionTime_rsp_t *rsp = dsp_canopus.GetDisruptionTime();        
            sys_msa.internal_write_uint32(0x9699, rsp->disruption_time, pdBIG_ENDIAN); //0x9699-0x969A     
        } else /*DENEB DSP*/{ 
            //deneb no such api
        } 
    }
    sys_msa.internal_write(0x9611, 0); // self clear
  
}
 

/*0x9700 - 0x9800 */
/*0x9800 - 0x9C00 */

/*****            D000 call-back function        *****/
/*0xD000 - 0xD400  */

/*0xD400 - 0xD800  */
//vga
bool cb_D44B(uint16_t val, uint16_t oldVal) {
    uint16_t d_val = uint16_t((float)val / 100000.0f * 0xff);
    uint16_t d_oldval = uint16_t((float)oldVal / 100000.0f * 0xff);
    if(d_oldval != d_val) {
        if(d_val < (0xff / VGA_RATIO)) { //VGA_BASE MAX = 1/10 * vga_max
            imc_abc.vga_base(d_val);
        }   
    }
    return true;
}
/*0xD800 - 0xDA00  */
bool cb_D800(uint16_t val, uint16_t oldVal) {
    if (!sys_msa.vendorNvrPasswordVerified) {
        return false;
    }

    if ((val >> 6 & 1) == 1) { // bit 6 store other regs to flash    
        sys_msa.save_user_nvr();
    }
    if ((val >> 5 & 1) == 1) { // bit 5 reload usernvr regs from flash    
        sys_msa.restore_user_nvr();
    }
    if ((val >> 4 & 1) == 1) { // bit 4 store other regs to flash    
        sys_ddm.store_cfg_other_to_exflash();
    }
    if ((val >> 3 & 1) == 1) { // bit 3 reload other from flash    
        sys_ddm.load_cfg_other_to_mcu_ram();
    }
    if ((val >> 2 & 1) == 1) { // bit 2 store common regs to flash    
        sys_ddm.store_cfg_common_to_exflash();
    }
    if ((val >> 1 & 1) == 1) { // bit 1 reload common from flash    
        sys_ddm.load_cfg_common_to_mcu_ram();
    }
    MSA::internal_write(0xD800, sys_msa.vendorNvrPasswordVerified << 0);
    return true;
}
// Switch of sub-task in polling/polling/pm/etc
bool cb_D801(uint16_t val, uint16_t oldVal) {
    if (!sys_msa.vendorNvrPasswordVerified) {
        MSA::internal_write(0xD801,oldVal);
        return false;
    }

    MSA::internal_write(0xD801, val);
    return true;
}
// Switch of PID task
bool cb_D802(uint16_t val, uint16_t oldVal) {
    if (!sys_msa.vendorNvrPasswordVerified) {
        MSA::internal_write(0xD802,oldVal);
        return false;
    }
    if (val == oldVal) {
        return true;
    }

    if ((val >> 2 & 1) != (oldVal >> 2 & 1)) { // bit 2 ABC.service    
        uint16_t cmd = (val >> 2 & 1) == 1 ? 0x3f: 0;
        imc_abc.service(cmd);
    }
    if ((val >> 1 & 1) != (oldVal >> 1 & 1)) { // bit 1 SOA.service    
        apc_soa.active((val >> 1 & 1) == 1);
    }
    if ((val >> 0 & 1) != (oldVal >> 0 & 1)) { // bit 0 APC&SOA.service    
        apc.active((val >> 0 & 1) == 1);
    }
    MSA::internal_write(0xD802, val);
    return true;
}

// Internal Test
bool cb_D803(uint16_t val, uint16_t oldVal) { 
    if (!sys_msa.vendorNvrPasswordVerified) {
        return false;
    }

#ifdef DEBUG
    if ((val >> 0 & 1) == 1) { // bit 0
        utils::rtos::delay(1000 * 60);
    }
#endif
#if 0
    if ((val >> 1 & 1) != (oldVal >> 1 & 1)) {
        if ((val >> 1 & 1) == 1) { // bit 1
            task_polling.resume();
        } else {
            task_polling.suspend();
        }
    }

    if ((val >> 2 & 1) != (oldVal >> 2 & 1)) {
        if ((val >> 2 & 1) == 1) { // bit 2
            task_pm.resume();
        } else {
            task_pm.suspend();
        }
    }
#endif
    if ((val >> 3 & 1) == 1) { // bit 3
        utils::debug::write_log("test fault");
    #if HAS_LOGGER
        logger.log_HTP(app::msa::FAULT_DSP_JUN_TEMP, 4, 123.45f);
    #endif        
        task_fsm.goto_fault();
    }

    if ((val >> 4 & 1) == 1) { // bit 4            
        imc_flash.reset();  // reset slave
        NVIC_SystemReset(); // reset main
    }

#if 0

    if ((val >> 5 & 1) != (oldVal >> 5 & 1)) {
        if ((val >> 5 & 1) == 1) { // bit 5 for dsp mutex
            dsp_canopus.res_acquire(WAIT);
        } else {
            dsp_canopus.res_release();
        }
    }

    if ((val >> 6 & 1) != (oldVal >> 6 & 1)) {
        if ((val >> 6 & 1) == 1) { // bit 6 for crash 
            memset((char*)0, 0x5a, 0x100);
        }
    }
#endif
#if 0
    if ((val >> 7 & 1) == 1) { // bit 7    
        uint32_t addr = sys_msa.internal_read_uint32(COMMON_API_ADDR, pdBIG_ENDIAN);
        sys_msa.internal_write_uint32(COMMON_API_ADDR + 2, *((uint32_t*)addr), pdBIG_ENDIAN);
    }
#endif
#if 0
    if ((val >> 8 & 1) == 1) { // bit 8 reload common from flash    
        sys_ddm.load_cfg_common_to_mcu_ram();
    }
    if ((val >> 9 & 1) == 1) { // bit 8 store common regs to flash    
        sys_ddm.store_cfg_common_to_exflash();
    }
    if ((val >> 10 & 1) == 1) { // bit 8 reload other from flash    
        sys_ddm.load_cfg_other_to_mcu_ram();
    }
    if ((val >> 11 & 1) == 1) { // bit 8 store other regs to flash    
        sys_ddm.store_cfg_other_to_exflash();
    }
#endif
    MSA::internal_write(0xD803, 0);
    return true;
}

/*****            MSA regs call-back function        *****/
/*0xB000 - 0xB100*/
bool cb_B001(uint16_t val, uint16_t oldVal) {
    uint16_t b000;
    uint32_t password, password_input;
    b000 = sys_msa.internal_read(0xB000);
    password_input = ((b000 << 16) | val);
    if (password_input <= 0x7FFFFFFF) {
        s25fl064.read(bd::flash::S25FL064::USER_NVR_PASSWORD_ADDR,
                      (uint8_t *)&password, 4);
        if (password == 0xffffffff) {
            password = bd::flash::S25FL064::USER_NVR_PASSWORD_DEFAULT_VALUE;
        }
        sys_msa.userNvrPasswordVerified = (password_input == password);
        if (!sys_msa.userNvrPasswordVerified) {
            sys_msa.userNvrPasswordVerified =
                (password_input == bd::flash::S25FL064::VENDOR_NVR_PASSWORD_VALUE); // try super password
        }
    }
    sys_msa.vendorNvrPasswordVerified = (password_input == bd::flash::S25FL064::VENDOR_NVR_PASSWORD_VALUE);
    MSA::internal_write(0x9000, sys_msa.anyNvrPasswordIsVerified() << 0);
    MSA::internal_write(0xD800, sys_msa.vendorNvrPasswordVerified << 0);
    return true;
}

bool cb_B004(uint16_t val, uint16_t oldVal) {
    uint32_t new_password;
    sys_msa.internal_bits_write(0xB004, 1 << 2 | 1 << 3,
                                2 << 2); // set command in progress flag

    if (2 == (val & 0x3)) {   // 0x22, save user password
        if (val & (1 << 5)) { // execute save user password
            uint32_t newPassword =
                (sys_msa.internal_read(0xB002) << 16) | (sys_msa.internal_read(0xB003));
            if (newPassword <= 0x7FFFFFFF) {
                if (sys_msa.anyNvrPasswordIsVerified()) {
                    s25fl064.erase_sector(
                        bd::flash::S25FL064::USER_NVR_PASSWORD_ADDR /
                        bd::flash::S25FL064::SECTOR_SIZE);
                    s25fl064.program(bd::flash::S25FL064::USER_NVR_PASSWORD_ADDR,
                                     (uint8_t *)&newPassword, 4);
                }
            }
        }
    } else if (3 == (val & 0x3)) { // restore/save user nvr
        if (val & (1 << 5)) {      // 0x23, save user nvr
            s25fl064.read(bd::flash::S25FL064::USER_NVR_PASSWORD_ADDR,
                          (uint8_t *)&new_password, 4);
            sys_msa.save_user_nvr();
            s25fl064.read(bd::flash::S25FL064::USER_NVR_PASSWORD_ADDR,
                          (uint8_t *)&new_password, 4);
        } else { // restore user nvr
            sys_msa.restore_user_nvr();
        }
    }

    sys_msa.internal_bits_write(0xB004, 1 << 2 | 1 << 3,
                                1 << 2); // set command complete flag
    return true;
}

#if 0
bool cb_B005(uint16_t regval, uint16_t oldVal) { // PRG_CTRL3 Function Select
    PRGCTRLVAL b005Val;
    b005Val.word = regval;

    if (1 == b005Val.bit.funcSelect_RW) { // 1-assign TRXIC_RSTn to PRG_CTRL3
    }
    return true;
}

bool cb_B006(uint16_t regval, uint16_t oldVal) { // PRG_CTRL2 Function Select
    PRGCTRLVAL b006Val;
    b006Val.word = regval;

    if (1 == b006Val.bit.funcSelect_RW) { // 1-assign TRXIC_RSTn to PRG_CTRL2

    } else if (2 ==
               b006Val.bit.funcSelect_RW) { // 2-Assign Performance Monitor
                                            // Tick (PM-SYNC)to PRG_CTRL2
    }
    return true;
}

bool cb_B007(uint16_t regval, uint16_t oldVal) { // PRG_CTRL1 Function Select
    PRGCTRLVAL b007Val;
    b007Val.word = regval;

    if (1 == b007Val.bit.funcSelect_RW) { // 1-assign TRXIC_RSTn to PRG_CTRL1
    }
    return true;
}
#endif

bool cb_B008(uint16_t regval, uint16_t oldVal) { // PRG_ALRM3 Source Select
    sys_msa.prgAlarm3Src = regval & 0xff;
    sys_msa.prgAlrm_process();
    return true;
}

bool cb_B009(uint16_t regval, uint16_t oldVal) { // PRG_ALRM2 Source Select
    sys_msa.prgAlarm2Src = regval & 0xff;
    sys_msa.prgAlrm_process();
    return true;
}

bool cb_B00A(uint16_t regval, uint16_t oldVal) { // PRG_ALRM1 Source Select
    sys_msa.prgAlarm1Src = regval & 0xff;
    sys_msa.prgAlrm_process();
    return true;
}

bool cb_B00B(uint16_t regval, uint16_t oldVal) { // Module operating control
    sys_msa.pmInterval = regval >> 4 & 0b111111; // bit 9~4
    // dsp_canopus.SetOpticalMonitorTriggerSource(1, sys_msa.pmInterval + 1);
    if (regval >> 11 & 1) { // sychronize the current tick as the start
        pm_timer.count = 0;
        sys_msa.internal_write_bit(0xb00b, 11, 0); // SC
    }
    return true;
}

bool cb_B010(uint16_t regval, uint16_t oldVal) { // Module General Control
    B010VAL b010Val;
    b010Val.word = regval;
    B010VAL b010OldVal;
    b010OldVal.word = oldVal;

    if (b010Val.bit.softGlbAlrmTest_RW) {
    } else {
    }

    if (b010Val.bit.softPrgCtrl1_RW) {
#if defined (DEBUG_RTOS)
        app::debug::DDB::print_RtosTask_status();
#endif
    }
    if (b010Val.bit.softPrgCtrl2_RW) {
    }
    if (b010Val.bit.softPrgCtrl3_RW) {
    }

    if (b010Val.bit.softTxDis_RW != b010OldVal.bit.softTxDis_RW) {
        if (b010Val.bit.softTxDis_RW) {
            task_fsm.post_event_wait(utils::cfpmsa::fsm::FSM::Soft_TX_DISs_Asserted, utils::clock::hrc::TICKS_PER_S);
        } else {
            if (task_fsm.is_TxOff()) {
                task_fsm.post_event_wait(utils::cfpmsa::fsm::FSM::Soft_TX_DISs_Deasserted, utils::clock::hrc::TICKS_PER_S);
            }
        }
    }

    if (b010Val.bit.softLpwr_RW != b010OldVal.bit.softLpwr_RW) {
        if (b010Val.bit.softLpwr_RW) {
            if (task_fsm.is_HighPowerDown()||task_fsm.is_HighPowerUp()||task_fsm.is_TxOff()) {
                // task_dip.lowpwr_int_inHiPwrUp();
                pin_dip.lowpwr_int_ToHiPwrDown(); //goto highPowerDown
            } else if (task_fsm.is_TxTurnOff()||task_fsm.is_TxTurnOn()||task_fsm.is_Ready()) {     
                // task_dip.lowpwr_int();
                pin_dip.lowpwr_int_ToTxTurnOff();   //goto tx-turn-off
            }
        } else {
            if (task_fsm.is_LowPwr()) {
                task_fsm.post_event_wait(utils::cfpmsa::fsm::FSM::Soft_MOD_LOPWRs_Deasserted, utils::clock::hrc::TICKS_PER_S);
            }
        }
    }

    if (b010Val.bit.softModuleRst_RWSC) {
        b010Val.bit.softModuleRst_RWSC = 0; // Self clear
        sys_msa.internal_write(0xB010, b010Val.word);
        app::vio::DIO itla_dis(app::vio::DIO::ITLA_DIS);
        itla_dis.state(app::vio::DIO::State::LOW);
        sys_hrc.wait_us(100);
        mcu::gpio::Pin pin(mcu::gpio::ID::INNER_RST1);
        pin.state(mcu::gpio::State::LOW);
    }

    if (b010Val.bit.processorRst_RWSC) {
        b010Val.bit.processorRst_RWSC = 0; // Self clear
        sys_msa.internal_write(0xB010, b010Val.word);
        sys_ddm.magic_word = app::ddm::DDM::DDM_MAGIC_WORD;
        imc_flash.reset();  // reset slave
        NVIC_SystemReset(); // reset main
    }

    return true;
}

#if 0
void cb_B011_func(uint16_t regval, uint16_t oldVal) { // on-demand
    uint8_t prbsVal[4] = {0, 3, 5, 7};
    if ((regval ^ oldVal) & (1 << 14)) {
        // #ifdef DEBUG
        //                 utils::debug::printf("cb_B011_func \n");
        // #endif 
     
        if (sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR) {
            dsp_canopus.SetCoreCfecTestPatternGeneratorConfig(6, regval >> 14 & 1); // tx generator
        } else {
            dsp_canopus.SetOtuClientTestPatternGeneratorConfig(
                sys_ddm.dsp_use_channel_1, CANOPUS_IPHI_DIRECTION_DIRECTION__EGRESS, prbsVal[regval >> 12 & 0b11], 0, regval >> 14 & 1);
            dsp_canopus.SetOtuClientTestPatternGeneratorConfig(
                sys_ddm.dsp_use_channel_2, CANOPUS_IPHI_DIRECTION_DIRECTION__EGRESS, prbsVal[regval >> 12 & 0b11], 0, regval >> 14 & 1);
        }

    }
    sys_msa.theB011ValOld = sys_msa.internal_read(0xB011);
}

bool cb_B011(uint16_t regval, uint16_t oldVal) { // Network Lane TX Control // on-demand
    if (ec::dsp::dsp_is_ready()) {
        if (regval >> 8 & 1) { // bit8 is for TX Reset
            dsp_canopus.ResetTransceiver(0);
            sys_msa.internal_write_bit(0xB011, 8, 0); // self clear        
        }
        cb_B011_func(regval, oldVal);
    }
    return true;
}


void cb_B012_func(uint16_t regval, uint16_t oldVal) { // on-demand
    uint8_t prbsVal[4] = {0, 3, 5, 7};
    uint8_t lpbk_mode = sys_msa.internal_read(0x9060); // host far
    if ((regval ^ oldVal) & (1 << 10)) {
        // #ifdef DEBUG
        //                 utils::debug::printf("cb_B012_func 1111 \n");
        // #endif        
        if (regval >> 10 & 1) {
            dsp_canopus.SetLoopbackMode(lpbk_mode, sys_ddm.dsp_use_channel_1, 1);
            dsp_canopus.SetLoopbackMode(lpbk_mode, sys_ddm.dsp_use_channel_2, 1);
        } else {
            dsp_canopus.SetLoopbackMode(lpbk_mode, sys_ddm.dsp_use_channel_1, 0);
            dsp_canopus.SetLoopbackMode(lpbk_mode, sys_ddm.dsp_use_channel_2, 0);
            for (int lane = 0; lane < 4; lane++) {
                dsp_canopus.SetLineEgressHighSrLaneAmplitude(lane, sys_ddm.ddm_other_inram.lane_amp_atte[lane]);
            }
        }
    }

    if ((regval ^ oldVal) & (1 << 14)) {
#ifdef DEBUG
                utils::debug::printf("cb_B012_func 2222 \n");
#endif        

        if (sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR) {
            dsp_canopus.SetCoreCfecTestPatternCheckerConfig(6, regval >> 14 & 1); // rx checker
        } else {
            if (regval >> 14 & 1) {
                sys_msa.network_rx_prbs_clear();
            } else {
            }
            dsp_canopus.SetOtuClientTestPatternCheckerConfig(sys_ddm.dsp_use_channel_1, CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, prbsVal[regval >> 12 & 0b11], regval >> 14 & 1);
            dsp_canopus.SetOtuClientTestPatternCheckerConfig(sys_ddm.dsp_use_channel_2, CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, prbsVal[regval >> 12 & 0b11], regval >> 14 & 1);
            sys_msa.networkCheckerEn = regval >> 14 & 1;
        }
    }
    sys_msa.theB012ValOld = sys_msa.internal_read(0xB012);
}

bool cb_B012(uint16_t regval, uint16_t oldVal) { // Network Lane RX Control // on-demand
    if (ec::dsp::dsp_is_ready()) {
        if (regval >> 8 & 1) { // bit8 is for RX Reset
            dsp_canopus.ReStartLineIngressDsp(2);
            sys_msa.internal_write_bit(0xB012, 8, 0); // self clear        
        }
        cb_B012_func(regval, oldVal);
    }
    return true;
}

bool cb_B013(uint16_t regval, uint16_t oldVal) { // Network Lane TX Control
    app::vio::AOUT tx_voa(app::vio::AOUT::TX_VOA_DAC);
    if (regval & 0x01) {
        apc.active(false);
        tx_voa.aval(sys_ddm.tx_voa_shutdown);
        sys_msa.internal_write(0xb4a0, -4000);
        sys_msa.internal_write(0xb330, -4000);
    } else {
        apc.active(true);
        if (!sys_msa.is_TX_DISs()) tx_voa.dval(0); // bright voa 
    }
    return true;
}


void cb_B014_func(uint16_t regval, uint16_t oldVal) { // on-demand
    if (regval == oldVal) {
        return;
    }
    uint8_t prbsVal[4] = {1, 6, 7, 0};
    IPHI_GetHostBallMap_rsp_t *tmp = dsp_canopus.GetHostBallMap();

    // #ifdef DEBUG
    //                 utils::debug::printf("cb_B014_func \n");
    // #endif        

    if (sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR) {
        dsp_canopus.SetPcsTestPatternGeneratorConfig(4, 1, 1, regval >> 7 & 1); // bit7: rx Generator
    } else {
        dsp_canopus.SetHostUnframedTestPatternGeneratorConfig(
            tmp->hrx_mapping[sys_ddm.dsp_use_channel_1], prbsVal[regval >> 5 & 0b11],
            prbsVal[regval >> 5 & 0b11], regval >> 7 & 1);
        dsp_canopus.SetHostUnframedTestPatternGeneratorConfig(
            tmp->hrx_mapping[sys_ddm.dsp_use_channel_2], prbsVal[regval >> 5 & 0b11],
            prbsVal[regval >> 5 & 0b11], regval >> 7 & 1);
    }

    uint8_t lpbk_mode = sys_msa.internal_read(0x9061); // line far

    if (regval >> 10 & 1) { // bit10: loopback enable
        dsp_canopus.SetLoopbackMode(lpbk_mode, sys_ddm.dsp_use_channel_1, 1);
        dsp_canopus.SetLoopbackMode(lpbk_mode, sys_ddm.dsp_use_channel_2, 1);
    } else {
        dsp_canopus.SetLoopbackMode(lpbk_mode, sys_ddm.dsp_use_channel_1, 0);
        dsp_canopus.SetLoopbackMode(lpbk_mode, sys_ddm.dsp_use_channel_2, 0);
        for (int lane = 0; lane < 4; lane++) {
            dsp_canopus.SetLineEgressHighSrLaneAmplitude(lane, sys_ddm.ddm_other_inram.lane_amp_atte[lane]);
        }
    }

    if (sys_ddm.ddm_common_inram.dsp_mode == ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR) {
        dsp_canopus.SetPcsTestPatternCheckerConfig(4, 2, 1, regval >> 14 & 1); // bit14: tx checker
    } else {
        if (regval >> 14 & 1) {
            sys_msa.host_unframe_tx_prbs_clear();
        }
        dsp_canopus.SetHostUnframedTestPatternCheckerConfig(
            tmp->htx_mapping[sys_ddm.dsp_use_channel_1], prbsVal[regval >> 12 & 0b11],
            prbsVal[regval >> 12 & 0b11], regval >> 14 & 1);
        dsp_canopus.SetHostUnframedTestPatternCheckerConfig(
            tmp->htx_mapping[sys_ddm.dsp_use_channel_2], prbsVal[regval >> 12 & 0b11],
            prbsVal[regval >> 12 & 0b11], regval >> 14 & 1);
        sys_msa.hostUnframeCheckerEn = regval >> 14 & 1;
    }
    sys_msa.rxSquelchOnLOL = (regval >> 8 & 1) ? true : false; // set the flag to active dsp rx lol, mute ingress host lanes in faws

    sys_msa.theB014ValOld = sys_msa.internal_read(0xB014);
}

bool cb_B014(uint16_t regval, uint16_t oldVal) { // Host Lane Control // on-demand
    if (ec::dsp::dsp_is_ready()) {
        cb_B014_func(regval, oldVal);        
    }
    return true;
}
#endif 

// #if((HAS_UPLOAD == 1) && !defined(DEBUG)) // debug version has no upload for limited flash size
#if (HAS_UPLOAD == 1)

static uint8_t upload_type;
static uint16_t upload_block_size;
static uint16_t upload_rest_len;
static uint16_t upload_offset;
static uint16_t last_upload_rest_len;
static uint16_t last_upload_offset;
static uint8_t upload_n_cycles;
static canopus::IPHI_GetDiagnosticUnitCaptureData_rsp_t *capture_data;
static uint8_t *capture_data_buff;
static bool upload_is_started = false;
static uint8_t valid_data_elements;
static uint8_t remaining_pages;
static uint16_t remaining_cycles;

#define UPLOAD_TYPE_CONSTELLATION 7
void upload_send_block() {
    static uint8_t try_count = 0;

    if (((sys_msa.internal_read(0xB04A) >> 11) & 0b11) == 1) { // CRC error, retry
        upload_rest_len = last_upload_rest_len;
        upload_offset = last_upload_offset;
        try_count++;
        if (try_count > 3) {
            sys_msa.internal_write(0xB04A, 1 << 13);                   // send abort
            sys_msa.internal_bits_write(0xB050, 0b11 << 7, 0b01 << 7); // not Avaiable + Completed
            sys_msa.internal_write_bit(0xB04B, 15, 1);                 // set BLOCK READY, notice host to read
            return;
        }
    } else {
        try_count = 0;
    }

    int len = upload_rest_len >= upload_block_size ? upload_block_size : upload_rest_len;
    sys_msa.internal_write(0xBE00, len);
    int idx;
    for (int i = 0; i < len; i++) {
        idx = upload_offset + 2 * i;
        sys_msa.internal_write(0xBE01 + i, (capture_data_buff[idx] << 8) | capture_data_buff[idx + 1]);
    }
    uint32_t crc_accum = Crc32(DEFAULT_CRC32_INIT_VALUE, &(capture_data_buff[upload_offset]), len * 2);
    MSA::internal_write_uint32(0xBE01 + len, crc_accum, pdBIG_ENDIAN); 

    last_upload_rest_len = upload_rest_len;
    last_upload_offset = upload_offset;
    upload_rest_len -= len;
    upload_offset += len * 2;

    if (upload_rest_len > 0) {
        sys_msa.internal_bits_write(0xB050, 0b11 << 7, 0b10 << 7); // Avaiable + NOT Completed
    } else {
        if (remaining_pages == 0) {
            upload_n_cycles -= 1;
            if (upload_n_cycles == 0) {
                upload_is_started = false;                                 // upload is over
                sys_msa.internal_bits_write(0xB050, 0b11 << 7, 0b11 << 7); // Avaiable + Completed
            } else {
                sys_msa.internal_bits_write(0xB050, 0b11 << 7, 0b10 << 7); // Avaiable + NOT Completed
                upload_GetDiagnosticUnitCaptureData();                     // get next page of current cycle
            }
        } else {
            sys_msa.internal_bits_write(0xB050, 0b11 << 7, 0b10 << 7); // Avaiable + NOT Completed
            upload_GetDiagnosticUnitCaptureData();                     // get next page of current cycle
        }
    }
    sys_msa.internal_write_bit(0xB04B, 15, 1); // set BLOCK READY, notice host to read
}

bool cb_B04A(uint16_t regval, uint16_t oldVal) {
    if (!ec::dsp::dsp_is_ready()) {
        app::msa::MSA::write_command_error(0xB04A, regval, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR | mcu::mdio::VENDOR_ERROR_DSP_NOT_READY, true);
        sys_msa.internal_write(0xB04A, oldVal);
        return false;
    }

    sys_msa.internal_bits_write(0xB050, 0b11 << 7, 0b00 << 7); // NOT Avaiable + NOT Completed
    sys_msa.internal_write_bit(0xB04B, 15, 0);                 // clear BLOCK READY

    if (regval & (1 << 13)) { // abort
        upload_is_started = false;
    } else if (regval & (1 << 15)) { // start
        sys_msa.internal_write_bit(0xB04A, 15, 0); // self clear
        upload_is_started = true;
        upload_block_size = sys_msa.internal_read(0xB04B) & 0x7fff;
        if (upload_block_size > 0x80 || upload_block_size == 0) {
            upload_block_size = 0x80;
        }
        upload_type = regval & 0xf;
        if (upload_type == UPLOAD_TYPE_CONSTELLATION) { // if upload constellation
            upload_n_cycles = sys_msa.internal_read(0x90EF) + 1;        
            uint8_t signal_source = regval >> 4 & 0xf;
            if (signal_source < 1 || signal_source > 6) {
                upload_is_started = false;
                app::msa::MSA::write_command_error(0xB04A, regval, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR | mcu::mdio::VENDOR_ERROR_UPLOAD_INVALID_SIGNAL_SOURCE, true);
                sys_msa.internal_write(0xB04A, oldVal);
                return false;
            }
            if (signal_source == 6) { // 0x17:ADC, 0x67: FCR, 0x37: HDAC, 0x47:VDAC, 0x57: H-CFCR, 0x27: V-CFCR
                signal_source = CANOPUS_IPHI_DU_SIGNAL_SOURCE_DU_SIGNAL_SOURCE__FCR_OUTPUT; 
            }
            else if (signal_source == 2) {
                signal_source = CANOPUS_IPHI_DU_SIGNAL_SOURCE_DU_SIGNAL_SOURCE__V_CFCR_OUTPUT;
            }
            dsp_canopus.RunDiagnosticUnitCapture(signal_source);

            upload_GetDiagnosticUnitCaptureData();
            if (remaining_cycles < upload_n_cycles) {
                upload_n_cycles = remaining_cycles;
            }
            upload_send_block(); // first block
        } else { // unsupported upload_type
            upload_is_started = false;
            app::msa::MSA::write_command_error(0xB04A, regval, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR | mcu::mdio::VENDOR_ERROR_UPLOAD_INVALID_UPLOAD_TYPE, true);
            sys_msa.internal_write(0xB04A, oldVal);
            return false;
        }

    } else if (regval & (1 << 14)) { // read BLOCK DONE
        if (upload_is_started) {
            upload_send_block();
        }
    }

    sys_msa.internal_write_bit(0xB04A, 14, 0); // clear BLOCK Processed
    return true;
}

void upload_GetDiagnosticUnitCaptureData() {
    capture_data = dsp_canopus.GetDiagnosticUnitCaptureData();
    capture_data_buff = (uint8_t *)(&capture_data->data[0]);
    valid_data_elements = capture_data->valid_data_elements;
    remaining_cycles = capture_data->remaining_cycles;
    remaining_pages = capture_data->remaining_pages;
    app::ddm::DDM::changeDoubleWordOrder((uint8_t *)capture_data_buff, 4 * valid_data_elements);
    upload_rest_len = valid_data_elements * 2;
    upload_offset = 0;
    last_upload_offset = upload_offset;
    last_upload_rest_len = upload_rest_len;
}
#endif

float get_itla_grid(uint8_t msa_grid_spacing, uint16_t *value) {
    uint16_t val;
    float grid;
    switch (msa_grid_spacing) {
    case 0:
        val = 1000;
        grid = 100.0f;
        break;
    case 1:
        val = 500;
        grid = 50.0f;
        break;
    case 2:
        val = 330;
        grid = 33.0f;
        break;
    case 3:
        val = 250;
        grid = 25.0f;
        break;
    case 4:
        grid = 12.5f;
        val = 125;
        break;
    case 5:
        grid = 6.25f;
        val = 1; // for our ITLA has no 6.25 Ghz grid, use 0.1 Ghz insteadly
        break;
    }
    *value = val;
    return grid;
}
/*0xB400 - 0xB500*/


// B420-B42F Network Lane n RX Channel Control
bool cb_B400(uint16_t regval, uint16_t oldVal) { // Network Lane n TX Channel Control
    // if (regval == oldVal) return false;
    NETWORK_TX_RX_CH_CTRL b400Val, b400LocalVal;
    b400Val.word = regval;
    uint16_t val = 0;
    float grid = get_itla_grid(b400Val.bit.gridSpacing, &val);

    // check channelNo_RW first
    auto minMHz = app::msa::MSA::getNvrMinLaserFrequency(); // C++ min:190.675f   C min: 191.3
    auto maxMHz = app::msa::MSA::getNvrMaxLaserFrequency(); // C++ max:196.675f;  C max: 196.05
    auto itla_MHz = (int)(grid * 1000) * (b400Val.bit.channelNo_RW - 1) + minMHz;
    if (itla_MHz < minMHz || itla_MHz > maxMHz) {
        app::msa::MSA::write_command_error(0xB400, regval, 1 << mcu::mdio::COMMAND_ERROR_STATUS_OUT_OF_RANGE, true);
        sys_msa.internal_write(0xB400, oldVal);
        sys_msa.internal_write(0xB420, oldVal);
#ifdef DEBUG
        utils::debug::printf("invalid grid or channel, itla_MHz=%x, minMHz=%x, maxMHz=%x \n", itla_MHz, minMHz, maxMHz);
#endif
        return false;
    }

    if (task_fsm.is_Transient()) {
        app::msa::MSA::write_command_error(0xB400, regval, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0xB400, oldVal);
        sys_msa.internal_write(0xB420, oldVal);
        return false;
    }

    if (task_fsm.is_LowPwr()) {
        return true;
    }

    if (task_fsm.is_Ready()) {
        apc.active(false);
        app::vio::AOUT tx_voa(app::vio::AOUT::ID::TX_VOA_DAC);
        // tx_voa.aval(app::ddm::DDM::TX_VOA_SHUTDOWN); // turn off TXVOA
        tx_voa.aval(sys_ddm.tx_voa_shutdown);
        sys_msa.internal_write(0xb4a0, -4000);
        sys_msa.internal_write(0xb330, -4000);
    }

    imc_abc.service(0);

    // utils::imc::IMC_CDM_DRV imc_cdm_drv;
    // imc_cdm_drv.squelch_all(true);

    // app::vio::DIO itla_dis(app::vio::DIO::ITLA_DIS);
    // itla_dis.state(app::vio::DIO::State::LOW);
    // app::msa::MSA::internal_write_bit(0x9008, 3, 0);
    cb_B400_sub(regval, oldVal);
    // itla_dis.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(50);
    itla.write(oc::itla::ITLA::CMD_RESET_ENABLE, 8);
    // while (itla.wip())
    //     ;  
    
    utils::rtos::delay(5000);

    // app::msa::MSA::internal_write_bit(0x9008, 3, 1);
    // app::msa::MSA::internal_write_bit(0x9009, 1, 1);

    // adjust cdm bias wenyang
    app::vio::AOUT ph_xi_dac(app::vio::AOUT::PH_XI_DAC);
    app::vio::AOUT ph_xq_dac(app::vio::AOUT::PH_XQ_DAC);
    app::vio::AOUT ph_xp_dac(app::vio::AOUT::PH_XP_DAC);
    app::vio::AOUT ph_yi_dac(app::vio::AOUT::PH_YI_DAC);
    app::vio::AOUT ph_yq_dac(app::vio::AOUT::PH_YQ_DAC);
    app::vio::AOUT ph_yp_dac(app::vio::AOUT::PH_YP_DAC);
    ph_xi_dac.aval(sys_ddm.ddm_other_inram.default_ph_xi_dac);
    ph_xq_dac.aval(sys_ddm.ddm_other_inram.default_ph_xq_dac);
    ph_xp_dac.aval(sys_ddm.ddm_other_inram.default_ph_xp_dac);
    ph_yi_dac.aval(sys_ddm.ddm_other_inram.default_ph_yi_dac);
    ph_yq_dac.aval(sys_ddm.ddm_other_inram.default_ph_yq_dac);
    ph_yp_dac.aval(sys_ddm.ddm_other_inram.default_ph_yp_dac);

    app::vio::AOUT soa_dac(app::vio::AOUT::ID::SOA_DAC);
    soa_dac.aval(sys_ddm.get_soa_by_frequency(sys_ddm.itla_thz));   
    imc_abc.service(0x3f);
    // app::msa::MSA::wait_abc_is_ready(90); // old is 60
    app::msa::MSA::wait_itla_abc_is_ready(90); // old is 60

    // imc_cdm_drv.squelch_all(false);

    if (task_fsm.is_Ready()) {
        apc.target(apc.target());
        utils::rtos::delay(5);
        apc.active(true);
        utils::rtos::delay(50);
    }
    sys_msa.internal_write(0x9007, 0);
    sys_msa.internal_bits_write(0x9009, 0b1111 << 2, 0); // clear bit 5-2

    sys_msa.internal_write(0xB420, regval); // RX control register = TX

    return true;
}

bool cb_B400_sub(uint16_t regval, uint16_t oldVal) { // Network Lane n TX Channel Control
    NETWORK_TX_RX_CH_CTRL b400Val, b400LocalVal;
    b400Val.word = regval;

    uint16_t val = 0;
    float grid = get_itla_grid(b400Val.bit.gridSpacing, &val); // get grid by msa bit

    // check channelNo_RW first
    auto minMHz = app::msa::MSA::getNvrMinLaserFrequency(); // C++ min:190.675f   C min: 191.3
    auto maxMHz = app::msa::MSA::getNvrMaxLaserFrequency(); // C++ max:196.675f;  C max: 196.05
    auto itla_MHz = (int)(grid * 1000) * (b400Val.bit.channelNo_RW - 1) + minMHz;
    if (itla_MHz < minMHz || itla_MHz > maxMHz) {
#ifdef DEBUG
        utils::debug::printf("grid or channel err!,itla_MHz=%x, minMHz=%x, maxMHz=%x \n", itla_MHz, minMHz, maxMHz);
#endif
    }
    sys_ddm.itla_thz = itla_MHz / 1000000.0f;

    // app::vio::DIO itla_dis(app::vio::DIO::ITLA_DIS);
    // itla_dis.state(app::vio::DIO::State::LOW);
    uint32_t uInt32Value;
    if (val != ((uInt32Value = itla.read(oc::itla::ITLA::CMD_GRID)) & 0xFFFF)) {
        if (uInt32Value != ITLA_RETURN_ERROR) {
            itla.write(oc::itla::ITLA::CMD_GRID, val); // ghz part
            itla.write(oc::itla::ITLA::CMD_GRID2, 0);  // mhz part
            itla.change_channel(b400Val.bit.channelNo_RW, (int)(grid * 1000));
        } else {
#ifdef DEBUG      
            utils::debug::printf("CMD_GRID error \n");
#endif               
        }
    } else if (0 != b400Val.bit.channelNo_RW) {
        itla.change_channel(b400Val.bit.channelNo_RW, (int)(grid * 1000));
    }

    itla.refreshRegister();
    oc_cdm.change_vb();
    return true;
}

bool cb_B410(uint16_t regval,
             uint16_t oldVal) { // Tx desired ouput power, use voa after cal
    int16_t val;
    val = (int16_t)regval;
    if (val < -7000 || val > 1000) {
        app::msa::MSA::write_command_error(0xB410, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_OUT_OF_RANGE, true); // DR#623
        sys_msa.internal_write(0xB410, (int16_t)oldVal);
        return false;
    }
    float target;
    target = (float)(val / 100.0f);
    sys_ddm.txPowerTarget = target;

    if (!task_fsm.is_Ready()) {
        return true;
    }
    apc.active(false);
    apc.target(target);
    utils::rtos::delay(5);
    apc.active(true);
    utils::rtos::delay(50);
    return true;
}

bool cb_B420(uint16_t regval, uint16_t oldVal) {
    if (cb_B400(regval, oldVal)) {
        sys_msa.internal_write(0xB400, regval);
        return true; 
    }
    return false;
}

bool cb_B430(uint16_t regval, uint16_t oldVal) { // set Tx Fine Tune Frequency
    itla.write(oc::itla::ITLA::CMD_FINE_TUNE_FREQUENCY, regval);
    sys_msa.internal_write(0xB440, regval); // copy to rx
    sys_hrc.wait_us(50 * 1000);
    itla.refreshRegister();
    return true;
}

bool cb_B440(uint16_t regval, uint16_t oldVal) {
    return cb_B430(regval, oldVal);
}

// 1, 2, 3, 4.5, 6, 8, 10.5, 14, 20db,  inphi pre emp
bool cb_B64x(uint16_t regAddr, uint16_t regVal, uint16_t oldVal) { // inphi just support host ingress pre emp
    if ((regAddr < 0xB640) || (regAddr > 0xB647)) {
        app::msa::MSA::write_command_error(regAddr, regAddr, 1 << mcu::mdio::COMMAND_ERROR_STATUS_OUT_OF_RANGE, true);
        sys_msa.internal_write(regAddr, oldVal);
        return false;
    }

    if (!ec::dsp::dsp_is_ready()) {
        app::msa::MSA::write_command_error(regAddr, regAddr, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(regAddr, oldVal);
        return false;
    }

    uint8_t lane = regAddr - 0xB640;
    if (regVal >> 14 & 1) {
        dsp_canopus.RelinkHostEgress(lane);
        sys_msa.internal_write_bit(regAddr, 14, 0); // self clear
    }
    if (regVal >> 13 & 1) {
        sys_msa.getHostRXStatusData(lane);
        sys_msa.internal_write_bit(regAddr, 13, 0); // self clear
    }

    return true;
}

// uint8_t MSA::_cfp_nvr[CFP_NVR_SIZE];
uint8_t MSA::_vendor_nvr[CFP_VEDNOR_NVR_SIZE] __attribute__((section(".state_hitless")));
uint8_t MSA::_user_nvr[CFP_USER_NVR_SIZE] __attribute__((section(".state_hitless")));
uint16_t MSA::_module_vr1[MODULE_VR1_SIZE] __attribute__((section(".state_hitless")));
uint16_t MSA::_network_vr1[NETWORK_VR1_SIZE] __attribute__((section(".state_hitless")));
uint16_t MSA::_network_vr2[NETWORK_VR2_SIZE] __attribute__((section(".state_hitless")));
uint16_t MSA::_host_vr1[HOST_VR1_SIZE] __attribute__((section(".state_hitless")));
uint16_t MSA::_network_pm_vr2[NETWORK_PM_VR2_SIZE] __attribute__((section(".state_hitless")));
// uint16_t MSA::_bulk_data_vr[BULK_DATA_SIZE];
uint16_t MSA::_vendor_private[VENDOR_PRIVATE_SIZE] __attribute__((section(".state_hitless")));


uint16_t MSA::_ext_vendor_private[EXT_VENDOR_PRIVATE_SIZE] __attribute__((section(".state_hitless")));
uint16_t MSA::_vendor_0x9600[VENDOR_0x9600_SIZE] __attribute__((section(".state_hitless")));
uint16_t MSA::_vendor_0x9700[VENDOR_0x9700_SIZE] __attribute__((section(".state_hitless")));
uint16_t MSA::_vendor_0x9800[VENDOR_0x9800_SIZE] __attribute__((section(".state_hitless")));

uint16_t MSA::_vendor_0xD800[VENDOR_0xD800_SIZE] __attribute__((section(".state_hitless")));

uint8_t MSA::_v807f __attribute__((section(".state_hitless")));
uint8_t MSA::_v81ff __attribute__((section(".state_hitless")));
// uint16_t MSA::_v9f02 = 0;

MSA::MSA() {
    // _cfp_nvr_ptr = (uint8_t *)0x3E000;
    _cfp_nvr_ptr = (uint8_t *)mcu::flash::FLASH::NVR_ADDR_ON_MCU;

    _cfp_cfg_common_ptr = (uint16_t *)&sys_ddm.ddm_common_inram;
    _cfp_cfg_other_ptr = (uint16_t *)&sys_ddm.ddm_other_inram;

    _module_vr1[0xb04c - MODULE_VR1_BASEADDR] =
        0x80; // maximum upgrade block size 128*2 = 256 bytes
    _module_vr1[0xb04d - MODULE_VR1_BASEADDR] =
        0x100; // MDIO upgrade ready time 1*5s
}

void MSA::regs_init() {
#ifdef DEBUG
    utils::debug::printf("regs_init...\n");
#endif
    uint8_t i;
    uint16_t val;

    // USER NVR Initialize
    restore_user_nvr();

    // vendor NVR Init
    init_vendor_nvr();

    // internal_write(0xb050, 1 << 15); // Module Ready for MDIO Write  // move it at the end
    // internal_bits_write(0x9008, 0b111, 0b111);
    internal_write_bit(0x9008, 0, 1);

    // for the registers which has no relational config item
    internal_write(0xb00b, pmInterval << 4); // bit13 TX FEC, BIT12 RX FEC, BIT4-9 PM INTERVAL

    internal_write(0xb007, 0x0001);
    internal_write(0xb008, 0x0003);
    internal_write(0xb009, 0x0002);
    internal_write(0xb00a, 0x0001);
    internal_write(0xb011, 0x0200);
    internal_write(0xb012, 0x0200);
    sys_msa.theB011ValOld = 0x0200;
    sys_msa.theB012ValOld = 0x0200;
    sys_msa.theB014ValOld = 0;
    internal_write(0xb028, 0x006a);
    internal_write(0xb029, 0xa7f8);
    internal_write(0xb02a, 0x0062);
    internal_write(0xb02b, 0x0fff);
    internal_write(0xb02c, 0x00ff);
    internal_write(0xb04d, 2 << 8); // MDIO upgrade ready time = 2 * 5 seconds

    for (i = 0; i < 16; i++) {
        internal_write(0xb1e0 + i, 0xffff);
    }
    for (i = 0; i < 16; i++) {
        internal_write(0xb1f0 + i, 0xffff);
    }
    for (i = 0; i < 16; i++) {
        internal_write(0xb200 + i, 0xe0dc);
    }

    val = MSA::get_grid_by_nvr() << 13 | 1; // 0xA001
    for (i = 0; i < 16; i++) {
        internal_write(0xb400 + i, val); // TX Channel Control, default A001, 6.25G CH=1 190.7125THz
        internal_write(0xb420 + i, val); // RX Channel Control, same as TX
    }
    for (i = 0; i < 16; i++) {
        internal_write(0xb620 + i, 0x0001);
    }

    val = 0;
    mcu::gpio::Pin tx_dis(mcu::gpio::ID::TX_DIS);
    if (mcu::gpio::State::HIGH == tx_dis.state()) {
        val |= 1 << 5;
    }
    mcu::gpio::Pin low_pwr(mcu::gpio::ID::LOW_PWR_MAIN);
    if (mcu::gpio::State::HIGH == low_pwr.state()) {
        val |= 1 << 4;
    }
    internal_write(0xb010, val);

    MSA::internal_write(0x9000, sys_msa.anyNvrPasswordIsVerified() << 0);
    MSA::internal_write(0xD800, sys_msa.vendorNvrPasswordVerified << 0);
        
}

/*****        Firmware Upgrade   Design     *****/

// upgrade bulk data trigger
bool cb_B04C(uint16_t regval, uint16_t oldVal) {
    B04CVAL b04cVal;
    b04cVal.word = sys_msa.internal_read(0xB04c);
    if (1 == b04cVal.bit.upgradeBlockReady_RWSC) { // block ready
        sys_msa.fw_block_done();

        // clear B04C Bit15, host can write next block
        b04cVal.bit.upgradeBlockReady_RWSC = 0;
        sys_msa.internal_write(0xB04c, b04cVal.word);
    }
    return true;
}

// upgrade control trigger
bool cb_B04D(uint16_t regval, uint16_t oldVal) {
    sys_msa.internal_bits_write(0xB051, 0b11 << 14, (uint16_t)app::msa::MSA::UPGRADE_COMMAND_STATUS::IN_PROGRESS << 14);

    uint8_t res = 0;
    switch ((regval >> 12) & 0xf) {
    case 1: // download start
        res = sys_msa.fw_download_start();
        break;
    case 2: // download complete
        res = sys_msa.fw_download_complete();
        break;
    case 3: // run image A
        res = sys_msa.run_image_A();
        break;
    case 4: // run image B
        res = sys_msa.run_image_B();
        break;
    case 5: // abort image download
        res = sys_msa.fw_download_abort();
        break;
    case 6: // copy img A to B
        res = sys_msa.copy_image_AB();
        break;
    case 7: // copy img B to A
        res = sys_msa.copy_image_BA();
        break;
    case 8: // commit img A
        res = sys_msa.commit_image_A();
        break;
    case 9: // commit img B
        res = sys_msa.commit_image_B();
        break;
    }

    sys_msa.internal_bits_write(0xB051, 0b11 << 14, res << 14);

    return true;
}

void MSA::image_state(IMAGE_STATE state) {
    #if MCUFLASH_STATE
    //mcu-flash
    mcu_flash.write_flash_page_item( mcu::flash::FLASH::INACTIVE_LAST_3rd_PAGE_ADDRESS, 
                                     (uint8_t)(mcu::flash::FLASH::PAGE_L3rd_ID::IMAGE_USTATE),
                                     (uint64_t)state,
                                     (uint8_t)(mcu::flash::FLASH::PAGE_L3rd_ID::ID_MAX));
    mcu_flash.write_flash_page_item( mcu::flash::FLASH::ACTIVE_LAST_3rd_PAGE_ADDRESS, 
                                     (uint8_t)(mcu::flash::FLASH::PAGE_L3rd_ID::IMAGE_USTATE),
                                     (uint64_t)state,
                                     (uint8_t)(mcu::flash::FLASH::PAGE_L3rd_ID::ID_MAX));
    #else
    //ex-flash
    s25fl064.msa_upgrade_flags_write((uint8_t)state);
    #endif
#ifdef DEBUG
    utils::debug::printf("IMAGE_STATE : %s\n", state_str[(uint16_t)state]);
#endif
}

MSA::IMAGE_STATE MSA::image_state() {
    uint8_t res = 0xff; 
    #if MCUFLASH_STATE
    //mcu-flash 
    res = *((uint8_t*)mcu::flash::FLASH::IMAGE_UPGRADE_STATE);  
    #else
    //ex-flash 
    s25fl064.read(  bd::flash::S25FL064::MSA_UPGRADE_FLAGS_ADDR +     
                    bd::flash::S25FL064::MSA_UPGRADE_FLAG_IMAGE_STATE,
                    &res, 1);
    #endif
    return res == 0xff? MSA::IMAGE_STATE::INIT : MSA::IMAGE_STATE(res);
    
}
bool MSA::image_state_is_SA(){
    uint16_t img_state = (uint16_t)image_state();
    if(0 < img_state &&  5 >= img_state)    return true;
    return false;
}
bool MSA::image_state_is_SB(){
    uint16_t img_state = (uint16_t)image_state();
    if(6 < img_state &&  10 >= img_state)    return true;
    return false;
}
void MSA::image_state_init(){
    sys_hrc.wait_us(1000);  //wait for FEECON1 refresh
    mcu::flash::FLASH::IMAGE_NO active_img = mcu_flash.image_running_at();
    mcu::flash::FLASH::IMAGE_NO commit_img = mcu_flash.image_committed_at();
    // trial_run 
    if (a_cfp2::trial_run_state_flag){
#ifdef DEBUG
        utils::debug::printf("trial_run state init \n");
#endif
        //version check?

        mcu_flash.running_flag_set();
        mcu_flash.commit_flag_set();
        if (mcu::flash::FLASH::IMAGE_NO::IMAGE_A == active_img){ //RUN(A) from B
            if(mcu::flash::FLASH::IMAGE_NO::IMAGE_A ==commit_img){
                image_state(IMAGE_STATE::SA3);
            } else {
                image_state(IMAGE_STATE::SB4);
            }            
        }else { //RUN(B) from A
            if(mcu::flash::FLASH::IMAGE_NO::IMAGE_B ==commit_img){
                image_state(IMAGE_STATE::SB3);
            } else {
                image_state(IMAGE_STATE::SA4);
            }                       
        }
        a_cfp2::trial_run_state_flag=false;
        internal_bits_write(0xb051, 0b11 << 14, (uint16_t)UPGRADE_COMMAND_STATUS::COMPLETED << 14);
        return;
    }
    //normal
    mcu_flash.running_flag_set();
    mcu_flash.commit_flag_set();

    STATEVAL state_val;
    state_val.word = 0;

    state_val.bit.state_Running_A = (uint16_t)(mcu::flash::FLASH::IMAGE_NO::IMAGE_A == active_img);
    state_val.bit.state_Running_B = (uint16_t)(mcu::flash::FLASH::IMAGE_NO::IMAGE_B == active_img);
    state_val.bit.state_Commited_A = (uint16_t)(mcu::flash::FLASH::IMAGE_NO::IMAGE_A == commit_img);
    state_val.bit.state_Commited_B = (uint16_t)(mcu::flash::FLASH::IMAGE_NO::IMAGE_B == commit_img);
    state_val.bit.state_Valid_A = mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A);
    state_val.bit.state_Valid_B = mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B);
    // state_val.bit.state_Version = utils::version::image_A_version()==utils::version::image_B_version()? 1: 0;//remove version judge
#ifdef DEBUG
    utils::debug::printf("state_val = 0x%x \n", state_val.word);
#endif    
    switch(state_val.word & 0b111111)
    {
    case 0b000111:{
        image_state(IMAGE_STATE::SA1);
    } break;
    case 0b100111:{
        // image_state(IMAGE_STATE::SA3);
        if(image_state() == IMAGE_STATE::SA5) {
            image_state(IMAGE_STATE::SA5); 
        } else if(image_state() == IMAGE_STATE::SA3 || image_state() == IMAGE_STATE::SA4/*BM high may cause to this state*/ ) {
            image_state(IMAGE_STATE::SA3); 
        } else {
            image_state(IMAGE_STATE::INIT);
        } 
    } break;
    case 0b101110:{
        image_state(IMAGE_STATE::SA4);/*BM high may cause to this state*/
    } break;

    case 0b111000:{
        image_state(IMAGE_STATE::SB1);
    } break;
    case 0b111100:{
        if(image_state() == IMAGE_STATE::SB5) {
            image_state(IMAGE_STATE::SB5); 
        } else if(image_state() == IMAGE_STATE::SB3 || image_state() == IMAGE_STATE::SB4/*BM high may cause to this state*/ ) {
            image_state(IMAGE_STATE::SB3); 
        } else {
            image_state(IMAGE_STATE::INIT);
        }
    } break;
    case 0b110101:{
        image_state(IMAGE_STATE::SB4);/*BM high may cause to this state*/
    } break;
    default: //unknown err
        image_state(IMAGE_STATE::INIT);
        break;
    }
    // re-initialize state if unknown err
    if (IMAGE_STATE::INIT == image_state()){ 
#ifdef DEBUG
        utils::debug::printf("re-initialize state, state_val = %x \n", state_val.word);
#endif
        internal_write(0xB051,0);
        // re-commit the active image
        mcu_flash.commit_image(active_img);

        mcu_flash.running_flag_set();
        // imc_flash.running_flag_set();   //remove imc while initializing
  
        if (mcu::flash::FLASH::IMAGE_NO::IMAGE_A == active_img){
            image_state(IMAGE_STATE::SA1);            
            mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);    // Image A: Valid
            mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,false);   // Image B: no image            
            
            // imc_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);    // Image A: Valid   
            // imc_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,false);   // Image B: no image
        } else {
            image_state(IMAGE_STATE::SB1);
            mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);    // Image B: Valid
            mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,false);   // Image A: no image

            // imc_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);    // Image B: Valid
            // imc_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,false);   // Image A: no image
        }
    } 
}


static NPSBF npsbf;

uint8_t MSA::fw_download_start() {
    if (IMAGE_STATE::SA4 == image_state() || IMAGE_STATE::SB4 == image_state()) {
        internal_bits_write(0xB051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::OTHER_ERROR);
        return (uint8_t)UPGRADE_COMMAND_STATUS::FAILED; 
    }
#ifdef DEBUG
    utils::debug::printf("fw_download_start() \n");
#endif
    //initialize upgrade_variables
    memset(&npsbf, 0, sizeof(npsbf));

    imc_upgrade.upgrade_start();
    mcu_flash.erase_standby_all();

    // memset(sys_ddbg._regs + BULK_DATA_REDEFINE_OFFSET, 0, 2 * (sys_ddbg.DDB_SIZE - BULK_DATA_REDEFINE_OFFSET)); // use sys_ddbg.regs buf for BC00 area
    memset(REGS_MEMORY_ADDR(0xBC00), 0, 2 * (sys_ddbg.DDB_SIZE - BULK_DATA_REDEFINE_OFFSET)); // use sys_ddbg.regs buf for BC00 area

    //update the state and 0xb051
    if (mcu::flash::FLASH::IMAGE_NO::IMAGE_A == mcu_flash.image_running_at()) {
        image_state(IMAGE_STATE::SA2); 
        mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,false);   // Image B: no image

    } else if (mcu::flash::FLASH::IMAGE_NO::IMAGE_B == mcu_flash.image_running_at()) {
        image_state(IMAGE_STATE::SB2);
        mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,false);   // Image A: no image
    }

    return (uint8_t)UPGRADE_COMMAND_STATUS::COMPLETED; // success
}

void MSA::fw_block_done() {
    if (IMAGE_STATE::SA2 != image_state() && IMAGE_STATE::SB2 != image_state()) {
        internal_bits_write(0xB051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::OTHER_ERROR);
        internal_bits_write(0xb051, 0b11 << 14, (uint16_t)UPGRADE_COMMAND_STATUS::FAILED << 14);
        return; //upgrade_data only while STATE_S2 
    }
#ifdef DEBUG
    utils::debug::printf("fw_block_done()\n");
#endif
    // uint16_t len = sys_ddbg._regs[BULK_DATA_REDEFINE_OFFSET]; // little-endian, old
    uint16_t len = internal_read_sub(0xBC00, REG_TYPE::BULK_DATA_VR); // little-endian
    uint8_t error_code;
    // 1. check upgrade data block crc(big-endian)
    if (!app::msa::MSA::DISABLE_CRC_EN()) {
        uint32_t crc_accum = DEFAULT_CRC32_INIT_VALUE;
        crc_accum = Crc32_16bit(crc_accum, REGS_MEMORY_ADDR(0xBC01), len);  //buck data block crc check
        // crc_accum = Crc32_16bit(crc_accum, &(sys_ddbg._regs[BULK_DATA_REDEFINE_OFFSET + 1]), len);   //buck data block crc check

#ifdef DEBUG
        utils::debug::printf("npsbf.block_nr %d, crc_accum = 0x%x\n", npsbf.block_nr+1, crc_accum);
#endif
        // if (((crc_accum & 0xFFFF) != sys_ddbg._regs[len + BULK_DATA_REDEFINE_OFFSET + 2]) || ((crc_accum >> 16) != sys_ddbg._regs[len + BULK_DATA_REDEFINE_OFFSET + 1])) {
        if (MSA::internal_read_uint32(0xBC01 + len, pdBIG_ENDIAN) != crc_accum) {
#ifdef DEBUG
            utils::debug::printf("crc error, need retry\n");
#endif
            internal_bits_write(0xb051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::CRC_IMAGE_ERROR); // set crc error
            internal_bits_write(0xb051, 0b11 << 14, (uint16_t)UPGRADE_COMMAND_STATUS::FAILED << 14);
            return;
        }
#ifdef DEBUG
        utils::debug::printf("npsbf.block_nr %d :crc correct\n", npsbf.block_nr+1);
#endif        
        internal_bits_write(0xb051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::NO_ERROR); // clear crc error
    }
    // 2. swap upgrade data(0xBC01~) to little-endian
    sys_ddbg.swap_big_endian_to_little(BULK_DATA_REDEFINE_OFFSET + 1, len);

    // 3. check nbsbf header(block0)
    if (0 == npsbf.block_nr) {  // first block(header)
        // 3.1 get header info 
        npsbf.header_identifier = MSA::internal_read_uint32(0xBC01, pdLITTLE_ENDIAN);
        npsbf.header_revision = MSA::internal_read(0xBC03);
        npsbf.header_component_valid_flags = MSA::internal_read(0xBC04);
        uint16_t curr_block_start = 0;
        uint16_t curr_block_end = 0;
        for(uint8_t idx=0; idx< npsbf_component::IDX_MAX; idx++) {
            if((npsbf.header_component_valid_flags >>idx) & 0x1) {
                npsbf.components[idx].is_valid = 1;
                npsbf.components[idx].revision = MSA::internal_read_uint32(0xBC05 + 6*idx, pdLITTLE_ENDIAN);
                npsbf.components[idx].len = MSA::internal_read_uint32(0xBC07 + 6*idx, pdLITTLE_ENDIAN);
                npsbf.components[idx].crc32 = MSA::internal_read_uint32(0xBC09 + 6*idx, pdLITTLE_ENDIAN);
                curr_block_start = curr_block_end +1;
                curr_block_end = curr_block_start + (uint16_t)((npsbf.components[idx].len + 255) /256) -1;
                npsbf.components[idx].blocks_start = curr_block_start;
                npsbf.components[idx].blocks_end = curr_block_end;
                npsbf.max_block_size = curr_block_end;
            }
        }
        //3.2 check bin valid
        npsbf.format_is_valid = 1; //initial
        if (npsbf.header_identifier != NPSBF_MAGIC_WORD) {
            goto err;
        }
        if ((npsbf.components[npsbf_component::IDX_MAIN].is_valid ==1) 
            && npsbf.components[npsbf_component::IDX_MAIN].len > mcu::flash::FLASH::MAX_DOWNLOAD_CODE_SIZE) {
            goto err;
        }
        if ((npsbf.components[npsbf_component::IDX_SLAVE].is_valid ==1) 
            && npsbf.components[npsbf_component::IDX_SLAVE].len > mcu::flash::FLASH::MAX_DOWNLOAD_CODE_SIZE) {
            goto err;
        }
        if((npsbf.components[npsbf_component::IDX_DSP].is_valid ==1) 
            && (npsbf.components[npsbf_component::IDX_DSP].len > 0x200000)) {
            goto err;
        }
        if((npsbf.components[npsbf_component::IDX_ITLA].is_valid ==1) 
            && (npsbf.components[npsbf_component::IDX_ITLA].len > 0x100000)) {
            goto err;
        }
        #if 0
        if((npsbf.components[npsbf_component::IDX_CONFIG].is_valid ==1) 
            && (npsbf.components[npsbf_component::IDX_CONFIG].len > 0x100000)) {
            goto err;
        }
        if((npsbf.components[npsbf_component::IDX_NVR].is_valid ==1) 
            && (npsbf.components[npsbf_component::IDX_NVR].len > 0x100000)) {
            goto err;
        }
        #endif
        // 3.3 erase flash
        //erase main-mcu
        if(1 == npsbf.components[npsbf_component::IDX_MAIN].is_valid) {
            mcu_flash.erase_standby_all();
        }
        //erase slave-mcu
        if(1 == npsbf.components[npsbf_component::IDX_SLAVE].is_valid) {
            imc_flash.erase_standby_all();
        }
        //erase dsp
        if(1 == npsbf.components[npsbf_component::IDX_DSP].is_valid) {
            s25fl064.erase_stored_fw_image(npsbf.components[npsbf_component::IDX_DSP].len + bd::flash::S25FL064::DSP_HEADER_LEN); //bin and header[0x100]
        }
        //erase ITLA
        if(1 == npsbf.components[npsbf_component::IDX_ITLA].is_valid) {
        #if HAS_ITLA_DOWNLOAD
            if (!itla.download_start()) {
                // error_code = 63;
                goto err;
            } 
        #endif
        }
        //erase config
        if(1 == npsbf.components[npsbf_component::IDX_CONFIG].is_valid) {
        }
        //erase NVR
        if(1 == npsbf.components[npsbf_component::IDX_NVR].is_valid) {
        }
    }

    if (0 == npsbf.format_is_valid){
        goto err;
    }
    // 4. download each component to flash by block(0x100)
    if (1==npsbf.format_is_valid){
        //main-mcu
        if(1 == npsbf.components[npsbf_component::IDX_MAIN].is_valid 
            && npsbf.block_nr >= npsbf.components[npsbf_component::IDX_MAIN].blocks_start
            && npsbf.block_nr <= npsbf.components[npsbf_component::IDX_MAIN].blocks_end) { /*npsbf.block_nr: 1 ~ npsbf_master_blocks*/
            
            uint32_t stored_addr = mcu::flash::FLASH::INACTIVE_IMAGE_BASE + (npsbf.block_nr - npsbf.components[npsbf_component::IDX_MAIN].blocks_start) * 0x100;
            mcu_flash.write_words_flow(stored_addr, REGS_MEMORY_ADDR(0xBC01), 256 / 2);                    
        }
        //slave-mcu
        if(1 == npsbf.components[npsbf_component::IDX_SLAVE].is_valid
            && npsbf.block_nr >= npsbf.components[npsbf_component::IDX_SLAVE].blocks_start
            && npsbf.block_nr <= npsbf.components[npsbf_component::IDX_SLAVE].blocks_end) { /*npsbf.block_nr: npsbf_master_blocks+1 ~ npsbf_master_blocks +npsbf_slave_blocks*/

            while (1) {
                if (imc_upgrade.block_done(256 / 2, REGS_MEMORY_ADDR(0xBC01))) {
                    break;
                }
            }
        }
        //dsp
        if(1 == npsbf.components[npsbf_component::IDX_DSP].is_valid
            && npsbf.block_nr >= npsbf.components[npsbf_component::IDX_DSP].blocks_start
            && npsbf.block_nr <= npsbf.components[npsbf_component::IDX_DSP].blocks_end) { 

            uint32_t stored_addr = s25fl064.get_fw_stored_address();
            stored_addr +=  bd::flash::S25FL064::DSP_HEADER_LEN + (npsbf.block_nr - npsbf.components[npsbf_component::IDX_DSP].blocks_start) * 0x100; //program from 0x100(reserved for header)
            s25fl064.program(stored_addr, (uint8_t *)REGS_MEMORY_ADDR(0xBC01), 256);
        }
        //itla
        if(1 == npsbf.components[npsbf_component::IDX_ITLA].is_valid
            && npsbf.block_nr >= npsbf.components[npsbf_component::IDX_ITLA].blocks_start
            && npsbf.block_nr <= npsbf.components[npsbf_component::IDX_ITLA].blocks_end) { 
        #if HAS_ITLA_DOWNLOAD      
            uint16_t rest_len;
            if ((npsbf.block_nr - npsbf.components[npsbf_component::IDX_ITLA].blocks_start + 1) * 256 > npsbf.components[npsbf_component::IDX_ITLA].len) {
                rest_len = npsbf.components[npsbf_component::IDX_ITLA].len % 256;                   
            } else {
                rest_len = 256;
            }
            if (!itla.download_block((uint8_t *)REGS_MEMORY_ADDR(0xBC01), rest_len)) {
                // error_code = 95;
                goto err;
            }
        #endif  
        }
        //config
        if(1 == npsbf.components[npsbf_component::IDX_CONFIG].is_valid
            && npsbf.block_nr >= npsbf.components[npsbf_component::IDX_CONFIG].blocks_start
            && npsbf.block_nr <= npsbf.components[npsbf_component::IDX_CONFIG].blocks_end) { 
        }
        //nvr
        if(1 == npsbf.components[npsbf_component::IDX_NVR].is_valid
            && npsbf.block_nr >= npsbf.components[npsbf_component::IDX_NVR].blocks_start
            && npsbf.block_nr <= npsbf.components[npsbf_component::IDX_NVR].blocks_end) { 
        }
        if(npsbf.block_nr > npsbf.max_block_size) { 
            internal_bits_write(0xb051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::OTHER_ERROR);
            internal_bits_write(0xb051, 0b11 << 14, (uint16_t)UPGRADE_COMMAND_STATUS::FAILED << 14);
            return;
        }
#ifdef DEBUG
        utils::debug::printf("npsbf.block_nr:%d finished\n", npsbf.block_nr);
#endif 
        npsbf.block_nr++;
    }
    internal_bits_write(0xb051, 0b11 << 14, (uint16_t)UPGRADE_COMMAND_STATUS::COMPLETED << 14);
    return;
err:
    // npsbf.format_is_valid = 0;
    memset(&npsbf, 0, sizeof(npsbf));
    // sys_msa.internal_write(0x90B9, error_code);
    internal_bits_write(0xb051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::BAD_IMAGE_ERROR);
    internal_bits_write(0xb051, 0b11 << 14, (uint16_t)UPGRADE_COMMAND_STATUS::FAILED << 14);
    return;
}

// 115Kbytes content 4bytes CRC at the last, so main block and abc block content
// 4btyes CRC individually
uint8_t MSA::fw_download_complete() {
    if (IMAGE_STATE::SA2 != image_state() && IMAGE_STATE::SB2 != image_state()) {
        internal_bits_write(0xB051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::OTHER_ERROR);
        return (uint8_t)UPGRADE_COMMAND_STATUS::FAILED; //download_complete only while STATE_S2 
    }
#ifdef DEBUG
    utils::debug::printf("fw_download_complete() \n");
#endif
    if (0 == npsbf.format_is_valid) {
        internal_bits_write(0xb051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::BAD_IMAGE_ERROR);
        return (uint8_t)UPGRADE_COMMAND_STATUS::FAILED;
    }

    if (!app::msa::MSA::DISABLE_CRC_EN()) {       
        if (mcu::flash::FLASH::IMAGE_NO::IMAGE_A == mcu_flash.image_running_at()) {
            mcu_flash.image_crc(mcu::flash::FLASH::IMAGE_NO::IMAGE_B, npsbf.components[npsbf_component::IDX_MAIN].crc32);
            mcu_flash.image_size(mcu::flash::FLASH::IMAGE_NO::IMAGE_B, npsbf.components[npsbf_component::IDX_MAIN].len);
        }else{
            mcu_flash.image_crc(mcu::flash::FLASH::IMAGE_NO::IMAGE_A, npsbf.components[npsbf_component::IDX_MAIN].crc32);
            mcu_flash.image_size(mcu::flash::FLASH::IMAGE_NO::IMAGE_A, npsbf.components[npsbf_component::IDX_MAIN].len);
        }
        bool CrcCheck = true; // initialize
        //main-mcu
        if(1 == npsbf.components[npsbf_component::IDX_MAIN].is_valid) { /*npsbf.block_nr: 1 ~ npsbf_master_blocks*/
            uint32_t main_crcAccum = mcu_flash.checksum_crc32(mcu::flash::FLASH::INACTIVE_IMAGE_BASE, npsbf.components[npsbf_component::IDX_MAIN].len, 256);
    #ifdef DEBUG
            utils::debug::printf("main_crcAccum:0x%x,npsbf_master_crc32:0x%x \n",main_crcAccum,npsbf.components[npsbf_component::IDX_MAIN].crc32);
    #endif
            bool mainMcuCrc = (npsbf.components[npsbf_component::IDX_MAIN].crc32 == main_crcAccum || npsbf.components[npsbf_component::IDX_MAIN].crc32 == ~main_crcAccum); 
            CrcCheck &= mainMcuCrc;            
        }
        //slave-mcu
        if(1 == npsbf.components[npsbf_component::IDX_SLAVE].is_valid) { /*npsbf.block_nr: npsbf_master_blocks+1 ~ npsbf_master_blocks +npsbf_slave_blocks*/
            bool subMcuCrc = imc_upgrade.download_complete();
            CrcCheck &= subMcuCrc; 
        }
        //dsp
        if(1 == npsbf.components[npsbf_component::IDX_DSP].is_valid) { 
            uint32_t stored_addr = s25fl064.get_fw_stored_address();
            uint32_t checksum = s25fl064.crc32(stored_addr + bd::flash::S25FL064::DSP_HEADER_LEN, npsbf.components[npsbf_component::IDX_DSP].len);
            bool dspFwCrc = (npsbf.components[npsbf_component::IDX_DSP].crc32 == checksum || npsbf.components[npsbf_component::IDX_DSP].crc32 == ~checksum);
            if (dspFwCrc) {
                s25fl064.program(stored_addr, (uint8_t *)&npsbf.components[npsbf_component::IDX_DSP].len, sizeof(npsbf.components[npsbf_component::IDX_DSP].len));
                s25fl064.program(stored_addr + 4, (uint8_t *)&npsbf.components[npsbf_component::IDX_DSP].crc32, sizeof(npsbf.components[npsbf_component::IDX_DSP].crc32));
                s25fl064.program(stored_addr + 8, (uint8_t *)&npsbf.components[npsbf_component::IDX_DSP].revision, sizeof(npsbf.components[npsbf_component::IDX_DSP].revision));
            }
            CrcCheck &= dspFwCrc;
        }
        //itla
        if(1 == npsbf.components[npsbf_component::IDX_ITLA].is_valid) {
        #if HAS_ITLA_DOWNLOAD 
            bool itlaFwCrc = itla.download_complete();
            CrcCheck &= itlaFwCrc;
        #endif
        }
        //config
        if(1 == npsbf.components[npsbf_component::IDX_CONFIG].is_valid) { 
        }
        //nvr
        if(1 == npsbf.components[npsbf_component::IDX_NVR].is_valid) { 
        }

        memset(&npsbf, 0, sizeof(npsbf));

        if (!CrcCheck) {
            internal_bits_write(0xb051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::CRC_IMAGE_ERROR);
            if (IMAGE_STATE::SA2 == image_state()) {
                image_state(IMAGE_STATE::SA1); 
            } else if (IMAGE_STATE::SB2 == image_state()) {
                image_state(IMAGE_STATE::SB1);
            }
            return (uint8_t)UPGRADE_COMMAND_STATUS::FAILED;
        }

    }
    if (IMAGE_STATE::SA2 == image_state()) {
        image_state(IMAGE_STATE::SA3);
        mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);    // Image B: Valid 
    } else if (IMAGE_STATE::SB2 == image_state()) {
        image_state(IMAGE_STATE::SB3);
        mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);    // Image A: Valid 
    }

    return (uint8_t)UPGRADE_COMMAND_STATUS::COMPLETED; // success
}

uint8_t MSA::run_image_A() {
    if(!mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A)){ //invalid image cannot be run/committed
        internal_bits_write(0xB051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::OTHER_ERROR);
        return (uint8_t)UPGRADE_COMMAND_STATUS::FAILED; 
    }
    if((!image_state_is_SA()) && IMAGE_STATE::SB3 != image_state() && IMAGE_STATE::SB4 != image_state()){
        internal_bits_write(0xB051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::OTHER_ERROR);
        return (uint8_t)UPGRADE_COMMAND_STATUS::FAILED; 
    }
#ifdef DEBUG
    utils::debug::printf("run_image_A() \n");
#endif
    switch (image_state())
    {
    case IMAGE_STATE::SA1:
    case IMAGE_STATE::SA2:
    case IMAGE_STATE::SA3:
    case IMAGE_STATE::SA5:
    case IMAGE_STATE::SB4:
        return (uint8_t)UPGRADE_COMMAND_STATUS::COMPLETED; // success
        break;
    case IMAGE_STATE::SB3:{
#ifdef DEBUG
        utils::debug::printf("run_image_A() from SB3 \n");
#endif
        imc_upgrade.run_image_A();
        for (int i = 0; i < 10000; i++) { 
        }
        mcu_flash.trial_run_image(mcu::flash::FLASH::IMAGE_A);
        // a_cfp2::trial_run_swap_flag = a_cfp2::SWAP_TO_A;
        // a_cfp2::trial_run_state_flag = true;
  
        sys_ddm.magic_word = app::ddm::DDM::DDM_MAGIC_WORD;
        MSA::internal_write(0xb016, 0);     // how to do if hitless?

        // image_state(IMAGE_STATE::SB4);
        // mcu_flash.running_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);    // Master: Image A: running   
        NVIC_SystemReset();
        return (uint8_t)UPGRADE_COMMAND_STATUS::COMPLETED; // never reach 
    } break;
    case IMAGE_STATE::SA4:{
#ifdef DEBUG
        utils::debug::printf("run_image_A() from SA4 \n");
#endif
        // utils::imc::IMC_UPGRADE imc_upgrade;
        imc_upgrade.run_image_A();
        for (int i = 0; i < 10000; i++) { 
        }
        mcu_flash.trial_run_image(mcu::flash::FLASH::IMAGE_A);
        // a_cfp2::trial_run_swap_flag = a_cfp2::SWAP_TO_A;
        // a_cfp2::trial_run_state_flag = true;

        sys_ddm.magic_word = app::ddm::DDM::DDM_MAGIC_WORD;
        MSA::internal_write(0xb016, 0);     // how to do if hitless?
        imc_flash.reset();          // reset slave
        for (int i = 0; i < 10000; i++) { 
        }
        NVIC_SystemReset();         // reset main
        return (uint8_t)UPGRADE_COMMAND_STATUS::COMPLETED; // never reach 
    } break;
    default:
        break;
    }

    return (uint8_t)UPGRADE_COMMAND_STATUS::FAILED; // cmd failed
}

uint8_t MSA::run_image_B() {
    if((!image_state_is_SB()) && IMAGE_STATE::SA3 != image_state() && IMAGE_STATE::SA4 != image_state()){
        internal_bits_write(0xB051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::OTHER_ERROR);
        return (uint8_t)UPGRADE_COMMAND_STATUS::FAILED; 
    }
#ifdef DEBUG
    utils::debug::printf("run_image_B() \n");
#endif
    switch (image_state())
    {
    case IMAGE_STATE::SB1:
    case IMAGE_STATE::SB2:
    case IMAGE_STATE::SB3:
    case IMAGE_STATE::SB5:
    case IMAGE_STATE::SA4:
        return (uint8_t)UPGRADE_COMMAND_STATUS::COMPLETED; // success
        break;
    case IMAGE_STATE::SA3:{
#ifdef DEBUG
        utils::debug::printf("run_image_B() from SA3 \n");
#endif
        // utils::imc::IMC_UPGRADE imc_upgrade;
        imc_upgrade.run_image_B();
        for (int i = 0; i < 10000; i++) { 
        }
        mcu_flash.trial_run_image(mcu::flash::FLASH::IMAGE_B);
        // a_cfp2::trial_run_swap_flag = a_cfp2::SWAP_TO_B;
        // a_cfp2::trial_run_state_flag = true;
      
        sys_ddm.magic_word = app::ddm::DDM::DDM_MAGIC_WORD;
        MSA::internal_write(0xb016, 0);     // how to do if hitless?
 
        NVIC_SystemReset();
        return (uint8_t)UPGRADE_COMMAND_STATUS::COMPLETED; // never reach 
    } break;
    case IMAGE_STATE::SB4:{
#ifdef DEBUG
        utils::debug::printf("run_image_B() from SB4 \n");
#endif
        imc_upgrade.run_image_B();
        for (int i = 0; i < 10000; i++) { 
        }
        mcu_flash.trial_run_image(mcu::flash::FLASH::IMAGE_B);
        // a_cfp2::trial_run_swap_flag = a_cfp2::SWAP_TO_B;
        // a_cfp2::trial_run_state_flag = true;

        sys_ddm.magic_word = app::ddm::DDM::DDM_MAGIC_WORD;
        MSA::internal_write(0xb016, 0);     // how to do if hitless?
        imc_flash.reset();          // reset slave
        for (int i = 0; i < 10000; i++) { 
        }
        NVIC_SystemReset();         // reset main
        return (uint8_t)UPGRADE_COMMAND_STATUS::COMPLETED; // never reach 
    } break;
    default:
        break;
    }
    return (uint8_t)UPGRADE_COMMAND_STATUS::FAILED; // cmd failed
}

uint8_t MSA::copy_image_AB() { // copy from A_image to B_image
    if (IMAGE_STATE::SA1 != image_state() && IMAGE_STATE::SA3 != image_state()) {
        internal_bits_write(0xB051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::OTHER_ERROR);
        return (uint8_t)UPGRADE_COMMAND_STATUS::FAILED; 
    }
#ifdef DEBUG
    utils::debug::printf("copy_image_AB() \n");
#endif
    // utils::imc::IMC_UPGRADE imc_upgrade;
    imc_upgrade.copy_image();
    mcu_flash.copy_image();

    image_state(IMAGE_STATE::SA5);
    mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);    // Master: Image B: valid, CRC Check to be added
    return (uint8_t)UPGRADE_COMMAND_STATUS::COMPLETED;

}

uint8_t MSA::copy_image_BA() { // copy from B_image to A_image
    if (IMAGE_STATE::SB1 != image_state() && IMAGE_STATE::SB3 != image_state()) {
        internal_bits_write(0xB051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::OTHER_ERROR);
        return (uint8_t)UPGRADE_COMMAND_STATUS::FAILED; 
    }
#ifdef DEBUG
    utils::debug::printf("copy_image_BA() \n");
#endif
    // utils::imc::IMC_UPGRADE imc_upgrade;
    imc_upgrade.copy_image();
    mcu_flash.copy_image();

    mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);    // Master: Image A: valid
    image_state(IMAGE_STATE::SB5);
    return (uint8_t)UPGRADE_COMMAND_STATUS::COMPLETED;
}

uint8_t MSA::commit_image_A() {
    if((!image_state_is_SA()) && IMAGE_STATE::SB4 != image_state()) {
        internal_bits_write(0xB051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::OTHER_ERROR);
        return (uint8_t)UPGRADE_COMMAND_STATUS::FAILED;  
    }
#ifdef DEBUG
    utils::debug::printf("commit_image_A() \n");
#endif
    switch (image_state())
    {
    case IMAGE_STATE::SA1:
    case IMAGE_STATE::SA2:
    case IMAGE_STATE::SA3:
    case IMAGE_STATE::SA4:
    case IMAGE_STATE::SA5:
        return (uint8_t)UPGRADE_COMMAND_STATUS::COMPLETED; // success
        break;
    case IMAGE_STATE::SB4:{
        // utils::imc::IMC_UPGRADE imc_upgrade;
        imc_upgrade.commit_image_A();
        mcu_flash.commit_image(mcu::flash::FLASH::IMAGE_NO::IMAGE_A); // after switch image A trial run, so commit
        // mcu_flash.commit_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);    // Master: Image A: running
        image_state(IMAGE_STATE::SA3);
        return (uint8_t)UPGRADE_COMMAND_STATUS::COMPLETED; // success
    } break;
    default:  
        break;
    }
    internal_bits_write(0xB051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::OTHER_ERROR);
    return (uint8_t)UPGRADE_COMMAND_STATUS::FAILED; // cmd failed
}

uint8_t MSA::commit_image_B() {
    if((!image_state_is_SB()) && IMAGE_STATE::SA4 != image_state()) {
        internal_bits_write(0xB051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::OTHER_ERROR);
        return (uint8_t)UPGRADE_COMMAND_STATUS::FAILED;  
    }
#ifdef DEBUG
    utils::debug::printf("commit_image_B() \n");
#endif
    switch (image_state())
    {
    case IMAGE_STATE::SB1:
    case IMAGE_STATE::SB2:
    case IMAGE_STATE::SB3:
    case IMAGE_STATE::SB4:
    case IMAGE_STATE::SB5:
        return (uint8_t)UPGRADE_COMMAND_STATUS::COMPLETED; // success
        break;
    case IMAGE_STATE::SA4:{
        // utils::imc::IMC_UPGRADE imc_upgrade;
        imc_upgrade.commit_image_B();
        mcu_flash.commit_image(mcu::flash::FLASH::IMAGE_NO::IMAGE_B);       // after switch image A trial run, so commit
        // mcu_flash.commit_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);   // Master: Image A: commit
        image_state(IMAGE_STATE::SB3);
        return (uint8_t)UPGRADE_COMMAND_STATUS::COMPLETED; // success
    } break;
    default:  
        break;
    }
    internal_bits_write(0xB051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::OTHER_ERROR);
    return (uint8_t)UPGRADE_COMMAND_STATUS::FAILED; // cmd failed
}

uint8_t MSA::fw_download_abort() {
    if ( IMAGE_STATE::SA2 != image_state() && IMAGE_STATE::SB2 != image_state()) {
        internal_bits_write(0xB051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::OTHER_ERROR);
        return (uint8_t)UPGRADE_COMMAND_STATUS::FAILED;  
    }
#ifdef DEBUG
    utils::debug::printf("fw_download_abort() \n");
#endif

    memset(&npsbf, 0, sizeof(npsbf));

    if (IMAGE_STATE::SA2 == image_state()) {
        image_state(IMAGE_STATE::SA1);
    } else {
        image_state(IMAGE_STATE::SB1);
    }    
    return (uint8_t)UPGRADE_COMMAND_STATUS::COMPLETED; // success
}
/***            End of Firmware Upgrade        *****/

/*****            NVR         *****/
bool MSA::anyNvrPasswordIsVerified() {
    return sys_msa.userNvrPasswordVerified || sys_msa.vendorNvrPasswordVerified;
}

void MSA::save_user_nvr() {
    s25fl064.erase_sector(bd::flash::S25FL064::USER_NVR_ADDR /
                          bd::flash::S25FL064::SECTOR_SIZE);
    s25fl064.program(bd::flash::S25FL064::USER_NVR_ADDR, _user_nvr,
                     CFP_USER_NVR_SIZE);
}

void MSA::restore_user_nvr() {
    s25fl064.read(bd::flash::S25FL064::USER_NVR_ADDR, _user_nvr, 256);
}

void MSA::init_vendor_nvr() {
    s25fl064.read(bd::flash::S25FL064::VENDOR_NVR_ADDR, _vendor_nvr, 256);
    _v807f = getNVRChecksum(0x8000, 0x7f);
    _v81ff = getNVRChecksum(0x8181, 0x7e);
}

uint8_t MSA::getNVRChecksum(uint16_t addr, uint16_t len) {
    uint16_t sum = 0;
    for (int i = 0; i < len; i++) {
        sum += MSA::external_read(addr + i);
    }
    return sum % 256;
}

uint32_t MSA::getNvrMinLaserFrequency() {
    uint16_t thz = MSA::external_read_nvr_word(0x818a);
    uint16_t ghz = MSA::external_read_nvr_word(0x818c);
    return thz * 1000 * 1000 + ghz * 50;
}

uint32_t MSA::getNvrMaxLaserFrequency() {
    uint16_t thz = MSA::external_read_nvr_word(0x818e);
    uint16_t ghz = MSA::external_read_nvr_word(0x8190);
    return thz * 1000 * 1000 + ghz * 50;
}

uint8_t MSA::get_grid_by_nvr() {
    uint8_t wdm_type = (MSA::internal_read(0x8001) >> 1) & 0b111;
    if (wdm_type == 0b100)
        return 0b000;
    else if (wdm_type == 0b101)
        return 0b001;
    else if (wdm_type == 0b110)
        return 0b011;
    else
        return 0b101;
}
/***            End of NVR         *****/


/*****            Register Read Write         *****/
MSA::REG_TYPE MSA::within(uint16_t addr) {
    if ((addr >= CFP_NVR_BASEADDR) &&
        (addr < CFP_NVR_BASEADDR + CFP_NVR_SIZE)) {
        return REG_TYPE::CFP_NVR;
    } else if ((addr >= CFP_USER_NVR_BASEADDR) &&
               (addr < CFP_USER_NVR_BASEADDR + CFP_USER_NVR_SIZE)) {
        return REG_TYPE::USER_NVR;
    } else if ((addr >= CFP_VENDOR_NVR_BASEADDR) &&
               (addr < CFP_VENDOR_NVR_BASEADDR + CFP_VEDNOR_NVR_SIZE)) {
        return REG_TYPE::VENDOR_NVR;
    } else if ((addr >= MODULE_VR1_BASEADDR) &&
               (addr < MODULE_VR1_BASEADDR + MODULE_VR1_SIZE)) {
        return REG_TYPE::MODULE_VR1;
    } else if ((addr >= NETWORK_VR1_BASEADDR) &&
               (addr < NETWORK_VR1_BASEADDR + NETWORK_VR1_SIZE)) {
        return REG_TYPE::NETWORK_VR1;
    } else if ((addr >= NETWORK_VR2_BASEADDR) &&
               (addr < NETWORK_VR2_BASEADDR + NETWORK_VR2_SIZE)) {
        return REG_TYPE::NETWORK_VR2;
    } else if ((addr >= HOST_VR1_BASEADDR) &&
               (addr < HOST_VR1_BASEADDR + HOST_VR1_SIZE)) {
        return REG_TYPE::HOST_VR1;
    } else if ((addr >= NETWORK_PM_VR2_BASEADDR) &&
               (addr < NETWORK_PM_VR2_BASEADDR + NETWORK_PM_VR2_SIZE)) {
        return REG_TYPE::NETWORK_PM_VR2;
    } else if ((addr >= BULK_DATA_VR_BASEADDR) &&
               (addr < BULK_DATA_VR_BASEADDR + BULK_DATA_SIZE)) {
        return REG_TYPE::BULK_DATA_VR;
    } else if ((addr >= BULK1_DATA_VR_BASEADDR) &&
               (addr < BULK1_DATA_VR_BASEADDR + BULK1_DATA_SIZE)) {
        return REG_TYPE::BULK1_DATA_VR;
    } else if ((addr >= VENDOR_PRIVATE_BASEADDR) &&
               (addr < VENDOR_PRIVATE_BASEADDR + VENDOR_PRIVATE_SIZE)) {
        return REG_TYPE::VENDOR_PRIVATE;
    } else if ((addr >= EXT_VENDOR_PRIVATE_BASEADDR && addr < EXT_VENDOR_PRIVATE_BASEADDR + EXT_VENDOR_PRIVATE_SIZE)) {
        return REG_TYPE::EXT_VENDOR_PRIVATE;
    } else if ((addr >= VENDOR_0x9600_BASEADDR && addr < VENDOR_0x9600_BASEADDR + VENDOR_0x9600_SIZE)) {
        return REG_TYPE::VENDOR_0x9600;
    } else if ((addr >= VENDOR_0x9700_BASEADDR && addr < VENDOR_0x9700_BASEADDR + VENDOR_0x9700_SIZE)) {
        return REG_TYPE::VENDOR_0x9700;
    } else if ((addr >= VENDOR_0x9800_BASEADDR && addr < VENDOR_0x9800_BASEADDR + VENDOR_0x9800_SIZE)) {
        return REG_TYPE::VENDOR_0x9800;
    } else if ((addr >= CFG_COMMON_BASEADDR && addr < CFG_COMMON_BASEADDR + CFG_COMMON_SIZE)) {
        return REG_TYPE::CFG_COMMON_PRIVATE;
    } else if ((addr >= CFG_OTHER_BASEADDR && addr < CFG_OTHER_BASEADDR + CFG_OTHER_SIZE)) {
        return REG_TYPE::CFG_OTHER_PRIVATE;
    } else if ((addr >= VENDOR_0xD800_BASEADDR && addr < VENDOR_0xD800_BASEADDR + VENDOR_0xD800_SIZE)) {
        return REG_TYPE::VENDOR_0xD800;
    } else {
        return REG_TYPE::INVALID_REG;
    }
}

// internal write, without regMask/RegCb
void MSA::internal_write(uint16_t addr, uint16_t val) {
    internal_word_write(addr, val);
}

void MSA::internal_bits_write(uint16_t addr, uint16_t bits, uint16_t val) { // bits 1 for write
    val = (internal_read(addr) & (~bits)) | val;
    internal_word_write(addr, val);
}

void MSA::internal_write_bit(uint16_t addr, uint8_t idx, uint8_t val) { // idx: 0-15, val:0-1
    internal_bits_write(addr, 1 << idx, val << idx);
}

bool MSA::set_status_latch_bit(uint16_t status_addr, uint8_t status_bit_idx, uint16_t latch_addr, uint8_t latch_bit_idx, uint8_t status_bit_value, bool is_two_way) {
    uint16_t val = internal_read(status_addr);
    bool has_latch = false;
    status_bit_value = status_bit_value ? 1 : 0;
    MSA::internal_write_bit(status_addr, status_bit_idx, status_bit_value);
    if ((val >> status_bit_idx & 1) == 0 && status_bit_value == 1) { // set latch if status: 0 -> 1
        MSA::internal_write_bit(latch_addr, latch_bit_idx, 1);
        has_latch = true;
    }
    if (is_two_way) {
        if ((val >> status_bit_idx & 1) == 1 && status_bit_value == 0) { // set latch if status: 1 -> 0
            MSA::internal_write_bit(latch_addr, latch_bit_idx, 1);
            has_latch = true;
        }
    }
    return has_latch;
}

void MSA::write_command_error(uint16_t addr, uint16_t val, uint16_t status, bool needAlarm) {
    MSA::internal_write(0xB00C, addr);
    MSA::internal_write(0xB00D, val);
    MSA::internal_write(0xB00E, 0xFFFF);
    MSA::internal_write(0xB00F, status);
    if (needAlarm) {
        MSA::set_status_latch_bit(0xB050, 14, 0xB054, 14, 1, false);
    }
}

void MSA::internal_write_uint64(uint16_t start_addr, uint64_t data, uint8_t endian) {
    if (endian == pdLITTLE_ENDIAN) {  
        MSA::internal_write(start_addr, (data >> 0) & 0xffff);
        MSA::internal_write(start_addr + 1, (data >> 16) & 0xffff);
        MSA::internal_write(start_addr + 2, (data >> 32) & 0xffff);
        MSA::internal_write(start_addr + 3, (data >> 48) & 0xffff);
    } else {
        MSA::internal_write(start_addr, (data >> 48) & 0xffff);
        MSA::internal_write(start_addr + 1, (data >> 32) & 0xffff);
        MSA::internal_write(start_addr + 2, (data >> 16) & 0xffff);
        MSA::internal_write(start_addr + 3, (data >> 0) & 0xffff);
    }
}

void MSA::internal_write_uint48(uint16_t start_addr, uint64_t data, uint8_t endian) {
    if (endian == pdLITTLE_ENDIAN) {  
        MSA::internal_write(start_addr, (data >> 0) & 0xffff);
        MSA::internal_write(start_addr + 1, (data >> 16) & 0xffff);
        MSA::internal_write(start_addr + 2, (data >> 32) & 0xffff);
    } else {
        MSA::internal_write(start_addr, (data >> 32) & 0xffff);
        MSA::internal_write(start_addr + 1, (data >> 16) & 0xffff);
        MSA::internal_write(start_addr + 2, (data >> 0) & 0xffff);
    }
}

void MSA::internal_write_uint32(uint16_t start_addr, uint32_t data, uint8_t endian) {
    if (endian == pdLITTLE_ENDIAN) {  
        MSA::internal_write(start_addr, (data >> 0) & 0xffff);
        MSA::internal_write(start_addr + 1, (data >> 16) & 0xffff);
    } else {
        MSA::internal_write(start_addr, (data >> 16) & 0xffff);
        MSA::internal_write(start_addr + 1, (data >> 0) & 0xffff);
    }
}

void MSA::internal_write_float(uint16_t start_addr, float data, uint8_t endian) {
    uint16_t ratioInt[2];
    memcpy(ratioInt, &data, 4);
    if (endian == pdBIG_ENDIAN)  // https://www.h-schmidt.net/FloatConverter/IEEE754.html
    {  
        sys_msa.internal_write(start_addr, ratioInt[1]);
        sys_msa.internal_write(start_addr + 1, ratioInt[0]);
    } else {
        sys_msa.internal_write(start_addr, ratioInt[0]);
        sys_msa.internal_write(start_addr + 1, ratioInt[1]);
    }
}

void MSA::internal_word_write(uint16_t addr, uint16_t val) { // internal write, without regMask/RegCb
    REG_TYPE regType = within(addr);
    internal_word_write_sub(addr, val, regType);
}

void MSA::internal_word_write_sub(uint16_t addr, uint16_t val, REG_TYPE regType) {
    if (REG_TYPE::INVALID_REG != regType) {
        switch (regType /* expression */) {
        case REG_TYPE::CFP_NVR /* value */:
            //_cfp_nvr[addr - CFP_NVR_BASEADDR] = val;
            break;
        case REG_TYPE::USER_NVR /* All  */:
            _user_nvr[addr - CFP_USER_NVR_BASEADDR] = val;
            break;
        case REG_TYPE::MODULE_VR1 /* value */:
            _module_vr1[addr - MODULE_VR1_BASEADDR] = val;
            break;
        case REG_TYPE::NETWORK_VR1 /* value */:
            _network_vr1[addr - NETWORK_VR1_BASEADDR] = val;
            break;
        case REG_TYPE::NETWORK_VR2 /* value */:
            _network_vr2[addr - NETWORK_VR2_BASEADDR] = val;
            break;
        case REG_TYPE::HOST_VR1 /* value */:
            _host_vr1[addr - HOST_VR1_BASEADDR] = val;
            break;
        case REG_TYPE::NETWORK_PM_VR2 /* value */:
            _network_pm_vr2[addr - NETWORK_PM_VR2_BASEADDR] = val;
            break;
        case REG_TYPE::BULK_DATA_VR /* value */:
            sys_ddbg._regs[addr - BULK_DATA_VR_BASEADDR + BULK_DATA_REDEFINE_OFFSET] = val;
            break;
        case REG_TYPE::BULK1_DATA_VR /* value */:
            sys_ddbg._regs[addr - BULK1_DATA_VR_BASEADDR + BULK_DATA_REDEFINE_OFFSET] = val;
            break;
        case REG_TYPE::VENDOR_PRIVATE /* value */:
            _vendor_private[addr - VENDOR_PRIVATE_BASEADDR] = val;
            break;
        case REG_TYPE::EXT_VENDOR_PRIVATE /* value */:
            _ext_vendor_private[addr - EXT_VENDOR_PRIVATE_BASEADDR] = val;
            break;
        case REG_TYPE::VENDOR_0x9600 /* value */:
            _vendor_0x9600[addr - VENDOR_0x9600_BASEADDR] = val;
            break;
        case REG_TYPE::VENDOR_0x9700 /* value */:
            _vendor_0x9700[addr - VENDOR_0x9700_BASEADDR] = val;
            break;
        case REG_TYPE::VENDOR_0x9800 /* value */:
            _vendor_0x9800[addr - VENDOR_0x9800_BASEADDR] = val;
            break;
        case REG_TYPE::CFG_COMMON_PRIVATE /* value */:
            sys_msa._cfp_cfg_common_ptr[addr - CFG_COMMON_BASEADDR] = val;
            break;
        case REG_TYPE::CFG_OTHER_PRIVATE /* value */:
            sys_msa._cfp_cfg_other_ptr[addr - CFG_OTHER_BASEADDR] = val;
            break;
        case REG_TYPE::VENDOR_0xD800 /* value */:
            sys_msa._vendor_0xD800[addr - VENDOR_0xD800_BASEADDR] = val;
            break;
        }
    }
}

// external write, with regMask/RegCb
void MSA::external_write(uint16_t addr, uint16_t val) {
    sys_msa.external_write_sub(addr, val);
}

void MSA::external_write_sub(uint16_t addr, uint16_t val) {
    REG_TYPE regType = within(addr);
    uint16_t regMask;
    uint16_t postion;
    uint16_t finalVal;
    uint16_t oldVal;

    oldVal = MSA::internal_read(addr);
    switch (regType /* expression */) {
    case REG_TYPE::CFP_NVR /* All RO  */:
        break;
    case REG_TYPE::USER_NVR /* All  */:
        if (anyNvrPasswordIsVerified()) {
            _user_nvr[addr - CFP_USER_NVR_BASEADDR] = val;
        }
        break;
    case REG_TYPE::MODULE_VR1 /* value */:
        regMask = MODULE_VR1_MASK[addr - MODULE_VR1_BASEADDR];
        finalVal = _module_vr1[addr - MODULE_VR1_BASEADDR] =
            ((val & (~regMask)) // get RW bit
             | (_module_vr1[addr - MODULE_VR1_BASEADDR] &
                regMask) // mask RO bit
            );           // mask bit which can not be write ;
        break;
    case REG_TYPE::NETWORK_VR1 /* value */:
        postion = (addr - NETWORK_VR1_BASEADDR) / 16;
        regMask = NETWORK_VR1_MASK[postion];
        finalVal = _network_vr1[addr - NETWORK_VR1_BASEADDR] =
            ((val & (~regMask)) // get RW bit
             | (_network_vr1[addr - NETWORK_VR1_BASEADDR] &
                regMask) // mask RO bit
            );           // mask bit whick can not be write ;
        break;
    case REG_TYPE::NETWORK_VR2 /* value */:
        postion = (addr - NETWORK_VR2_BASEADDR) / 16;
        regMask = NETWORK_VR2_MASK[postion];
        finalVal = _network_vr2[addr - NETWORK_VR2_BASEADDR] =
            ((val & (~regMask)) // get RW bit
             | (_network_vr2[addr - NETWORK_VR2_BASEADDR] &
                regMask) // mask RO bit
            );           // mask bit whick can not be write
        break;
    case REG_TYPE::HOST_VR1 /* value */:
        postion = (addr - HOST_VR1_BASEADDR) / 16;
        regMask = HOST_VR1_MASK[postion];
        finalVal = _host_vr1[addr - HOST_VR1_BASEADDR] =
            ((val & (~regMask)) // get RW bit
             |
             (_host_vr1[addr - HOST_VR1_BASEADDR] & regMask) // mask RO bit
            );
        break;
    case REG_TYPE::NETWORK_PM_VR2 /* All RO */: //
        break;
    case REG_TYPE::BULK_DATA_VR /* value */:
// #ifdef DEBUG 
//         utils::debug::printf("bcxx_write add=0x%x, val=0x%x\n", addr, val);
// #endif
        finalVal = sys_ddbg._regs[addr - BULK_DATA_VR_BASEADDR + BULK_DATA_REDEFINE_OFFSET] = val;
        break;
    case REG_TYPE::BULK1_DATA_VR /* value */:
        // finalVal = sys_ddbg._regs[addr - BULK1_DATA_VR_BASEADDR + BULK_DATA_REDEFINE_OFFSET] = val;
        break;
    case REG_TYPE::VENDOR_PRIVATE /* value */: 
        if (addr >= 0x9080) { // RO
            regMask = 0xffff;
        } else {
            regMask = VENDOR_PRIVATE_MASK[addr - VENDOR_PRIVATE_BASEADDR]; //0x9000 ~0x907f
        }
        finalVal = _vendor_private[addr - VENDOR_PRIVATE_BASEADDR] =
            ((val & (~regMask)) // get RW bit
             | (_vendor_private[addr - VENDOR_PRIVATE_BASEADDR] &
                regMask) // mask RO bit
            );           // mask bit which can not be write ;
        break;
    case REG_TYPE::EXT_VENDOR_PRIVATE /* value */:
        regMask = 0xffff; // 0x9200 - 9400 is RO
        finalVal = _ext_vendor_private[addr - EXT_VENDOR_PRIVATE_BASEADDR] =
            ((val & (~regMask)) // get RW bit
            | (_ext_vendor_private[addr - EXT_VENDOR_PRIVATE_BASEADDR] &
                regMask) // mask RO bit
            );           // mask bit which can not be write ;

        break;
    case REG_TYPE::VENDOR_0x9600 /* value */:
        regMask = addr<VENDOR_0x9600_BUFF_ADDR? 0x0000: 0xffff; 
        finalVal = _vendor_0x9600[addr - VENDOR_0x9600_BASEADDR];
        finalVal = (val & (~regMask)) /* get RW bit*/ | (finalVal & regMask);  /*mask RO bit*/
        _vendor_0x9600[addr - VENDOR_0x9600_BASEADDR] = finalVal;
        break;
    case REG_TYPE::VENDOR_0x9700 /* value */:
        regMask = 0x0000; 
        finalVal = _vendor_0x9700[addr - VENDOR_0x9700_BASEADDR];
        finalVal = (val & (~regMask)) /* get RW bit*/ | (finalVal & regMask);  /*mask RO bit*/
        _vendor_0x9700[addr - VENDOR_0x9700_BASEADDR] = finalVal;
        break;
    case REG_TYPE::VENDOR_0x9800 /* value */:
        regMask = 0x0000; 
        finalVal = _vendor_0x9800[addr - VENDOR_0x9800_BASEADDR];
        finalVal = (val & (~regMask)) /* get RW bit*/ | (finalVal & regMask);  /*mask RO bit*/
        _vendor_0x9800[addr - VENDOR_0x9800_BASEADDR] = finalVal;
        break;
    case REG_TYPE::CFG_COMMON_PRIVATE /* value */:
        regMask = sys_msa.vendorNvrPasswordVerified ? 0x0000 : 0xffff; 

        finalVal = sys_msa._cfp_cfg_common_ptr[addr - CFG_COMMON_BASEADDR];
        finalVal = (val & (~regMask)) /* get RW bit*/ | (finalVal & regMask);  /*mask RO bit*/
        sys_msa._cfp_cfg_common_ptr[addr - CFG_COMMON_BASEADDR] = finalVal;
        break;
    case REG_TYPE::CFG_OTHER_PRIVATE /* value */:
        regMask = sys_msa.vendorNvrPasswordVerified ? 0x0000 : 0xffff; 

        finalVal = sys_msa._cfp_cfg_other_ptr[addr - CFG_OTHER_BASEADDR];
        finalVal = (val & (~regMask)) /* get RW bit*/ | (finalVal & regMask);  /*mask RO bit*/
        sys_msa._cfp_cfg_other_ptr[addr - CFG_OTHER_BASEADDR] = finalVal;
        break;
    case REG_TYPE::VENDOR_0xD800 /* value */:
        if (addr >= 0xD800 && addr <= 0xD803) { //RO
            regMask = 0xFFFF;
        } else {
            regMask = 0x0000;   //RW
        }
        finalVal = _vendor_0xD800[addr - VENDOR_0xD800_BASEADDR];
        finalVal = (val & (~regMask)) /* get RW bit*/ | (finalVal & regMask);  /*mask RO bit*/
        _vendor_0xD800[addr - VENDOR_0xD800_BASEADDR] = finalVal; 
        break;
    default:
        break;
    }
    if (lookup_regCb_only(addr, val, oldVal)) {
        task_dip.write(addr, val, oldVal);
    }
}
// Disabled, TOBE edited
bool check_before(uint16_t addr, uint16_t val, uint16_t oldVal) {
    uint8_t i;
    uint16_t steady_addrs[] = {0x9018, 0x901A, 0x902E, 0x9073, 0x9078, 0x9079, 0x907C, 0x907D, 0x907E, 0x907F, 0x90E0, 0x9F02, 0xB011, 0xB012, 0xB014}; 
    for (i = 0; i < (sizeof(steady_addrs) / sizeof(uint16_t)); i++) {
        if (addr == steady_addrs[i]) {
            // if (task_fsm.is_Transient()) 
            if (task_fsm.is_HighPowerUp() || task_fsm.is_HighPowerDown()) { // on-demand
                app::msa::MSA::write_command_error(addr, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
                sys_msa.internal_write(addr, oldVal);
                return false;
            }
            break;
        }
    }
    return true;
}

bool lookup_regCb_only(uint16_t addr, uint16_t val, uint16_t oldVal) {
    if ((addr >= 0xB640) && (addr <= 0xB647)) { // set host ingress pre emp, lane 0 - 7
        return true;
    }
    for (int i = 0; i < (sizeof(reg_cb) / sizeof(REG_CALLBACK)); i++) {
        if (addr == reg_cb[i].regAddr) {
            return true;
        }
    }
    return false;
}

bool lookup_regCb(uint16_t addr, uint16_t val, uint16_t oldVal) {
    if ((addr >= 0xB640) &&
        (addr <= 0xB647)) { // set host ingress pre emp, lane 0 - 7
        return cb_B64x(addr, val, oldVal);
    }
    for (int i = 0; i < (sizeof(reg_cb) / sizeof(REG_CALLBACK)); i++) {
        if (addr == reg_cb[i].regAddr) {            
            // if (!check_before(addr, val, oldVal)) { // on-demand
            //     return false;
            // }
            return reg_cb[i].reg_callback(val, oldVal);
        }
    }
    return false;
}
//clear buff addr 0x9630-0x96ff
void MSA::clear_all_9600_test_buffer() {
    memset((void*)(&_vendor_0x9600[VENDOR_0x9600_BUFF_ADDR - VENDOR_0x9600_BASEADDR]), 0, (size_t)(2*(VENDOR_0x9600_SIZE +VENDOR_0x9600_BASEADDR-VENDOR_0x9600_BUFF_ADDR)));
}

// internal read, no cor
uint16_t MSA::internal_read(uint16_t addr) { // internal read, no cor
    REG_TYPE regType = within(addr);
    if (REG_TYPE::INVALID_REG == regType) {
        return 0xffff;
    }
    return internal_read_sub(addr, regType);
}

uint16_t MSA::internal_read_sub(uint16_t addr, REG_TYPE regType) { // internal read, no cor
    // uint16_t ret = 0;
    uint16_t ret = 0xffff;
    switch (regType) {
        case REG_TYPE::CFP_NVR /* value */:
            if (sys_msa.nvrDownloaded) {
                ret = sys_msa._cfp_nvr_ptr[addr - CFP_NVR_BASEADDR];
            } else {
                if ((addr - CFP_NVR_BASEADDR) < 0x80) {
                    ret = CFP_NVR1_VAL[addr - CFP_NVR_BASEADDR];
                } else if ((addr - CFP_NVR_BASEADDR) < 0x100) {
                    ret = CFP_NVR2_VAL[addr - CFP_NVR_BASEADDR - 0x80];
                } else if ((addr - CFP_NVR_BASEADDR) < 0x180) {
                    ret = CFP_NVR3_VAL[addr - CFP_NVR_BASEADDR - 0x100];
                } else if ((addr - CFP_NVR_BASEADDR) < 0x200) {
                    ret = CFP_NVR4_VAL[addr - CFP_NVR_BASEADDR - 0x180];
                }
            }
            break;
        case REG_TYPE::USER_NVR /* value */:
            ret = _user_nvr[addr - CFP_USER_NVR_BASEADDR];
            break;
        case REG_TYPE::VENDOR_NVR /* value */:
            ret = _vendor_nvr[addr - CFP_VENDOR_NVR_BASEADDR];
            break;
        case REG_TYPE::MODULE_VR1 /* value */:
            ret = _module_vr1[addr - MODULE_VR1_BASEADDR]; // if (addr >= 0xB000 && addr <= 0xB003)
            break;
        case REG_TYPE::NETWORK_VR1 /* value */:
            ret = _network_vr1[addr - NETWORK_VR1_BASEADDR];
            break;
        case REG_TYPE::NETWORK_VR2 /* value */:
            ret = _network_vr2[addr - NETWORK_VR2_BASEADDR];
            break;
        case REG_TYPE::HOST_VR1 /* value */:
            ret = _host_vr1[addr - HOST_VR1_BASEADDR];
            break;
        case REG_TYPE::NETWORK_PM_VR2 /* value */:
            ret = _network_pm_vr2[addr - NETWORK_PM_VR2_BASEADDR];
            break;
        case REG_TYPE::BULK_DATA_VR /* value */:
            ret = sys_ddbg._regs[addr - BULK_DATA_VR_BASEADDR + BULK_DATA_REDEFINE_OFFSET];
            break;
        case REG_TYPE::BULK1_DATA_VR /* value */:
            ret = sys_ddbg._regs[addr - BULK1_DATA_VR_BASEADDR + BULK_DATA_REDEFINE_OFFSET];
            break;
        case REG_TYPE::VENDOR_PRIVATE /* value */:
            ret = _vendor_private[addr - VENDOR_PRIVATE_BASEADDR];
            break;
        case REG_TYPE::EXT_VENDOR_PRIVATE /* value */:
            ret = _ext_vendor_private[addr - EXT_VENDOR_PRIVATE_BASEADDR];
            break;
        case REG_TYPE::VENDOR_0x9600 /* value */:
            ret = _vendor_0x9600[addr - VENDOR_0x9600_BASEADDR];
            break;
        case REG_TYPE::VENDOR_0x9700 /* value */:
            ret = _vendor_0x9700[addr - VENDOR_0x9700_BASEADDR];
            break;
        case REG_TYPE::VENDOR_0x9800 /* value */:
            ret = _vendor_0x9800[addr - VENDOR_0x9800_BASEADDR];
            break;
        case REG_TYPE::CFG_COMMON_PRIVATE /* value */:
            ret = sys_msa._cfp_cfg_common_ptr[addr - CFG_COMMON_BASEADDR];
            break;
        case REG_TYPE::CFG_OTHER_PRIVATE /* value */:
            ret = sys_msa._cfp_cfg_other_ptr[addr - CFG_OTHER_BASEADDR];
            break;
        case REG_TYPE::VENDOR_0xD800 /* value */:
            ret = _vendor_0xD800[addr - VENDOR_0xD800_BASEADDR];
            break;
    }
    return ret;
}

uint32_t MSA::internal_read_uint32(uint16_t start_addr, uint8_t endian) {
    if (endian == pdLITTLE_ENDIAN) {
        return (sys_msa.internal_read(start_addr + 1) << 16) | sys_msa.internal_read(start_addr);        
    } else {
        return (sys_msa.internal_read(start_addr) << 16) | sys_msa.internal_read(start_addr + 1);   
    }
}

// external read, with cor at last
uint16_t MSA::external_read(uint16_t addr) { // add cor func at last
    REG_TYPE regType = within(addr);
    if (REG_TYPE::INVALID_REG == regType) {
        // return 0;
        return 0xffff;
    }
    return external_read_sub(addr, regType);
}

uint16_t MSA::external_read_sub(uint16_t addr, REG_TYPE regType) { // add cor func at last
    // uint16_t ret = 0;
    uint16_t ret = 0xffff;
    switch (regType) {
    case REG_TYPE::CFP_NVR:
        // FW version format: major.minor.build.customer.little., for example, 2.13.19.1.0, 
        if (addr == 0x806c) {
            return utils::version::image_A_version() >> 24 & 0xff; // image A, major (x) = 2 
        } else if (addr == 0x806d) {
            return utils::version::image_A_version() >> 16 & 0xff; // image A, minor (y) = 13
        } else if (addr == 0x807b) {                                                                            
            return utils::version::image_B_version() >> 24 & 0xff; // image B, major (x)
        } else if (addr == 0x807c) {
            return utils::version::image_B_version() >> 16 & 0xff; // image B, minor (y)
        } else if (addr == 0x807f) {
            return _v807f;
        } else if (addr == 0x81ff) {
            return _v81ff;
        }

        if (sys_msa.nvrDownloaded) {
            ret = sys_msa._cfp_nvr_ptr[addr - CFP_NVR_BASEADDR];
        } else {
            if ((addr - CFP_NVR_BASEADDR) < 0x80) {
                ret = CFP_NVR1_VAL[addr - CFP_NVR_BASEADDR];
            } else if ((addr - CFP_NVR_BASEADDR) < 0x100) {
                ret = CFP_NVR2_VAL[addr - CFP_NVR_BASEADDR - 0x80];
            } else if ((addr - CFP_NVR_BASEADDR) < 0x180) {
                ret = CFP_NVR3_VAL[addr - CFP_NVR_BASEADDR - 0x100];
            } else if ((addr - CFP_NVR_BASEADDR) < 0x200) {
                ret = CFP_NVR4_VAL[addr - CFP_NVR_BASEADDR - 0x180];
            }
        }
        break;
    case REG_TYPE::USER_NVR /* value */:
        ret = sys_msa.anyNvrPasswordIsVerified() ?  _user_nvr[addr - CFP_USER_NVR_BASEADDR] : 0xffff;
        // ret = _user_nvr[addr - CFP_USER_NVR_BASEADDR];
        break;
    case REG_TYPE::VENDOR_NVR /* value */:
        ret = _vendor_nvr[addr - CFP_VENDOR_NVR_BASEADDR];
        // ret = sys_msa.anyNvrPasswordIsVerified() ? _vendor_nvr[addr - CFP_VENDOR_NVR_BASEADDR] : 0xffff;
        break;
    case REG_TYPE::MODULE_VR1 /* value */:
        ret = (addr >= 0xB000 && addr <= 0xB003) ? 0xffff : _module_vr1[addr - MODULE_VR1_BASEADDR];
        break;
    case REG_TYPE::NETWORK_VR1 /* value */:
        ret = _network_vr1[addr - NETWORK_VR1_BASEADDR];
        break;
    case REG_TYPE::NETWORK_VR2 /* value */:
        ret = _network_vr2[addr - NETWORK_VR2_BASEADDR];
        break;
    case REG_TYPE::HOST_VR1 /* value */:
        ret = _host_vr1[addr - HOST_VR1_BASEADDR];
        break;
    case REG_TYPE::NETWORK_PM_VR2 /* value */:
        ret = _network_pm_vr2[addr - NETWORK_PM_VR2_BASEADDR];
        break;
    case REG_TYPE::BULK_DATA_VR /* value */:
        ret = sys_ddbg._regs[addr - BULK_DATA_VR_BASEADDR + BULK_DATA_REDEFINE_OFFSET];
        break;
    case REG_TYPE::BULK1_DATA_VR /* value */:
        ret = sys_ddbg._regs[addr - BULK1_DATA_VR_BASEADDR + BULK_DATA_REDEFINE_OFFSET];
        break;
    case REG_TYPE::VENDOR_PRIVATE /* value */:

        if (0x900E == addr) {
            uint8_t image_A_build = utils::version::image_A_version() >> 8 & 0xff;
            uint8_t image_B_build = utils::version::image_B_version() >> 8 & 0xff;
            return (image_B_build << 8 | image_A_build);
        }       
        sys_msa.set_multi_word_flag(addr);
        ret = _vendor_private[addr - VENDOR_PRIVATE_BASEADDR];
        break;
    case REG_TYPE::EXT_VENDOR_PRIVATE /* value */:
        ret = _ext_vendor_private[addr - EXT_VENDOR_PRIVATE_BASEADDR];
        break;
    case REG_TYPE::VENDOR_0x9600 /* value */:
        ret = _vendor_0x9600[addr - VENDOR_0x9600_BASEADDR];
        break;
    case REG_TYPE::VENDOR_0x9700 /* value */:
        ret = _vendor_0x9700[addr - VENDOR_0x9700_BASEADDR];
        break;
    case REG_TYPE::VENDOR_0x9800 /* value */:
        ret = _vendor_0x9800[addr - VENDOR_0x9800_BASEADDR];
        break;
    case REG_TYPE::CFG_COMMON_PRIVATE /* value */:
        ret = sys_msa._cfp_cfg_common_ptr[addr - CFG_COMMON_BASEADDR];
        break;
    case REG_TYPE::CFG_OTHER_PRIVATE /* value */:
        ret = sys_msa._cfp_cfg_other_ptr[addr - CFG_OTHER_BASEADDR];
        break;
    case REG_TYPE::VENDOR_0xD800 /* value */:
        if (0xD804 == addr) {
            return utils::version::image_A_version() >> 16;
        } else if (0xD805 == addr) {
            return utils::version::image_A_version() & 0xffff;
        } else if (0xD806 == addr) {
            return utils::version::image_B_version() >> 16;
        } else if (0xD807 == addr) {
            return utils::version::image_B_version() & 0xffff;
        }
        ret = _vendor_0xD800[addr - VENDOR_0xD800_BASEADDR];
        break;
    }
    sys_msa.cor_sub(addr, regType);
    return ret;
}
//multi-word(float) read
void MSA::set_multi_word_flag(uint16_t addr) {
    if ((addr < 0x905A) || addr > 0x906D) return;
    for (int i = 0; i < (sizeof(reg_multi) / sizeof(REG_MULTI)); i++) {
        if (addr == reg_multi[i].regAddr) {
            if(1 == reg_multi[i].multi_type) {
                multi_word_flag(reg_multi[i].flag_id, true);
            } else if (2 == reg_multi[i].multi_type) {
                multi_word_flag(reg_multi[i].flag_id, false);
            }
        }
    }
}

bool MSA::check_multi_word_flag(uint16_t addr) {
    if ((addr < 0x905A) || addr > 0x906D) return false;
    for (int i = 0; i < (sizeof(reg_multi) / sizeof(REG_MULTI)); i++) {
        if (addr == reg_multi[i].regAddr) {
            return multi_word_flag(reg_multi[i].flag_id);
        }
    }
    return false;
}

//Clear-On-Read
void MSA::cor(uint16_t addr) {
    REG_TYPE regType = within(addr);
    cor_sub(addr, regType);
}
/*
Clear-On-Read regs:
// Module VR1 COR B022-B027, B054,
// NETWORK VR1 COR B1B0-B1DF, B220-B22F, B260-B26F,
// NETWORK VR2 COR B590-B59F,
// HOST VR1 COR B610-B61F, B660-B66F, B6A0-B6AF, B710-B71F,
*/
void MSA::cor_sub(uint16_t addr, REG_TYPE regType) {
    switch (regType /* expression */) {
    case REG_TYPE::MODULE_VR1 /* value */:
        if (((addr >= 0xB022) && (addr <= 0xB027)) || (0xB054 == addr)) {
            _module_vr1[addr - MODULE_VR1_BASEADDR] = 0;
        } else if (addr == 0xB004) {
            _module_vr1[addr - MODULE_VR1_BASEADDR] &=
                ~(1 << 2 | 1 << 3); // set idle flag after read
        }
        break;
    case REG_TYPE::NETWORK_VR1 /* value */:
        if (((addr >= 0xB1B0) && (addr <= 0xB1DF)) ||
            ((addr >= 0xB220) && (addr <= 0xB22F)) ||
            ((addr >= 0xB260) && (addr <= 0xB26F))) {
            _network_vr1[addr - NETWORK_VR1_BASEADDR] = 0;
        }
        break;
    case REG_TYPE::NETWORK_VR2 /* value */:
        if (((addr >= 0xB590) && (addr <= 0xB59F))) {
            _network_vr2[addr - NETWORK_VR2_BASEADDR] = 0;
        }
        break;
    case REG_TYPE::HOST_VR1 /* value */:
        if (((addr >= 0xB610) && (addr <= 0xB61F)) ||
            ((addr >= 0xB660) && (addr <= 0xB66F)) ||
            ((addr >= 0xB6A0) && (addr <= 0xB6AF)) ||
            ((addr >= 0xB710) && (addr <= 0xB71F))) {
            _host_vr1[addr - HOST_VR1_BASEADDR] = 0;
        }
        break;
    case REG_TYPE::EXT_VENDOR_PRIVATE:
        // if (addr == 0x9097) {
        //     _ext_vendor_private[addr - EXT_VENDOR_PRIVATE_BASEADDR] = 0;
        // }
        break;
    default:
        break;
    }
}

uint16_t MSA::read_nvr_word(uint16_t addr) {
    // return (MSA::internal_read(addr) << 8) | MSA::internal_read(addr + 1);
    return (MSA::internal_read_sub(addr, REG_TYPE::CFP_NVR) << 8) | MSA::internal_read_sub(addr + 1, REG_TYPE::CFP_NVR);
}

uint16_t MSA::external_read_nvr_word(uint16_t addr) {
    return (MSA::external_read_sub(addr, REG_TYPE::CFP_NVR) << 8) | MSA::external_read_sub(addr + 1, REG_TYPE::CFP_NVR);
}

void MSA::prgAlrm_process() {
    static uint8_t last_state_1 = 0, last_state_2 = 0, last_state_3 = 0;
    static bool initialized_1 = false;
    static bool initialized_2 = false;
    static bool initialized_3 = false;
    app::vio::DIO prgAlarmPin1(app::vio::DIO::ID::PRG_ALRM1);
    app::vio::DIO prgAlarmPin2(app::vio::DIO::ID::PRG_ALRM2);
    app::vio::DIO prgAlarmPin3(app::vio::DIO::ID::PRG_ALRM3);
    prgAlrm_process_one(&prgAlarmPin1, prgAlarm1Src, &last_state_1, &initialized_1);
    prgAlrm_process_one(&prgAlarmPin2, prgAlarm2Src, &last_state_2, &initialized_2);
    prgAlrm_process_one(&prgAlarmPin3, prgAlarm3Src, &last_state_3, &initialized_3);
}

void MSA::prgAlrm_process_one(app::vio::DIO *prgAlarmPin, uint8_t prgAlrmSrc, uint8_t *last_state, bool *initialized) {
    B01DVAL b01dval;
    b01dval.word = internal_read(0xB01D);
    uint8_t state;
    switch (prgAlrmSrc) {
    case PRGALRM_NOT_ACTIVE:
        state = 0;
        break;
    case PRGALRM_HIPWRON:
        state = b01dval.bit.hiPwrOn_RO || task_fsm.is_txOffOrAbove() ? 1 : 0;
        break;
    case PRGALRM_READY:
        state = task_fsm.is_Ready() ? 1 : 0;
        break;
    case PRGALRM_FAULT:
        state = task_fsm.is_Fault() ? 1 : 0;
        break;
    case PRGALRM_RX_ALRM: // RX_LOS + RX_NETWORK_LOL
        state = b01dval.bit.rxLOS_RO || b01dval.bit.rxNetworkLOL_RO;
        break;
    case PRGALRM_TX_ALRM: // TX_LOSF + TX_HOST_LOL + TX_CMU_LOL
        state = b01dval.bit.txLOSF_RO || b01dval.bit.txHostLOL_RO || b01dval.bit.txCmuLOL_RO;
        break;
    case PRGALRM_RX_NETWORK_LOL:
        state = b01dval.bit.rxNetworkLOL_RO;
        break;
    case PRGALRM_TX_LOSF:
        state = b01dval.bit.txLOSF_RO;
        break;
    case PRGALRM_TX_HOST_LOL:
        state = b01dval.bit.txHostLOL_RO;
        break;
    case PRGALRM_OOA:
        break;
    case PRGALRM_MODULE_WRITE_READY:
        state = MSA::internal_read(0xb050) >> 15 & 1;
        break;
#if HAS_QUICK_LOF        
    case PRGALRM_RX_LOF:
        state = has_lof_alarm;
        break;
#endif        
    }
    
    if (*initialized == false || state != *last_state)
    // if (1) // stress-test
    {
        prgAlarmPin->state(state ? app::vio::DIO::State::HIGH : app::vio::DIO::State::LOW);
        *last_state = state;
        *initialized = true;
    }
}

uint32_t MSA::get_mask(uint8_t bit_end, uint8_t bit_start) { // bit_end <= 31, bit_start >= 0
    uint32_t mask = ((0xffffffff >> (31 - bit_end)) & ~(0xffffffff >> (31 - bit_start + 1)));
    return mask;
}

uint16_t MSA::convert_to_AH_HOC_type(uint64_t decimalData) {
    AD_HOC_TYPE_u ah_hoc_data;
    ah_hoc_data.data_word = 0;
    while (decimalData > 1023) {
        ah_hoc_data.data_bit.Exponent++;
        decimalData = decimalData / 2;
    }
    ah_hoc_data.data_bit.Mantissa = (uint16_t)decimalData;
    return ah_hoc_data.data_word;
}


void MSA::getHostRXStatusData(uint8_t lane) {
    typedef union {
        canopus::IPHI_GetHostRxStatus_rsp_t IPHI_GetHostRxStatus_t;
        canopus::IPHI_GetHostPulseResponse_rsp_t IPHI_GetHostPulseResponse_t;
        canopus::IPHI_ReadRegister_rsp_t IPHI_ReadRegister_t;
    } HOST_RX_STATUS_T;

    HOST_RX_STATUS_T _tmp;
    canopus::IPHI_GetHostRxStatus_rsp_t *rsp = (canopus::IPHI_GetHostRxStatus_rsp_t*)&_tmp;
    rsp = dsp_canopus.GetHostRxStatus(lane, rsp);
    sys_msa.internal_write(0x90F0, rsp->cstune);
    sys_msa.internal_write(0x90F1, rsp->rstune);
    sys_msa.internal_write(0x90F2, rsp->vga_gain1);
    sys_msa.internal_write(0x90F3, rsp->vga_gain2);
    sys_msa.internal_write(0x90F4, rsp->term_att);

    canopus::IPHI_GetHostPulseResponse_rsp_t *rsp1 = (canopus::IPHI_GetHostPulseResponse_rsp_t*)&_tmp;
    rsp1 = dsp_canopus.GetHostPulseResponse(lane, rsp1);
    sys_msa.internal_write_uint32(0x90F5, rsp1->rsp_val[2], pdBIG_ENDIAN); // PRE1 
    sys_msa.internal_write_uint32(0x90F7, rsp1->rsp_val[3], pdBIG_ENDIAN); // CURSOR
    sys_msa.internal_write_uint32(0x90F9, rsp1->rsp_val[4], pdBIG_ENDIAN); // POST1

    uint64_t dfe_addr[] = {0x8080415c, 0x8080495c, 0x8080c15c, 0x8080c95c, 0x8081415c, 0x8081495c, 0x8081c15c, 0x8081c95c};
    canopus::IPHI_ReadRegister_rsp_t *rsp2 = (canopus::IPHI_ReadRegister_rsp_t*)&_tmp;
    rsp2 = dsp_canopus.ReadRegister(dfe_addr[lane], rsp2);
    sys_msa.internal_write(0x90FB, rsp2->value & 0x1ff); // bit 8 - 0
}


#if 0
void MSA::wait_itla_is_ready(uint8_t seconds) {
    uint64_t lastTime = sys_hrc.current();
    while (true) {
        if (itla.wip()) {
            utils::rtos::delay(1);
            if (abs(sys_hrc.current() - lastTime) > seconds * utils::clock::hrc::TICKS_PER_S) {
                break;
            }
        } else {
            app::msa::MSA::internal_write_bit(0x9008, 3, 1);
            app::msa::MSA::internal_write_bit(0x9009, 1, 1);
            break;
        }
    }
}
#endif

void MSA::wait_abc_is_ready(uint8_t seconds) {
    uint64_t lastTime = sys_hrc.current();
    while (true) {
        if (imc_abc.stage_get_all() != 0x3f) { // wait abc ready
            utils::rtos::delay(50);
            if (abs(sys_hrc.current() - lastTime) > seconds * utils::clock::hrc::TICKS_PER_S) {
#ifdef DEBUG
                utils::debug::printf("wait abc %d s timeout! \n", seconds);
#endif
                break;
            }
        } else {
            app::msa::MSA::internal_write_bit(0x9008, 4, 1);
            break;
        }
    }
}

void MSA::wait_itla_abc_is_ready(uint8_t seconds) {
    uint64_t lastTime = sys_hrc.current();
    bool itla_is_ready = false;
    bool abc_is_ready = false;
    while (true) {
        if (!abc_is_ready) {
            if (imc_abc.stage_get_all() == 0x3f) {
                abc_is_ready = true;
                app::msa::MSA::internal_write_bit(0x9008, 4, 1);
            }
        }
        if (!itla_is_ready) {
            if (!itla.wip()) {
                itla_is_ready = true;
                app::msa::MSA::internal_write_bit(0x9008, 3, 1);
                app::msa::MSA::internal_write_bit(0x9009, 1, 1);
            }
        }
        if (abc_is_ready && itla_is_ready) break;
        if (abs(sys_hrc.current() - lastTime) > seconds * utils::clock::hrc::TICKS_PER_S) {
#ifdef DEBUG
            utils::debug::printf("wait itla_abc timeout!,%d \n", seconds);
#endif
            break;
        }
        utils::rtos::delay(50);
    }
}

PM_STAT total_pm_egress[2];

void MSA::reset_total_pm_egress(uint8_t i) {
    if (i == 0) {
        memset((void*)&total_pm_egress[0], 0, sizeof(PM_STAT));
        MSA::internal_write_uint32(0x9272, 0, pdBIG_ENDIAN);
        MSA::internal_write(0x9292, 0);
        MSA::internal_write(0x9293, 0);
    } else if (i == 1) {
        memset((void*)&total_pm_egress[1], 0, sizeof(PM_STAT));
        MSA::internal_write_uint32(0x9274, 0, pdBIG_ENDIAN);
        MSA::internal_write(0x9294, 0);
        MSA::internal_write(0x9295, 0);
    }
}

PM_STAT total_pm_ingress;
void MSA::reset_total_pm_ingress() {
    memset((void*)&total_pm_ingress, 0, sizeof(PM_STAT));
    sys_msa.internal_write(0xB5C9, 0);
    sys_msa.internal_write(0xB5CA, 0);
    sys_msa.internal_write_uint64(0x9064, 0, pdBIG_ENDIAN); // 0x9064, 0x9065, 0x9066, 0x9067, clear Network FEC uncorrect
    sys_msa.internal_write(0x9050, 0); // clear network rx BER
    sys_msa.internal_write(0x9051, 0); // clear network rx BER
    sys_msa.internal_write(0x9070, 0); // clear network rx BER
    sys_msa.internal_write(0x9071, 0); // clear network rx BER
    sys_msa.internal_write_uint64(0xB5CB, 0, pdBIG_ENDIAN);
}

void MSA::stat_pm_over_interval() {
    int16_t outputDBM;
    int16_t inputDBM;
    float outputMW;

    outputDBM = (int16_t)(sys_ddm.getDDMTxPower() * 100);
    inputDBM = (int16_t)(sys_ddm.getDDMRxPower() * 100);
    sys_msa.internal_write(0xB4B0, outputDBM); // avg, unit: 0.01dbm
    sys_msa.internal_write(0xB4C0, outputDBM); // minimum
    sys_msa.internal_write(0xB4D0, outputDBM); // maximum
    sys_msa.internal_write(0xB4F0, inputDBM);  // average
    sys_msa.internal_write(0xB500, inputDBM);  // minimum
    sys_msa.internal_write(0xB510, inputDBM);  // maximum
}
#if 0
void MSA::performance_monitoring() {

    fec_stat();

    if (task_fsm.is_Ready() && !sys_ddm.is_above_200G()) {
        if (sys_msa.networkCheckerEn && ec::dsp::dsp_is_ready()) {
            network_rx_prbs_stat(); // PRBS - network 
        }

        if (sys_msa.hostUnframeCheckerEn && ec::dsp::dsp_is_ready()) {
            host_unframe_tx_prbs_stat(); // PRBS - host unframe
        }

        if (sys_msa.hostFramePrbsCheckerEn && ec::dsp::dsp_is_ready()) {
            host_frame_tx_prbs_stat(); // PRBS - host frame
        }
        fill_b800_b880_cd_report();
        otn_pm();

#if HAS_ETHERNET        
        ethernet_pm();
#endif  

    }

    sys_msa.internal_write(0xB5B0, 0);
    for (auto lane = 0; lane < 8; lane++) {
        sys_msa.internal_write(0xB730, 0);
    }
}
#endif

#if 0
void MSA::fec_stat(void) {
    uint16_t count = 0; // ad-Hoc
    uint64_t network_ingress_bit_count = 0;
    uint64_t network_ingress_corrected_error_count = 0;
    uint64_t network_ingress_uncorrected_codeword_count = 0;

    IPHI_GetErrorCorrectionStatistics_rsp_t _pm_buf;
    IPHI_GetErrorCorrectionStatistics_rsp_t *tmp; // = (IPHI_GetErrorCorrectionStatistics_rsp_t*)&_pm_buf;
    if (ec::dsp::dsp_is_ready()) {
        tmp = dsp_canopus.GetErrorCorrectionStatistics(sys_ddm.dsp_use_channel_1, CANOPUS_IPHI_DIRECTION_DIRECTION__EGRESS, (IPHI_GetErrorCorrectionStatistics_rsp_t*)&_pm_buf);
        MSA::internal_write_uint64(0x9030, tmp->accum_bit_count, pdLITTLE_ENDIAN); // 0x9030, 0x9031, 0x9032, 0x9033
        MSA::internal_write_uint64(0x9034, tmp->accum_corrected_error_count, pdLITTLE_ENDIAN); // 0x9034, 0x9035, 0x9036, 0x9037
        MSA::internal_write(0x906e, tmp->accum_uncorrected_codeword_count & 0xffff);
        total_pm_egress[0].accum_uncorrected_codeword_count += tmp->accum_uncorrected_codeword_count;
        MSA::internal_write_uint32(0x9272, (total_pm_egress[0].accum_uncorrected_codeword_count) & 0xffffffff, pdBIG_ENDIAN); // 0x9272, 0x9273

        if (!sys_msa.multi_word_flag(MSA::ID_9292)) {
            sys_msa.internal_write_bit(0x901E, 2, tmp->accum_bit_count ? 1 : 0);
            if (tmp->accum_bit_count > 0) {
                MSA::internal_write_float(0x9292, (float)tmp->accum_corrected_error_count / (float)tmp->accum_bit_count, pdBIG_ENDIAN); // 0x9292, 0x9293
            } 
            // else {
            //     MSA::internal_write_float(0x9292, 0, pdBIG_ENDIAN);
            // }
        }
#ifdef HAS_DSP_DELAY                        
        utils::rtos::delay(10); // DSP_DELAY
#endif                        
    }

    if (ec::dsp::dsp_is_ready()) {
        tmp = dsp_canopus.GetErrorCorrectionStatistics(sys_ddm.dsp_use_channel_2, CANOPUS_IPHI_DIRECTION_DIRECTION__EGRESS, (IPHI_GetErrorCorrectionStatistics_rsp_t*)&_pm_buf);
        sys_msa.internal_write_uint64(0x9038, tmp->accum_bit_count, pdLITTLE_ENDIAN); // 0x9038, 0x9039, 0x903a, 0x903b
        sys_msa.internal_write_uint64(0x903c, tmp->accum_corrected_error_count, pdLITTLE_ENDIAN); // 0x903c, 0x903d, 0x903e, 0x903f
        sys_msa.internal_write(0x906f, tmp->accum_uncorrected_codeword_count & 0xffff);

        total_pm_egress[1].accum_uncorrected_codeword_count += tmp->accum_uncorrected_codeword_count;
        MSA::internal_write_uint32(0x9274, (total_pm_egress[1].accum_uncorrected_codeword_count) & 0xffffffff, pdBIG_ENDIAN); // 0x9274, 0x9275
        if (!sys_msa.multi_word_flag(MSA::ID_9294)) {
            sys_msa.internal_write_bit(0x901E, 3, tmp->accum_bit_count ? 1 : 0);
            if (tmp->accum_bit_count > 0) {
                MSA::internal_write_float(0x9294, (float)tmp->accum_corrected_error_count / (float)tmp->accum_bit_count, pdBIG_ENDIAN); // 0x9294, 0x9295
            }
            // else {
            //     MSA::internal_write_float(0x9294, 0, pdBIG_ENDIAN);
            // }
        }

#ifdef HAS_DSP_DELAY                        
        utils::rtos::delay(10); // DSP_DELAY
#endif                        
    }

    if (ec::dsp::dsp_is_ready()) {
        tmp = dsp_canopus.GetErrorCorrectionStatistics(sys_ddm.dsp_use_channel_1, CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, (IPHI_GetErrorCorrectionStatistics_rsp_t*)&_pm_buf);
        network_ingress_bit_count = tmp->accum_bit_count;
        network_ingress_corrected_error_count = tmp->accum_corrected_error_count;
        network_ingress_uncorrected_codeword_count = tmp->accum_uncorrected_codeword_count;
#ifdef HAS_DSP_DELAY                        
        utils::rtos::delay(10); // DSP_DELAY
#endif                        

    }

    if (ec::dsp::dsp_is_ready()) {
        tmp = dsp_canopus.GetErrorCorrectionStatistics(sys_ddm.dsp_use_channel_2, CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, (IPHI_GetErrorCorrectionStatistics_rsp_t*)&_pm_buf);
        network_ingress_bit_count += tmp->accum_bit_count;
        network_ingress_corrected_error_count += tmp->accum_corrected_error_count;
        network_ingress_uncorrected_codeword_count += tmp->accum_uncorrected_codeword_count;
#ifdef HAS_DSP_DELAY                        
        utils::rtos::delay(10); // DSP_DELAY
#endif                        

    }

    MSA::internal_write_uint48(0xB5C0, network_ingress_corrected_error_count & 0xffffffff, pdBIG_ENDIAN); // 0xB5C0, 0xB5C1, 0xB5C2
    MSA::internal_write_uint32(0xB5C3, network_ingress_uncorrected_codeword_count & 0xffffffff, pdBIG_ENDIAN); // 0xB5C3, 0xB5C4

    sys_msa.internal_write_bit(0x901E, 0, network_ingress_bit_count > 0 ? 1 : 0);
    if (network_ingress_bit_count > 0) {
        float ratio = (float)network_ingress_corrected_error_count / (float)network_ingress_bit_count;
        if (!sys_msa.multi_word_flag(MSA::ID_9070)) {
            MSA::internal_write_float(0x9070, ratio, pdBIG_ENDIAN); // 0x9070, 0x9071
        }
        if (!sys_msa.multi_word_flag(MSA::ID_9050)) {
            MSA::internal_write_float(0x9050, ratio, pdBIG_ENDIAN); // 0x9050, 0x9051
        }
    }

    total_pm_ingress.accum_bit_count += network_ingress_bit_count;
    total_pm_ingress.accum_corrected_error_count += network_ingress_corrected_error_count;
    total_pm_ingress.accum_uncorrected_codeword_count += network_ingress_uncorrected_codeword_count;

    count = convert_to_AH_HOC_type(total_pm_ingress.accum_corrected_error_count);
    sys_msa.internal_write(0xB5C9, count);

    count = convert_to_AH_HOC_type(total_pm_ingress.accum_uncorrected_codeword_count);
    sys_msa.internal_write(0xB5CA, count);

    sys_msa.internal_write_uint64(0xB5CB, network_ingress_bit_count, pdBIG_ENDIAN); // 0xB5CB, 0xB5CC, 0xB5CD, 0xB5CE
    sys_msa.internal_write_uint64(0x9064, total_pm_ingress.accum_uncorrected_codeword_count, pdBIG_ENDIAN); // 0x9064, 0x9065, 0x9066, 0x9067
 
}
#endif

#if 0
PM_PRBS total_network_rx_prbs;

void MSA::network_rx_prbs_clear(void) {
    memset((void*)&total_network_rx_prbs, 0, sizeof(total_network_rx_prbs));
    sys_msa.internal_write(0xB038, 0);
    sys_msa.internal_write(0xB310, 0);
    sys_msa.internal_write_uint64(0xB5D0, 0, pdBIG_ENDIAN);
    sys_msa.internal_write_uint64(0xB5D4, 0, pdBIG_ENDIAN);    
}

void MSA::network_rx_prbs_stat(void) {

    IPHI_GetOtuTestPatternCheckerStatistics_rsp_t _pm_buf;
    IPHI_GetOtuTestPatternCheckerStatistics_rsp_t *rsp; // = (IPHI_GetOtuTestPatternCheckerStatistics_rsp_t*)&_pm_buf;

    uint16_t count;
    uint64_t accum_prbs_bit_count, accum_prbs_error_count;
    rsp = dsp_canopus.GetOtuTestPatternCheckerStatistics(sys_ddm.dsp_use_channel_1, CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, (IPHI_GetOtuTestPatternCheckerStatistics_rsp_t*)&_pm_buf);
    total_network_rx_prbs.accum_prbs_bit_count += rsp->accum_prbs_bit_count;
    total_network_rx_prbs.accum_prbs_error_count += rsp->accum_prbs_error_count;
    accum_prbs_bit_count = rsp->accum_prbs_bit_count;
    accum_prbs_error_count = rsp->accum_prbs_error_count;
#ifdef HAS_DSP_DELAY                        
    utils::rtos::delay(10); // DSP_DELAY
#endif                        

    rsp = dsp_canopus.GetOtuTestPatternCheckerStatistics(sys_ddm.dsp_use_channel_2, CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, (IPHI_GetOtuTestPatternCheckerStatistics_rsp_t*)&_pm_buf);
    total_network_rx_prbs.accum_prbs_bit_count += rsp->accum_prbs_bit_count;
    total_network_rx_prbs.accum_prbs_error_count += rsp->accum_prbs_error_count;
    accum_prbs_bit_count += rsp->accum_prbs_bit_count;
    accum_prbs_error_count += rsp->accum_prbs_error_count;
#ifdef HAS_DSP_DELAY                        
    utils::rtos::delay(10); // DSP_DELAY
#endif                        

    count = convert_to_AH_HOC_type(total_network_rx_prbs.accum_prbs_bit_count);
    sys_msa.internal_write(0xB038, count);

    count = convert_to_AH_HOC_type(total_network_rx_prbs.accum_prbs_error_count);
    sys_msa.internal_write(0xB310, count);

    MSA::internal_write_uint64(0xB5D0, accum_prbs_bit_count, pdBIG_ENDIAN); // 0xB5D0, 0xB5D1, 0x90D2, 0x90D3
    MSA::internal_write_uint64(0xB5D4, accum_prbs_error_count, pdBIG_ENDIAN); // 0xB5D4, 0xB5D5, 0xB5D6, 0xB5D7

}
#endif

#if 0
uint8_t MSA::detect_signal_type() {
    uint8_t signal_type = 0;
    for (int i =0; i<4; i++ ){
        if(0 != (signal_type = sys_ddm.ddm_other_inram.signal_type[i])); 
    }
    return signal_type;
}

#if HAS_ETHERNET
void MSA::ethernet_stat_clear(uint8_t direction) {
    if (direction == CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS) {
        MSA::internal_write_uint64(0x9222 + 0 * 4, 0, pdBIG_ENDIAN);
        MSA::internal_write_uint64(0x9222 + 1 * 4, 0, pdBIG_ENDIAN);
    } else {
        MSA::internal_write_uint64(0x9296 + 0 * 4, 0, pdBIG_ENDIAN);
        MSA::internal_write_uint64(0x9296 + 1 * 4, 0, pdBIG_ENDIAN);
    }
}


void MSA::ethernet_stat_two_frame(uint8_t direction) {

    uint8_t framers[] = {sys_ddm.dsp_use_channel_1, sys_ddm.dsp_use_channel_2};
    IPHI_GetEthernetCounters_rsp_t *rsp;
    for (int i = 0; i < 2; i++) {
        rsp = dsp_canopus.GetEthernetCounters(framers[i], direction);
        if (rsp != NULL) {
            if (direction == CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS) {
                MSA::internal_write_uint64(0x9222 + i * 8 + 0, rsp->ether_stats_pkts, pdBIG_ENDIAN); // 0x9222,0x9223,0x9224,0x9225
                MSA::internal_write_uint64(0x9222 + i * 8 + 4, rsp->ether_stats_octets, pdBIG_ENDIAN); // 0x9226,0x9227,0x9228,0x9229
            } else {
                MSA::internal_write_uint64(0x9296 + i * 8 + 0, rsp->ether_stats_pkts, pdBIG_ENDIAN); // 0x9296,0x9297,0x9298,0x9299
                MSA::internal_write_uint64(0x9296 + i * 8 + 4, rsp->ether_stats_octets, pdBIG_ENDIAN); // 0x929a,0x929b,0x929c,0x929d
            }
#ifdef HAS_DSP_DELAY                        
            utils::rtos::delay(10);
#endif                        
        }
    }
}
void MSA::ethernet_stat_four_frame(uint8_t direction) {

    IPHI_GetEthernetCounters_rsp_t *rsp;
    rsp = dsp_canopus.GetEthernetCounters(4, direction);
    if (rsp != NULL) {
        if (direction == CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS) {
            MSA::internal_write_uint64(0x9222 + 0, rsp->ether_stats_pkts, pdBIG_ENDIAN);
            MSA::internal_write_uint64(0x9222 + 4, rsp->ether_stats_octets, pdBIG_ENDIAN);
        } else {
            MSA::internal_write_uint64(0x9296 + 0, rsp->ether_stats_pkts, pdBIG_ENDIAN);
            MSA::internal_write_uint64(0x9296 + 4, rsp->ether_stats_octets, pdBIG_ENDIAN);
        }
#ifdef HAS_DSP_DELAY                        
        utils::rtos::delay(10);
#endif  
    }

}

void MSA::ethernet_pm(void) {
    if (app::msa::MSA::DISABLE_ETHERNET_PM() || !ec::dsp::dsp_is_ready()) {
        return;
    }
    uint8_t signal_type = MSA::detect_signal_type();
    if (signal_type == CANOPUS_IPHI_SIGNAL_TYPE_ST_100GEBA 
        || signal_type == CANOPUS_IPHI_SIGNAL_TYPE_ST_100GEBJSR 
        || signal_type == CANOPUS_IPHI_SIGNAL_TYPE_ST_100GEBJLR) {
        ethernet_stat_two_frame(CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS);
        ethernet_stat_two_frame(CANOPUS_IPHI_DIRECTION_DIRECTION__EGRESS);
    }
    if (signal_type == CANOPUS_IPHI_SIGNAL_TYPE_ST_400GE) {
        ethernet_stat_four_frame(CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS);
        ethernet_stat_four_frame(CANOPUS_IPHI_DIRECTION_DIRECTION__EGRESS);
    }
}
#endif //END OF HAS_ETHERNET

void MSA::otn_pm(void) {
    if (app::msa::MSA::DISABLE_OTN_PM() || !ec::dsp::dsp_is_ready()) {
        return;
    }

    IPHI_GetOtnOhpPmCounters_rsp_t _pm_buf;
    IPHI_GetOtnOhpPmCounters_rsp_t *rsp;

    uint8_t framers[] = {sys_ddm.dsp_use_channel_1, sys_ddm.dsp_use_channel_2};
    uint32_t host_sm_bip8_count = 0, host_sm_bei_count = 0;
    uint32_t network_sm_bip8_count = 0, network_sm_bei_count = 0;

    for (int i = 0; i < 2; i++) {
        // MAP_LEVEL host, LAYER_LEVEL sm
        // rsp = dsp_canopus.GetOtnOhpPmCounters(framers[i], 0, 7, (IPHI_GetOtnOhpPmCounters_rsp_t*)&_pm_buf);
        rsp = dsp_canopus.GetOtnOhpPmCounters(framers[i], CANOPUS_IPHI_OH_MAP_LEVEL_FRAMER_OH_SEL_HOST, 7, (IPHI_GetOtnOhpPmCounters_rsp_t*)&_pm_buf);
        internal_write_bit(0x9087 + 5 * i, 3, rsp->far_ds ? 1 : 0); // 0x9087, 0x908C
        internal_write_bit(0x9087 + 5 * i, 4, rsp->near_ds ? 1 : 0);
        MSA::internal_write_uint64(0x9097 + 8 * i, rsp->near_ebc_count, pdLITTLE_ENDIAN); // ch1: 0x9097, 0x9098, 0x9099, 0x909a,  ch2: 0x909F, 0x90A0, 0x90A1, 0x90A2 
        MSA::internal_write_uint64(0x909B + 8 * i, rsp->far_ebc_count, pdLITTLE_ENDIAN);  // ch1: 0x909B, 0x909C, 0x909D, 0x909E,  ch2: 0x90A3, 0x90A4, 0x90A5, 0x90A6

        host_sm_bip8_count += (uint32_t)rsp->near_ebc_count;
        host_sm_bei_count += (uint32_t)rsp->far_ebc_count;
#ifdef HAS_DSP_DELAY                        
        utils::rtos::delay(10); // DSP_DELAY
#endif                        

        // MAP_LEVEL line, LAYER_LEVEL sm
        // rsp = dsp_canopus.GetOtnOhpPmCounters(sys_ddm.dsp_use_channel_1, 3, 7, (IPHI_GetOtnOhpPmCounters_rsp_t*)&_pm_buf);
        // internal_write_bit(0x9091 + 5 * i, 3, rsp->far_ds ? 1 : 0); // 0x9091, 0x9096
        // internal_write_bit(0x9091 + 5 * i, 4, rsp->near_ds ? 1 : 0);
        rsp = dsp_canopus.GetOtnOhpPmCounters(framers[i], CANOPUS_IPHI_OH_MAP_LEVEL_FRAMER_OH_SEL_LINE, 7, (IPHI_GetOtnOhpPmCounters_rsp_t*)&_pm_buf);
        internal_write_bit(0x9284 + 5 * i, 3, rsp->far_ds ? 1 : 0); // 0x9284, 0x9289
        internal_write_bit(0x9284 + 5 * i, 4, rsp->near_ds ? 1 : 0);
        MSA::internal_write_uint64(0x90A7 + 8 * i, rsp->near_ebc_count, pdLITTLE_ENDIAN); // ch1:0x90A7, 0x90A8, 0x90A9, 0x90AA,  ch2: 0x90AF, 0x90B0, 0x90B1, 0x90B2
        MSA::internal_write_uint64(0x90AB + 8 * i, rsp->far_ebc_count, pdLITTLE_ENDIAN);  // ch1:0x90AB, 0x90AC, 0x90AD, 0x90AE,  ch2: 0x90B3, 0x90B4, 0x90B5, 0x90B6
        network_sm_bip8_count += (uint32_t)rsp->near_ebc_count;
        network_sm_bei_count += (uint32_t)rsp->far_ebc_count;

#ifdef HAS_DSP_DELAY                        
        utils::rtos::delay(10); // DSP_DELAY
#endif                        
    }

    MSA::internal_write_uint32(0xB740, host_sm_bip8_count, pdBIG_ENDIAN); // 0xb740,0xb741
    MSA::internal_write_uint32(0xB742, host_sm_bei_count, pdBIG_ENDIAN); // 0xb742,0xb743
    MSA::internal_write_uint32(0xB5C5, network_sm_bip8_count, pdBIG_ENDIAN); // 0xb5c5,0xb5c6
    MSA::internal_write_uint32(0xB5C7, network_sm_bei_count, pdBIG_ENDIAN); // 0xb5c7,0xb5c8

}
#endif

#if 0
void MSA::fill_b800_b880_cd_report(void) {
    if (app::msa::MSA::DISABLE_CD_REPORT() || !ec::dsp::dsp_is_ready()) {
        return;
    }

    canopus::IPHI_GetLineOpticalChannelMonitorsAll_rsp_t _pm_buf;
    canopus::IPHI_GetLineOpticalChannelMonitorsAll_rsp_t *rsp; //  = &_pm_buf;
    rsp = dsp_canopus.GetLineOpticalChannelMonitorsAll((canopus::IPHI_GetLineOpticalChannelMonitorsAll_rsp_t*)&_pm_buf);
    sys_msa.internal_write(0xB800, (int16_t)(-1 * rsp->cd_average * 1000.0f / (1 << 6)) >> 16);    // current ns->ps
    sys_msa.internal_write(0xB810, (int16_t)(-1 * rsp->cd_average * 1000.0f / (1 << 6)) & 0xFFFF); 
    sys_msa.internal_write(0xB820, (int16_t)(-1 * rsp->cd_average * 1000.0f / (1 << 6)) >> 16); // average ns->ps
    sys_msa.internal_write(0xB830, (int16_t)(-1 * rsp->cd_average * 1000.0f / (1 << 6)) & 0xFFFF);
    sys_msa.internal_write(0xB840, (int16_t)(-1 * rsp->cd_min * 1000.0f / (1 << 6)) >> 16);
    sys_msa.internal_write(0xB850, (int16_t)(-1 * rsp->cd_min * 1000.0f / (1 << 6)) & 0xFFFF);
    sys_msa.internal_write(0xB860, (int16_t)(-1 * rsp->cd_max * 1000.0f / (1 << 6)) >> 16);
    sys_msa.internal_write(0xB870, (int16_t)(-1 * rsp->cd_max * 1000.0f / (1 << 6)) & 0xFFFF);

    sys_msa.internal_write(0xB880, (int16_t)rsp->dgd_average / (1 << 4));
    sys_msa.internal_write(0xB890, (int16_t)rsp->dgd_average / (1 << 4));
    sys_msa.internal_write(0xB8a0, (int16_t)rsp->dgd_min / (1 << 4));
    sys_msa.internal_write(0xB8b0, (int16_t)rsp->dgd_max / (1 << 4));
    
    sys_msa.internal_write(0xB940, rsp->pdl_average * 10 / (1 << 8));
    sys_msa.internal_write(0xB950, rsp->pdl_average * 10 / (1 << 8));
    sys_msa.internal_write(0xB960, rsp->pdl_min * 10 / (1 << 8));
    sys_msa.internal_write(0xB970, rsp->pdl_max * 10 / (1 << 8));

    sys_msa.internal_write(0xB980, rsp->q_average * 10 / (1 << 12));
    sys_msa.internal_write(0xB990, rsp->q_average * 10 / (1 << 12));
    sys_msa.internal_write(0xB9a0, rsp->q_min * 10 / (1 << 12));
    sys_msa.internal_write(0xB9b0, rsp->q_max * 10 / (1 << 12));

    sys_msa.internal_write(0xB9C0, (int16_t)(rsp->cfo_average / 4));
    sys_msa.internal_write(0xB9D0, (int16_t)(rsp->cfo_average / 4));
    sys_msa.internal_write(0xB9E0, (int16_t)(rsp->cfo_min / 4));
    sys_msa.internal_write(0xB9F0, (int16_t)(rsp->cfo_max / 4));

#if HAS_OSNR_CALIBRATION
    int16_t ddm_osnr_calibnum = sys_ddm.ddm_other_inram.num_calib;
    if(ddm_osnr_calibnum > app::ddm::DDM::DDM_OSNR_CALIBRATE_MAX_NUM || ddm_osnr_calibnum <= 0) {
    // if (sys_ddm.ddm_OSNR_CalibNum() == -1) {
        sys_msa.internal_write(0xBA00, (uint16_t)(rsp->osnr_average / 256.f * 10));
        sys_msa.internal_write(0xBA10, (uint16_t)(rsp->osnr_average / 256.f * 10));
        sys_msa.internal_write(0xBA20, (uint16_t)(rsp->osnr_min / 256.f * 10));
        sys_msa.internal_write(0xBA30, (uint16_t)(rsp->osnr_max / 256.f * 10));
    } else {
        float ddm_osnr = sys_ddm.OSNR_calc(); //dB
        sys_msa.internal_write(0xBA00, (uint16_t)(ddm_osnr * 10)); //0.1dB
        sys_msa.internal_write(0xBA10, (uint16_t)(ddm_osnr * 10));
        sys_msa.internal_write(0xBA20, (uint16_t)(ddm_osnr * 10));
        sys_msa.internal_write(0xBA30, (uint16_t)(ddm_osnr * 10));
    }
#else 
    sys_msa.internal_write(0xBA00, (uint16_t)(rsp->osnr_average / 256.f * 10));
    sys_msa.internal_write(0xBA10, (uint16_t)(rsp->osnr_average / 256.f * 10));
    sys_msa.internal_write(0xBA20, (uint16_t)(rsp->osnr_min / 256.f * 10));
    sys_msa.internal_write(0xBA30, (uint16_t)(rsp->osnr_max / 256.f * 10));
#endif

    sys_msa.internal_write(0x906B, (uint16_t)(rsp->esnr_average / 256.f * 10));
    sys_msa.internal_write(0x906C, (uint16_t)(rsp->esnr_min / 256.f * 10));
    sys_msa.internal_write(0x906D,(uint16_t)(rsp->esnr_max / 256.f * 10));

    sys_msa.internal_write(0x905C, (uint16_t)(rsp->esnr_average / 256.f * 10));
    sys_msa.internal_write(0x905D, (uint16_t)(rsp->esnr_average / 256.f * 10));

#ifdef HAS_DSP_DELAY                        
    utils::rtos::delay(10); // DSP_DELAY
#endif                        

}
#endif

#if 0
PM_PRBS host_unframe_pm_prbs[8];

void MSA::host_unframe_tx_prbs_clear(void) {
    memset((void*)host_unframe_pm_prbs, 0, sizeof(host_unframe_pm_prbs));
    for (auto lane = 0; lane < 8; lane++) {
        sys_msa.internal_write(0xB630 + lane, 0);
        sys_msa.internal_write(0x928A + lane, 0);
    }
    sys_msa.internal_write(0xB039, 0);
}

void MSA::host_unframe_tx_prbs_stat(void) {
    uint8_t sync_status = 0;
    uint8_t saturated_status = 0;
    uint16_t count = 0;
    uint64_t total = 0;
    canopus::IPHI_GetHostUnframedTestPatternCheckerStatistics_rsp_t _pm_buf;
    canopus::IPHI_GetHostUnframedTestPatternCheckerStatistics_rsp_t *tmp; // = (IPHI_GetHostUnframedTestPatternCheckerStatistics_rsp_t*)&_pm_buf;

    for (auto lane = 0; lane < 8; lane++) {
        if (sys_ddm.host_ingress_lane_use_flag[lane]) {
            tmp = dsp_canopus.GetHostUnframedTestPatternCheckerStatistics(lane, (canopus::IPHI_GetHostUnframedTestPatternCheckerStatistics_rsp_t*)&_pm_buf);
            host_unframe_pm_prbs[lane].accum_prbs_bit_count += tmp->bit_count;
            host_unframe_pm_prbs[lane].accum_prbs_error_count += tmp->error_count;
            sync_status |= (tmp->sync_status ? 1 : 0) << lane;
            saturated_status |= (tmp->saturated ? 1 : 0) << lane;

#ifdef HAS_DSP_DELAY                        
            utils::rtos::delay(10); // DSP_DELAY
#endif                        
        }
    }

    for (auto lane = 0; lane < 8; lane++) {
        total += host_unframe_pm_prbs[lane].accum_prbs_bit_count;
    }

    sys_msa.internal_write(0x9069, sync_status);
    sys_msa.internal_write(0x906A, saturated_status);

    count = convert_to_AH_HOC_type(total);
    sys_msa.internal_write(0xB039, count);

    for (auto lane = 0; lane < 8; lane++) {
        count = convert_to_AH_HOC_type(host_unframe_pm_prbs[lane].accum_prbs_error_count);
        sys_msa.internal_write(0xB630 + lane, count);

        count = convert_to_AH_HOC_type(host_unframe_pm_prbs[lane].accum_prbs_bit_count);
        sys_msa.internal_write(0x928A + lane, count); // 0x928A, 0x928B, 0x928C, 0x928D, 0x928E, 0x928F, 0x9290, 0x9291 
    }
}


PM_PRBS host_frame_pm_prbs[2];

void MSA::host_frame_tx_prbs_clear(uint8_t i) {
    if (i == 0) {
        memset((void*)&host_frame_pm_prbs[0], 0, sizeof(PM_PRBS));
        MSA::internal_write(0x9212, 0);
        // sys_msa.internal_write(0x9214, 0);
        MSA::internal_write_uint64(0x9040, 0, pdBIG_ENDIAN);
        MSA::internal_write_uint64(0x9044, 0, pdBIG_ENDIAN);
    } else if (i == 1) {
        memset((void*)&host_frame_pm_prbs[1], 0, sizeof(PM_PRBS));
        MSA::internal_write(0x9213, 0);
        // sys_msa.internal_write(0x9215, 0);
        MSA::internal_write_uint64(0x9048, 0, pdBIG_ENDIAN);
        MSA::internal_write_uint64(0x904c, 0, pdBIG_ENDIAN);
    }
}

void MSA::host_frame_tx_prbs_stat(void) {
    canopus::IPHI_GetOtuTestPatternCheckerStatistics_rsp_t _pm_buf;
    canopus::IPHI_GetOtuTestPatternCheckerStatistics_rsp_t *rsp; // = &_rsp;
    canopus::IPHI_ReadRegister_rsp_t *tmp; // = (IPHI_ReadRegister_rsp_t*)&_pm_buf;
    uint16_t count = 0;

    uint32_t host_egress_PRBS_sync_addr[] = {0x84801284, 0x85001284, 0x85801284, 0x86001284};
    // uint32_t network_ingress_PRBS_sync_addr[] = {0x84805058, 0x85005058, 0x85805058, 0x86005058};

    rsp = dsp_canopus.GetOtuTestPatternCheckerStatistics(sys_ddm.dsp_use_channel_1, CANOPUS_IPHI_DIRECTION_DIRECTION__EGRESS, (IPHI_GetOtuTestPatternCheckerStatistics_rsp_t*)&_pm_buf);
    host_frame_pm_prbs[0].accum_prbs_error_count += rsp->accum_prbs_error_count;        
    count = convert_to_AH_HOC_type(host_frame_pm_prbs[0].accum_prbs_error_count);
    sys_msa.internal_write(0x9212, count);    
    MSA::internal_write_uint64(0x9040, rsp->accum_prbs_bit_count, pdBIG_ENDIAN); // 0x9040, 0x9041, 0x9042, 0x9043
    MSA::internal_write_uint64(0x9044, rsp->accum_prbs_error_count, pdBIG_ENDIAN); // 0x9044, 0x9045, 0x9046, 0x9047
#ifdef HAS_DSP_DELAY                        
    utils::rtos::delay(10); // DSP_DELAY
#endif                        

    tmp = dsp_canopus.ReadRegister(host_egress_PRBS_sync_addr[sys_ddm.dsp_use_channel_1], (IPHI_ReadRegister_rsp_t*)&_pm_buf);
    sys_msa.internal_write(0x9214, (tmp->value & 1) ? 3 : 0);
#ifdef HAS_DSP_DELAY                        
    utils::rtos::delay(10); // DSP_DELAY
#endif                        

    rsp = dsp_canopus.GetOtuTestPatternCheckerStatistics(sys_ddm.dsp_use_channel_2, CANOPUS_IPHI_DIRECTION_DIRECTION__EGRESS, (IPHI_GetOtuTestPatternCheckerStatistics_rsp_t*)&_pm_buf);
    host_frame_pm_prbs[1].accum_prbs_error_count += rsp->accum_prbs_error_count;
    count = convert_to_AH_HOC_type(host_frame_pm_prbs[1].accum_prbs_error_count);
    sys_msa.internal_write(0x9213, count);
    MSA::internal_write_uint64(0x9048, rsp->accum_prbs_bit_count, pdBIG_ENDIAN); // 0x9048, 0x9049, 0x904a, 0x904b
    MSA::internal_write_uint64(0x904c, rsp->accum_prbs_error_count, pdBIG_ENDIAN); // 0x904c, 0x904d, 0x904e, 0x904f
#ifdef HAS_DSP_DELAY                        
    utils::rtos::delay(10); // DSP_DELAY
#endif                        

    tmp = dsp_canopus.ReadRegister(host_egress_PRBS_sync_addr[sys_ddm.dsp_use_channel_2], (IPHI_ReadRegister_rsp_t*)&_pm_buf);
    sys_msa.internal_write(0x9215, (tmp->value & 1) ? 3 : 0);
#ifdef HAS_DSP_DELAY                        
    utils::rtos::delay(10); // DSP_DELAY
#endif

}
#endif

bool MSA::is_TX_DISs() {
    app::msa::B010VAL b010Val;
    b010Val.word = internal_read_sub(0xB010, REG_TYPE::MODULE_VR1);
    mcu::gpio::Pin txdis(mcu::gpio::ID::TX_DIS);
    if (txdis.state() == mcu::gpio::State::HIGH || b010Val.bit.softTxDis_RW) {
        return true;
    }
    return false;
}

bool MSA::is_MOD_LOPWRs() {
    app::msa::B010VAL b010Val;
    b010Val.word = internal_read(0xB010);
    mcu::gpio::Pin lowpwr_main(mcu::gpio::ID::LOW_PWR_MAIN);
    if (lowpwr_main.state() == mcu::gpio::State::HIGH || HW_interlock ||
        b010Val.bit.softLpwr_RW) {
        return true;
    }
    return false;
}

// class msa method end

} // namespace msa
} // namespace app