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
#include "app_wdt.h"

#if defined(MCU_MAIN) 
#include "app_ddm.h"
#include "app_debug.h"
#include "app_cdb.h"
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

const uint16_t VENDOR_PRIVATE_MASK[0x80] = //one by one address, 0x9000 to 0x907F, 1:RO 0:RW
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
        0xFFF6, // 900A
        0xFFFF, // 900B
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0x0000, // 900F
        0xFFFF, // 9010
        0xFFFF,
        0xFFFF,
        0xFFFF,
        0xF003, // 0x9014, 0b1111000000000011
        0xFFFF,
        0xFFFF, // 9016
        0x0000, // 9017
        0x0000, // 9018
        0x0000, // 9019
        0x0000, // 901A
        0xFFFF, 
        0xFFFF, // 901C
        0x0000, // 901D
        0x0000,
        0x0000, // 901F
        0x0000, // 9020
        0x0000,
        0x0000,
        0x0000, // 9023
        0x0000, // 9024
        0xFFFE, // 9025
        0xFF00, // 9026
        0xFFFF, // 9027
        0xFFFF, // 9028
        0xFFFF, // 9029
        0xFFFF, // 902A
        0xFFFF, // 902B
        0xFFFF, // 902C
        0x0000, // 902D
        0xF813, // 902E //0b1111 1000 0001 0011
        0x0000, // 902F 
        0x0000, // 9030
        0x0000,
        0x0000,
        0x0000,
        0x0000,
        0x0000,
        0x0000, // 9036
        0xF003, // 9037 //0b1111 0000 0000 0011
        0xFF00, // 9038
        0xFE03, // 9039 //0b1111 1110 0000 0011
        0x0000, // 903A
        0xFC03, // 903B //0b1111 1100 0000 0011
        0xFF00, // 903C
        0xFFE3, // 903D //0b1111 1111 1110 0011
        0xFFFF, // 903E
        0xFF03, // 903F //0b1111 1111 0000 0011
        0x0000, // 9040
        0x0000, // 9041
        0x0000, // 9042
        0xFFF0, // 9043
        0xFF00, // 9044
        0xC003, // 9045 //0b1100 0000 0000 0011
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
    {0x9050, 1, 10},
    {0x9051, 2, 10},
    {0x9098, 1, 11},
    {0x9099, 2, 11},
    {0x909A, 1, 12},
    {0x909B, 2, 12},
    {0x909C, 1, 13},
    {0x909D, 2, 13},
};

//Note:
/*
    1. multi-word consistency design only towards Performance monitor regs which are auto updated periodically, except callback/ ddb/ cdb which is on demod
    2. multi-word consistency design only towards statistics count related regs, except alarms regs whose value are in bit unit
*/

// const MULTI_WORD_REGS USER_NVR_MULTI_WORD_ADDR[] = {

// };
// const MULTI_WORD_REGS VENDOR_NVR_MULTI_WORD_ADDR[] = {

// };
const MULTI_WORD_REGS MODULE_VR1_MULTI_WORD_ADDR[] = {  //0xB000-B07F

};
const MULTI_WORD_REGS NETWORK_VR1_MULTI_WORD_ADDR[] = { //0xB180-B290

};
const MULTI_WORD_REGS NETWORK_VR2_MULTI_WORD_ADDR[] = { // 0xB300 - 0xB5D8
    //uint48
    {0xb5c0, 0xb5c2}, 
    //uint32
    {0xb5c3, 0xb5c4}, {0xb5c5, 0xb5c6}, {0xb5c7, 0xb5c8},
    // uint64
    {0xb5d0,0xb5d3}, {0xb5d4,0xb5d7},
};
const MULTI_WORD_REGS HOST_VR1_MULTI_WORD_ADDR[] = {  //0xB600-B750
    //uint32
    {0xb740, 0xb741}, {0xb742, 0xb743},
};
const MULTI_WORD_REGS NETWORK_PM_VR2_MULTI_WORD_ADDR[] = { //0xB800-BA40
    //uint32
    // {0xb800, 0xb810}, {0xb820, 0xb830}, {0xb840, 0xb850}, {0xb860, 0xb870},
};
const MULTI_WORD_REGS BULK_DATA_VR_MULTI_WORD_ADDR[] = { //0xBC00-BDFF

};
const MULTI_WORD_REGS BULK1_DATA_VR_MULTI_WORD_ADDR[] = { //0xBE00-BFFF

};
const MULTI_WORD_REGS VENDOR_PRIVATE_MULTI_WORD_ADDR[] = { //0x9000 - 0x91ff
    // float
    {0x9050,0x9051},
    // uint64
    {0x9052,0x9055}, {0x9056,0x9059}, 
/*
    // float, use rule instead of lookup table
    {0x905a,0x905b}, {0x905c,0x905d}, {0x905e,0x905f}, {0x9060,0x9061}, {0x9062,0x9063}, {0x9064,0x9065}, {0x9066,0x9067}, {0x9068,0x9069}, {0x906a,0x906b}, {0x906c,0x906d}, 
    // uint64, use rule instead of lookup table
    {0x906e,0x9071}, {0x9072,0x9075}, {0x9076,0x9079}, {0x907a,0x907d}, {0x907e,0x9081}, {0x9082,0x9085}, {0x9086,0x9089}, {0x908a,0x908d}, {0x908e,0x9091}, {0x9092,0x9095},
*/ 
    // float
    {0x9098,0x9099}, {0x909a,0x909b}, {0x909c,0x909d}, 
    // uint64
    {0x909e,0x90a1}, {0x90a2,0x90a5}, 
    
    // {0x90dc,0x90dd}, // ignored, consistency already guaranteed
    
    // 0x9100 - 0x91ff, ignore data consistency in alarm regs
 
};
const MULTI_WORD_REGS EXT_VENDOR_PRIVATE_MULTI_WORD_ADDR[] = { //0x9200 - 0x9400
    //float, ignore debug regs
    {0x9224,0x9225}, {0x9226,0x9227}, {0x9228,0x9229}, 
};
const MULTI_WORD_REGS ODCC_PRIVATE_MULTI_WORD_ADDR[] = {  //0x9400 - 0x95ff
    //uint32
    {0x9441, 0x9442},
/*
    //uint64, use rule instead of lookup table
    {0x94dc, 0x94df}, {0x94E0, 0x94E3}, {0x94E5, 0x94E8}, {0x94E9, 0x94ec}, {0x94ee, 0x94f1}, {0x94f2, 0x94f5}, {0x9501, 0x9504}, {0x9505, 0x9508}, 
    {0x950a, 0x950d}, {0x950e, 0x9511}, {0x9513, 0x9516}, {0x9517, 0x951a}, 
*/
};
const MULTI_WORD_REGS VENDOR_0x9600_MULTI_WORD_ADDR[] = { //0x9600 - 0x96ff 
/*
    //uint64, use rule instead of lookup table
    {0x9630,0x9633}, {0x9634,0x9637}, {0x9638,0x963b}, {0x963c,0x963f}, {0x9640,0x9643}, {0x9644,0x9647}, {0x9648,0x964b}, {0x964c,0x964f}, 
    {0x9650,0x9653}, {0x9654,0x9657}, {0x9658,0x965b}, {0x965c,0x965f}, {0x9660,0x9663}, {0x9664,0x9667}, {0x9668,0x966b}, {0x966c,0x966f}, 
    {0x9670,0x9673}, {0x9674,0x9677}, {0x9678,0x967b}, {0x967c,0x967f}, {0x9680,0x9683}, {0x9684,0x9687}, {0x9688,0x968b}, 
*/

    //uint32
    {0x968c,0x968d}, {0x9699,0x969a},
    
/*
    //uint64, use rule instead of lookup table 
    {0x969b,0x969e}, {0x969f,0x96a2}, {0x96a3,0x96a6}, {0x96a7,0x96aa}, {0x96ab,0x96ae}, {0x96af,0x96b2}, {0x96b3,0x96b6}, {0x96b7,0x96ba}, 
    {0x96bb,0x96be}, {0x96bf,0x96c2}, {0x96c3,0x96c6}, {0x96c7,0x96ca}, {0x96cb,0x96ce}, {0x96cf,0x96d2}, {0x96d3,0x96d6}, {0x96d7,0x96da},
    {0x96db,0x96de}, {0x96df,0x96e2}, {0x96e3,0x96e6}, {0x96e7,0x96ea}, 
*/
};
const MULTI_WORD_REGS VENDOR_0x9700_MULTI_WORD_ADDR[] = { //0x9700 - 0x97ff 
    // ignore data consistency in alarm regs
};
const MULTI_WORD_REGS VENDOR_0x9800_MULTI_WORD_ADDR[] = { //0x9800 - 0x9bff, lookup table took too long time
    // all uint64, use rule instead of lookup table
};
const MULTI_WORD_REGS VENDOR_0x9E00_MULTI_WORD_ADDR[] = { //0x9e00 - 0x9fff
    // all uint64, use rule instead of lookup table
};
const MULTI_WORD_REGS CFG_COMMON_PRIVATE_MULTI_WORD_ADDR[] = { // 0xD000 - 0xD3ff 

};
const MULTI_WORD_REGS CFG_OTHER_PRIVATE_MULTI_WORD_ADDR[] = { // 0xD400 - 0xD7ff 

};
const MULTI_WORD_REGS VENDOR_0xD800_MULTI_WORD_ADDR[] = {  // 0xD800 - 0xD9ff

};

// REG_CALLBACK LIST
// warning: *******addr MUST be incremental arranged for Binary Search*****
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
    {0x9024, cb_9024},
    {0x9025, cb_9025},
    {0x9026, cb_9026},
    {0x902B, cb_902B},
    {0x902C, cb_902C},
    {0x902E, cb_902E},
    {0x9037, cb_9037},
    {0x9039, cb_9039},
    {0x903B, cb_903B},
    {0x903D, cb_903D},
    {0x903E, cb_903E},
    {0x903F, cb_903F},
    {0x9043, cb_9043},
    {0x9045, cb_9045},

    {0x904F, cb_904F},

    {0x90A7, cb_90A7},
    {0x90AC, cb_90AC},
    {0x90B3, cb_90B3},
    {0x90DB, cb_90DB},
    {0x90E6, cb_90E6},
    {0x90E7, cb_90E7},
    {0x90EB, cb_90EB},
    {0x90EF, cb_90EF},
    // {0x9074, cb_9074},
/*0x9200 - 0x9400*/
    {0x9302, cb_9302},
    {0x9303, cb_9303},
    {0x9304, cb_9304},
#if HAS_ODCC
    {0x9400, app::odcc::cb_9400},
    {0x9404, app::odcc::cb_9404},
    {0x9415, app::odcc::cb_9415},
    {0x9426, app::odcc::cb_9426},
    {0x9437, app::odcc::cb_9437},
    {0x9438, app::odcc::cb_9438},
    {0x9439, app::odcc::cb_9439},
    {0x943A, app::odcc::cb_943A},
    {0x943B, app::odcc::cb_943B},
    {0x943C, app::odcc::cb_943C},
    {0x943D, app::odcc::cb_943D},
    {0x943E, app::odcc::cb_943E},
    {0x943F, app::odcc::cb_943F},
    {0x9440, app::odcc::cb_9440},
    {0x9445, app::odcc::cb_9445},    
    {0x9447, app::odcc::cb_9447},
    {0x9448, app::odcc::cb_9448},
    {0x9449, app::odcc::cb_9449},
    {0x944A, app::odcc::cb_944A},
    {0x944B, app::odcc::cb_944B},
    {0x944C, app::odcc::cb_944C},
    {0x944D, app::odcc::cb_944D},
    {0x944E, app::odcc::cb_944E},
    {0x944F, app::odcc::cb_944F},
    {0x9450, app::odcc::cb_9450},
    {0x9451, app::odcc::cb_9451},
    {0x9452, app::odcc::cb_9452},
    {0x9453, app::odcc::cb_9453},
    {0x9454, app::odcc::cb_9454},
    {0x9455, app::odcc::cb_9455},
    {0x9456, app::odcc::cb_9456},
    {0x9457, app::odcc::cb_9457},
    {0x9458, app::odcc::cb_9458},
    {0x945A, app::odcc::cb_945A},
    {0x945B, app::odcc::cb_945B},
    {0x945C, app::odcc::cb_945C},
    {0x945D, app::odcc::cb_945D},
    {0x945E, app::odcc::cb_945E},
    {0x945F, app::odcc::cb_945F},
    {0x9460, app::odcc::cb_9460},
    {0x9461, app::odcc::cb_9461},
    {0x9462, app::odcc::cb_9462},
    {0x9463, app::odcc::cb_9463},
    {0x9464, app::odcc::cb_9464},
#endif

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
    {0x9612, cb_9612},
    {0x9613, cb_9613},
    {0x9614, cb_9614},
    {0x9615, cb_9615},

/*0x9700 - 0x9800 */

/*0x9800 - 0x9C00 */

/*0xB000 - 0xB100*/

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
    {0xB013, cb_B013},
    // {0xB014, cb_B014},
// #if((HAS_UPLOAD == 1) && !defined(DEBUG)) // debug version has no upload for limited flash size
#if (HAS_UPLOAD == 1)
    {0xB04A, cb_B04A},
    {0xB04B, cb_B04B},
#endif
    {0xB04C, cb_B04C},
    {0xB04D, cb_B04D},
/*0xB400 - 0xB500*/
    {0xB400, cb_B400},
    {0xB410, cb_B410},
    {0xB420, cb_B420},
    {0xB430, cb_B430},
    {0xB440, cb_B440},
/*0xD000 - 0xD400  */
/*0xD400 - 0xD800  */

    {0xD44B, cb_D44B},
    {0xD52D, cb_D52D},
    {0xD52F, cb_D52F},
    {0xD531, cb_D531},
/*0xD800 - 0xDA00  */
    {0xD800, cb_D800},
    {0xD801, cb_D801},
    {0xD802, cb_D802}, 
    {0xD803, cb_D803}, // test
    {0xD813, cb_D813}, 
    {0xD814, cb_D814},
    {0xD816, cb_D816},
    {0xD822, cb_D822},
};

/****** Register Initializing******/
void reinit_all_dspAPI_regs() {
    MSA::internal_write_uint32(0x900c, 0, pdBIG_ENDIAN);
    MSA::internal_write(0x9010, 0x4);
    MSA::internal_write(0x9011, 0x7);
    MSA::internal_write(0x901b, 0x0); // default 0
    MSA::internal_write(0x901c, 0x0); // default 0
    MSA::internal_write(0x9026, 0x0); // default 0
    MSA::internal_write(0x902c, 0x0); // default 0
    MSA::internal_write(0x902D, 0x0); // default 0
    MSA::internal_write(0x902E, 0x0); 
    MSA::internal_write(0x9037, 0x0); // default 0
    MSA::internal_write(0x9039, 0x0); // default 0
    MSA::internal_write(0x903B, 0x0); // default 0
    MSA::internal_write(0x9043, 0x0); // default 0
    MSA::internal_write(0x9601, 0x7);
    MSA::internal_write(0x9602, 0x1);
    MSA::internal_write(0x9603, 0x0);
    MSA::internal_write(0x9604, 0x0);
    MSA::internal_write(0x9607, 0x0);
    MSA::internal_write(0x9608, 0x0);
}
/*0x9000 - 0x9400 Initialize*/
// void init_9000() {
//     MSA::internal_write(0x9000, sys_msa.anyNvrPasswordIsVerified() << 0);
// }

uint32_t get_mask(uint8_t bit_end, uint8_t bit_start) { // bit_end <= 31, bit_start >= 0, return 0b0011...100(bit_end:bit_start = 0b11...1)
    return ((0xffffffff >> (31 - bit_end)) & ~(0xffffffff >> (31 - bit_start + 1)));
}

// related to ddm-config, loadRegisterFromConfig()
void init_9001() {
    uint16_t ret = sys_ddm.ddm_common_inram.dsp_type;  // 0: Canopus 1: Deneb
    MSA::internal_write(0x9001, ret);
}
// loadRegisterFromConfig()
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
// loadRegisterFromConfig()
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
    #if HAS_ODCC
    app::odcc::init_9460_9461();
    #endif
}
// loadRegisterFromConfig()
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
// loadRegisterFromConfig()
void init_9005() {
    #if 0
    uint16_t val = (uint16_t)((sys_ddm.ddm_other_inram.bcd_mode / 10) & 0xffff);  //BCD MODE /10
    #endif
    sys_ddm.ddm_other_inram.bcd_mode = sys_ddm.normalize_bcd(sys_ddm.ddm_other_inram.bcd_mode);
    MSA::internal_write(0x9005, sys_ddm.ddm_other_inram.bcd_mode/10);
}
// loadRegisterFromConfig()
void init_9006() {
    uint16_t val = 0;
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{  
        val = sys_ddm.ddm_other_inram.line_fec & 0x00ff;
    } else /*DENEB DSP*/{ 
        val = sys_ddm.ddm_other_inram.line_fec << 8 & 0xff00;
    }
    MSA::internal_write(0x9006, val);
}
// loadRegisterFromConfig()
void init_900B() {
    uint16_t val = 0;
    val |= ((sys_ddm.ddm_common_inram.dsp_mode & 0xff) << 0);
    val |= ((sys_ddm.ddm_other_inram.lrx_osr & 0x3) << 8);
    val |= ((sys_ddm.ddm_other_inram.ltx_osr & 0x3) << 10);
    val |= ((sys_ddm.ddm_other_inram.host_modulation & 0xf) << 12);
    MSA::internal_write(0x900B, val);

    #if HAS_ODCC
    app::odcc::init_945F();
    app::odcc::init_9462();
    #endif
}

// via dsp-api, dsp_bring_up()
void init_900C_900D() {
    if (ec::dsp::dsp_state() < 5) { //DSP FW LOAD
        return;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{      
        canopus::IPHI_ReadFirmwareInformation_rsp_t *rsp,buff;
        rsp = dsp_canopus.ReadFirmwareInformation(&buff);
        if(rsp != NULL) {
            MSA::internal_write_uint32(0x900c, rsp->dFirmwareVersion, pdBIG_ENDIAN); // 0x900c, 0x900d  
        } 
#ifdef DEBUG
        utils::debug::printf("dsp=%x \n", rsp->dFirmwareVersion);
#endif
    } else /*DENEB DSP*/{         
    }
#if HAS_ODCC
    MSA::internal_write(0x9522, MSA::internal_read(0x900C));
#endif
}
// loadRegisterFromConfig()
void init_9012() {
    uint16_t val = 0;
    #if REDEFINE_9012

    uint8_t egress_polarity = sys_ddm.ddm_other_inram.host_engress_lane_polarity ^ sys_ddm.host_egress_lane_polarity_default;
    uint8_t ingress_polarity = sys_ddm.ddm_other_inram.host_ingress_lane_polarity ^ sys_ddm.host_ingress_lane_polarity_default;
    
    for(uint8_t i=0; i<8; i++) {
        val |= ((egress_polarity>>i)&0b1) << sys_ddm.host_egress_dsp2con[i];        //dsp line i 
        val |= ((ingress_polarity>>i)&0b1) << (sys_ddm.host_ingress_dsp2con[i]+8);
    }
    #else
    val = (sys_ddm.ddm_other_inram.host_ingress_lane_polarity & 0xff) << 8 | (sys_ddm.ddm_other_inram.host_engress_lane_polarity & 0xff);
    #endif
    MSA::internal_write(0x9012, val);
}
//regs_init()
void init_9013() {
    sys_msa.the9013ValOld = 0;
    MSA::internal_write(0x9013, sys_msa.the9013ValOld);
}
//regs_init()
#if 0
void init_9014() {
    sys_msa.the9014ValOld = 2;
    MSA::internal_write(0x9014, sys_msa.the9014ValOld);
}
#endif
// loadRegisterFromConfig()
void init_9015() {
    sys_msa.the9015ValOld = (7<<12)|(7<<9)|(7<<6)|(7<<3)|(7<<0);
    if(sys_ddm.is_Canopus_400G_Mode()) {
        for(uint8_t framer = 0; framer<4; framer++) {
            uint16_t mode_mask = 0b111 << (framer*3);
            if(   CANOPUS_IPHI_SIGNAL_TYPE_ST_100GEBA == sys_ddm.ddm_other_inram.signal_type[framer]
                ||CANOPUS_IPHI_SIGNAL_TYPE_ST_100GEBJSR == sys_ddm.ddm_other_inram.signal_type[framer]
                ||CANOPUS_IPHI_SIGNAL_TYPE_ST_100GEBJLR == sys_ddm.ddm_other_inram.signal_type[framer]) {
                    sys_msa.the9015ValOld = (sys_msa.the9015ValOld & (~mode_mask)) | (3 << (framer*3) & mode_mask);
                }
        }
    }
    MSA::internal_write(0x9015, sys_msa.the9015ValOld);
}
// via dsp-api, dsp_bring_up()
void init_9015_via_dsp() {
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
        canopus::IPHI_GetPcsMode_rsp_t* rsp;
        canopus::IPHI_GetPcsMode_rsp_t buf;
        for(uint8_t framer=0; framer<5; framer++) {
            uint16_t mode_mask = 0b111 << (framer*3);
            rsp = dsp_canopus.GetPcsMode(framer, &buf);
            if(rsp != NULL) {
                sys_msa.the9015ValOld = (sys_msa.the9015ValOld & (~mode_mask)) | (rsp->mode << (framer*3) & mode_mask);
                sys_ddm.flexe_en[framer] = CANOPUS_IPHI_PCS_MODE_PCS_MODE__FLEXE == rsp->mode? 1: 0;  
            }
        }
    } else /*DENEB DSP*/{ 
    }
    MSA::internal_write(0x9015, sys_msa.the9015ValOld);
}
//regs_init()
void init_9016() {
    sys_msa.the9016ValOld = 0;
    MSA::internal_write(0x9016, sys_msa.the9016ValOld);
}
// loadRegisterFromConfig()
void init_9017_901A() { //unit: ps/nm, init regs 9017_901A according to the bcd_mode
    #if 0
    int32_t min_cd_set = sys_msa.internal_read_uint32(0x9017, pdBIG_ENDIAN);
    if(min_cd_set >=0 || abs(min_cd_set) > sys_ddm.ddm_other_inram.bcd_mode) {
        sys_ddm.min_cd = (-1)*sys_ddm.ddm_other_inram.bcd_mode;
    } else {
        sys_ddm.min_cd = min_cd_set;
    }
    
    int32_t max_cd_set = sys_msa.internal_read_uint32(0x9019, pdBIG_ENDIAN);
    if(max_cd_set <=0 || max_cd_set > sys_ddm.ddm_other_inram.bcd_mode) {
        sys_ddm.max_cd = sys_ddm.ddm_other_inram.bcd_mode;
    } else {
        sys_ddm.max_cd = max_cd_set;
    }
    #endif
    sys_ddm.min_cd = (-1)*sys_ddm.ddm_other_inram.bcd_mode;
    sys_ddm.max_cd = sys_ddm.ddm_other_inram.bcd_mode;
    sys_msa.internal_write_uint32(0x9017, sys_ddm.min_cd, pdBIG_ENDIAN);
    sys_msa.internal_write_uint32(0x9019, sys_ddm.max_cd, pdBIG_ENDIAN);

}
// via dsp-api, dsp_bring_up()
void init_9017_901A_via_dsp() { //unit: ps/nm, re-init regs 9017_901A via dsp-api
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{  
        canopus::IPHI_GetLineIngressFleCdRange_rsp_t *rsp,_buff;
        rsp = dsp_canopus.GetLineIngressFleCdRange(&_buff);
        if (rsp != NULL) {
            sys_ddm.min_cd = rsp->min_cd;
            sys_ddm.max_cd = rsp->max_cd;
            MSA::internal_write_uint32(0x9017, sys_ddm.min_cd, pdBIG_ENDIAN); // 0x9017, 0x9018
            MSA::internal_write_uint32(0x9019, sys_ddm.max_cd, pdBIG_ENDIAN); // 0x9019, 0x901a
        }
    } else /*DENEB DSP*/{ 
        // deneb::IPHI_GetLineIngressFleCdRange_rsp_t *rsp,_buff;
        // rsp = dsp_deneb.GetLineIngressFleCdRange();
        // if (rsp != NULL) {
        //     sys_ddm.min_cd = rsp->min_cd;
        //     sys_ddm.max_cd = rsp->max_cd;
        //     MSA::internal_write_uint32(0x9017, sys_ddm.min_cd, pdBIG_ENDIAN); // 0x9017, 0x9018
        //     MSA::internal_write_uint32(0x9019, sys_ddm.max_cd, pdBIG_ENDIAN); // 0x9019, 0x901a
        // }
    }
}
// loadRegisterFromConfig()
void init_9024() {
    if(1 == sys_ddm.ddm_other_inram.ltx_osr /*HighSr*/&&
        (   ec::dsp::dsp_mode::CANOPUS_MODE_200G_QPSK == sys_ddm.ddm_common_inram.dsp_mode
        ||  ec::dsp::dsp_mode::CANOPUS_MODE_200G_16QAM_PS == sys_ddm.ddm_common_inram.dsp_mode
        ||  ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_SDFEC == sys_ddm.ddm_common_inram.dsp_mode) ) { //Only support at 200G QPSK/200G 16QAMps/400G_16QAM_SDFEC
        uint16_t val = sys_ddm.ddm_other_inram.roll_off_factor << 8 | sys_ddm.ddm_other_inram.pulse_shaping_filter;
        MSA::internal_write(0x9024, val);
    } else /*LowSr*/{
        MSA::internal_write(0x9024, 0);
    }
}
//updated after upgrade/power-on 
void init_9027_902A() {
    uint32_t ver_dsp_a = s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_A);
    uint32_t ver_dsp_b = s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_B);
    MSA::internal_write_uint32(0x9027, ver_dsp_a, pdBIG_ENDIAN);
    MSA::internal_write_uint32(0x9029, ver_dsp_b, pdBIG_ENDIAN);
}

#if 0
void init_902B() {
    int32_t ver_dsp_a = s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_A);
    int32_t ver_dsp_b = s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_B);
    uint16_t new_dsp_fw_id;
    if(ver_dsp_a >= ver_dsp_b) {
        new_dsp_fw_id = bd::flash::S25FL064::DSP_IMAGE_ID_A;
    } else {
        new_dsp_fw_id = bd::flash::S25FL064::DSP_IMAGE_ID_B;
    }
    MSA::internal_write(0x902B, new_dsp_fw_id);
}
#endif
//updated after power-on 
void init_902B() {
    uint16_t active_fw_image_id = (uint16_t)mcu_flash.image_running_at();
    uint16_t inactive_fw_image_id = active_fw_image_id ==0? 1: 0;
    uint16_t new_dsp_fw_id;
    // if(0xffffffff == s25fl064.get_dsp_fw_image_ver(active_fw_image_id) && 0xffffffff != s25fl064.get_dsp_fw_image_ver(inactive_fw_image_id)) {
    if(!s25fl064.dsp_fw_is_valid(active_fw_image_id) && s25fl064.dsp_fw_is_valid(inactive_fw_image_id)) {   
        new_dsp_fw_id = inactive_fw_image_id;
    } else {
        new_dsp_fw_id = active_fw_image_id;
    }
    MSA::internal_write(0x902B, new_dsp_fw_id);
}

// loadRegisterFromConfig()
void init_960B_960F(void) {
    uint8_t conn_lane = sys_msa.internal_read(0x9610) &0b111; //conector lane
    uint8_t dsp_lane = sys_ddm.host_ingress_con2dsp[conn_lane];
    sys_msa.internal_write(0x960B, sys_ddm.host_ingress_filter_coefficients[dsp_lane][0]);
    sys_msa.internal_write(0x960C, sys_ddm.host_ingress_filter_coefficients[dsp_lane][1]);
    sys_msa.internal_write(0x960D, sys_ddm.host_ingress_filter_coefficients[dsp_lane][2]);
    sys_msa.internal_write(0x960E, sys_ddm.low_eye);
    sys_msa.internal_write(0x960F, sys_ddm.high_eye);
}
/*0xBxxx Initialize*/

// void restore_from_b410(int16_t val) {
//     sys_ddm.txPowerTarget = (float)((int16_t)val / 100.0f);
//     MSA::internal_write(0xb410, (int16_t)val);
// }

/*0xDxxx Initialize*/
//regs_init()
void init_D814() {
    sys_ddm.avs_cycle = 0.5f;    //unit:s
    sys_ddm.avs_boost_pesis_time = ((uint16_t)(1000*sys_ddm.avs_cycle) + 1000)/1000; //unit:s

    MSA::internal_write(0xD814, (uint16_t)(10*sys_ddm.avs_cycle) | sys_ddm.avs_boost_pesis_time << 8);    
}

//regs_init(), after upgrade
void init_D817() {
    bool imgA_is_encrypt = s25fl064.dsp_fw_is_encrypt(bd::flash::S25FL064::DSP_IMAGE_ID_A);
    bool imgB_is_encrypt = s25fl064.dsp_fw_is_encrypt(bd::flash::S25FL064::DSP_IMAGE_ID_B);

    MSA::internal_write(0xD817, imgA_is_encrypt | imgB_is_encrypt << 8);    
}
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
    
    uint16_t htx_mapping_val[4] = {0};
    uint16_t hrx_mapping_val[4] = {0};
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
    memcpy(sys_ddm.ddm_other_inram.htx_mapping, htx_mapping_val, sizeof(htx_mapping_val));

    MSA::internal_write(0x9002, val);
    return true;    
}

bool cb_9003(uint16_t val, uint16_t oldVal) {
    if(!task_fsm.is_LowPwr()){
        app::msa::MSA::write_command_error(0x9003, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9003, oldVal);
        return false;
    }
    //ZR mode is fixed
    if(sys_ddm.is_ZR_Mode()) {
        sys_msa.internal_write(0x9003, oldVal);
        return false;
    }
    //Other-Mode    
    uint16_t signal_type_val[4] = {0};
    for (int i =0;i<4;i++ ){
        signal_type_val[i] = 0xf & (val >> (i*4));
        if(7 == signal_type_val[i]) { // 7 is unsupported
            signal_type_val[i] =  0xf & (oldVal >> (i*4));
        }
    }
    //check data valid
    if(!sys_ddm.cfg_val_arr_is_valid((uint8_t*)signal_type_val, 0, 7, IS_INT16, 4)) { 
        return false;
    }
    // if(sys_ddm.dsp_is_below_S03() && !sys_ddm.is_ZR_Mode() && val== 0x6666) { //S01/S02 do not support 400GE-ITU map
    //     return false;
    // }
    if((1 == sys_ddm.ddm_common_inram.dis_400ge) && !sys_ddm.is_ZR_Mode() && (0x6666 == val)) { //disable 400ge in ITU map
        return false;
    }
    memcpy(sys_ddm.ddm_other_inram.signal_type, signal_type_val, sizeof(signal_type_val));
    uint16_t val_9003=0, val_9004=0;
    for (int i =0; i<4; i++) {
        if (0 == sys_ddm.ddm_other_inram.signal_type[i]) {
            sys_ddm.ddm_other_inram.line_mapping[i] = 0;
        } else if(1 == sys_ddm.ddm_other_inram.signal_type[i]) {
            sys_ddm.ddm_other_inram.line_mapping[i] = 6;
        } else if(2 == sys_ddm.ddm_other_inram.signal_type[i]) {
            sys_ddm.ddm_other_inram.line_mapping[i] = 4;
        } else if(3 == sys_ddm.ddm_other_inram.signal_type[i]) {
            sys_ddm.ddm_other_inram.line_mapping[i] = 7;
        } else if(4 == sys_ddm.ddm_other_inram.signal_type[i]) {
            sys_ddm.ddm_other_inram.line_mapping[i] = 7;
        } else if(5 == sys_ddm.ddm_other_inram.signal_type[i]) {
            sys_ddm.ddm_other_inram.line_mapping[i] = 7;
        } else if(6 == sys_ddm.ddm_other_inram.signal_type[i]) {
            sys_ddm.ddm_other_inram.line_mapping[i] = 6;
        }
        val_9003 |= (sys_ddm.ddm_other_inram.signal_type[i] << (4*i));
        val_9004 |= (sys_ddm.ddm_other_inram.line_mapping[i] << (4*i));
    }
    // API available flag
    sys_ddm.set_host_lane_use_flag();
    sys_ddm.get_PM_Framer_flag(); 

    MSA::internal_write(0x9003, val_9003);
    MSA::internal_write(0x9004, val_9004);
    #if HAS_ODCC
    app::odcc::init_9460_9461();
    #endif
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
    #if 0
    if(sys_ddm.bcd_is_valid(val*10)) {
        sys_ddm.ddm_other_inram.bcd_mode = (val*10); //unit: ps/nm
    }
    app::msa::init_9017_901A(); // re-init cd-range regs
    sys_msa.internal_write(0x9005, sys_ddm.ddm_other_inram.bcd_mode/10);  //unit: 10ps/nm
    #endif
    sys_ddm.ddm_other_inram.bcd_mode = sys_ddm.normalize_bcd((uint32_t)val*10);
    MSA::internal_write(0x9005, sys_ddm.ddm_other_inram.bcd_mode/10);
    app::msa::init_9017_901A(); // re-init cd-range regs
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
    // if (!sys_msa.anyNvrPasswordIsVerified()) {
    //     return false;
    // }
    //Bit 0: RW, SerDes PIN-25 source select: 0:RXLOS, 1:RXLOS || RXLOF
    #ifdef DEBUG_RTOS
    if((val >> 1) & 1) { ////Bit 1, reserved for debug
        app::debug::DDB::print_RtosTask_status();
    }
    #endif
    if((val >> 2) & 1) { //Bit 2: RW/SC, export recent 100 event log
        uint16_t remain_count = 0;
        uint16_t count = logger.export_log(  (uint8_t *)(&sys_cdb._regs[3]), 2*(1024-3), 0, 100, &remain_count); //0xac03 ~
        sys_cdb._regs[2] = remain_count;   //0xac02
        sys_cdb._regs[1] = count *10 + 1; //0xac01
    }
    //Bit 3: RW, Switch of resetImcSlave()
    if(((val >> 4) & 1) && sys_msa.vendorNvrPasswordVerified) { //Bit 4: RW/SC, calibrate Vga base
        uint16_t demod_tar_child = sys_msa.internal_read(0xd81c);
        uint16_t demod_tar_offset_child = sys_msa.internal_read(0xd81d);
        uint16_t demod_tar_parent = sys_msa.internal_read(0xd81f);
        uint16_t demod_tar_offset_parent = sys_msa.internal_read(0xd820);
        imc_abc.calib_vga(demod_tar_child, demod_tar_offset_child, 0, 0.05, 5, true, true);
        imc_abc.calib_vga(demod_tar_parent, demod_tar_offset_parent, 1, 0.05, 30, true, true);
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
        dsp_mode_max = sys_ddm.support_300G_16qmaps()? ec::dsp::dsp_mode::CANOPUS_MODE_300G_16QAMps: ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR_4x100GE;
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
    
    #if HAS_ODCC
    app::odcc::init_945F();
    app::odcc::init_9462();
    #endif
    
    return true;
}
#if 0
bool set_4frames_loopback_func(uint16_t addr, uint16_t val, uint16_t oldVal) {
    if (!ec::dsp::dsp_is_ready()) {
        app::msa::MSA::write_command_error(addr, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(addr, oldVal);
        return false;
    }
    uint8_t lpbk_mode = val & 0xff;
    // uint8_t lpbk_mode_old = oldVal & 0xff;
    uint8_t lpbk_enable_flag = (val >> 8) & 0x1f; //bit 12-8
    uint16_t val_final = lpbk_mode;
    ec::dsp::canopus::IPHI_GetLoopbackMode_rsp_t *rsp;
    ec::dsp::canopus::IPHI_GetLoopbackMode_rsp_t rsp_buf;
    uint8_t old_loop_status[5] = {0};
    uint8_t new_loop_status[5] = {0};
    
    if(   (addr ==0x9010 && (lpbk_mode >4 || lpbk_mode==3))
        ||(addr ==0x9011 && (lpbk_mode <6 || lpbk_mode >8)) ){
        app::msa::MSA::write_command_error(addr, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_OUT_OF_RANGE, true);
        sys_msa.internal_write(addr, oldVal);
        return false;
    }
    /* Read setting */
    if((val>>15) &0b1) { 
        for (uint8_t frame = 0; frame < 5; frame++) {
            rsp = dsp_canopus.GetLoopbackMode(lpbk_mode, frame, &rsp_buf);
            if(rsp) {
                val_final |= ((rsp->enable) << (8+frame));
            }
        }
        sys_msa.internal_write(addr, val_final);
        return true;
    }
    /* write setting */
    //read old setting
    for (uint8_t frame = 0; frame < 5; frame++) {
        rsp = dsp_canopus.GetLoopbackMode(lpbk_mode, frame, &rsp_buf);
        if(rsp) {
            old_loop_status[frame] = rsp->enable;
        }
    }
    //framer available in api:SetLoopbackMode 
    uint8_t framer_avail[5] = {0}; 
    for(uint8_t i = 0; i<4; i ++) {
        if(sys_ddm.ddm_other_inram.signal_type[i]== 6) { //IPHI_SIGNAL_TYPE_ST_400GE
            memset(framer_avail,0,sizeof(framer_avail));
            framer_avail[4] = 1;
            break;
        } else {
            framer_avail[i] = sys_ddm.ddm_other_inram.signal_type[i]== 0? 0: 1;
        }
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
        #if 0
        //1. disable all the old loopback first if the position is changed
        if (lpbk_mode != lpbk_mode_old) { 
            for (uint8_t frame = 0; frame < 5; frame++) {
                if(framer_avail[frame]) {
                    dsp_canopus.SetLoopbackMode(lpbk_mode_old, frame, 0);
                    utils::rtos::delay(DSP_DELAY_MS);
                }
            }
        }
        #endif
        //2.SetLoopbackMode, execute api only if setting is changed
        uint8_t line_lpbk_dis_flag = 0;
        for (uint8_t frame = 0; frame < 5; frame++) {
            new_loop_status[frame] = (lpbk_enable_flag >> frame & 1) ? 1 : 0;
            if(framer_avail[frame] && new_loop_status[frame]!=old_loop_status[frame]) {
                dsp_canopus.SetLoopbackMode(lpbk_mode, frame, new_loop_status[frame]);
                utils::rtos::delay(DSP_DELAY_MS);
                // last_lpbk_enable_flag = (lpbk_enable_flag >> frame & 1) ? 1 : 0;
                if( (0 == ((lpbk_enable_flag >> frame) & 1)) &&
                    ((CANOPUS_IPHI_LPBK_MODE_LPBK_LINE_CORE == lpbk_mode) ||
                    (CANOPUS_IPHI_LPBK_MODE_LPBK_LINE_FAR == lpbk_mode) ||
                    (CANOPUS_IPHI_LPBK_MODE_LPBK_LINE_VERY_FAR == lpbk_mode))){
                    line_lpbk_dis_flag = 1;
                }
            }
        }

        for (uint8_t frame = 0; frame < 5; frame++) {
            rsp = dsp_canopus.GetLoopbackMode(lpbk_mode, frame, &rsp_buf);
            if(rsp) {
                val_final |= ((rsp->enable) << (8+frame));
            }
        }
        // workround in g1-cfp2
        #if 0
        //3.reload the amplitude for it perhaps be changed when loopback is disabled, it is a DSP bug.
        if(1 == sys_ddm.ddm_other_inram.ltx_osr) /*HighSr*/{
            if (lpbk_enable_flag != 0xf) {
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
        } else /*LowSr*/{
        }
        #endif
        //workround in qdd
        // when line loopback is disabled, ResetTransceiver(PATH_BOTH)
        if  (line_lpbk_dis_flag) {
            dsp_canopus.ResetTransceiver(CANOPUS_IPHI_PATH_BOTH);              
        }


    } else /*DENEB DSP*/{ 
    }
    sys_msa.internal_write(addr, val_final);
    return true;
}
#endif
bool set_4frames_loopback_func(uint16_t addr, uint16_t val, uint16_t oldVal) {
    if (!ec::dsp::dsp_is_ready()) {
        app::msa::MSA::write_command_error(addr, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(addr, oldVal);
        return false;
    }
    uint8_t lpbk_mode = val & 0xf;
    uint8_t framer = (val >>4) &0b111;
    uint8_t enable = (val >>7) &0b1;
    uint8_t action = (val >>8) &0b11;
    uint16_t loop_status = 0;
    ec::dsp::canopus::IPHI_GetLoopbackMode_rsp_t *rsp;
    ec::dsp::canopus::IPHI_GetLoopbackMode_rsp_t rsp_buf;
    uint16_t val_final = 0;
    uint8_t err_flag = 0;
    if(action == 0) { /* Action: idle */ 
        sys_msa.internal_write(addr, val & ~(1<<15)); // clear err flag
        return true;
    }
    if(   (addr ==0x9010 && (lpbk_mode >4 || lpbk_mode==3))
        ||(addr ==0x9011 && (lpbk_mode <6 || lpbk_mode >8)
        || action > 2 || framer > 4) ){
        app::msa::MSA::write_command_error(addr, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_OUT_OF_RANGE, true);
        // uint16_t mask = app::msa::get_mask(9,8) & 0xffff;
        // sys_msa.internal_write(addr, (oldVal & (~mask)) | (1<<15));  // clear action
        sys_msa.internal_write(addr, (1<<15));
        return false;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
        
        if(2 == action)  /* Action: Get Config of all Framer */ {
            for (uint8_t frame = 0; frame < 5; frame++) {
                rsp = dsp_canopus.GetLoopbackMode(lpbk_mode, frame, &rsp_buf);
                if(rsp) {
                    loop_status |= ((rsp->enable) << frame);
                }
            }
            val_final = (loop_status<<10)|lpbk_mode;
            // sys_msa.internal_write(addr, val_final);
            // return true;
        }else if (1 == action)  /* Action: Set Config */ {
            #if 0
            //framer available in api:SetLoopbackMode 
            uint8_t framer_avail[5] = {0}; 
            for(uint8_t i = 0; i<4; i ++) {
                if(sys_ddm.ddm_other_inram.signal_type[i]== 6) { //IPHI_SIGNAL_TYPE_ST_400GE
                    memset(framer_avail,0,sizeof(framer_avail));
                    framer_avail[4] = 1;
                    break;
                } else {
                    framer_avail[i] = sys_ddm.ddm_other_inram.signal_type[i]== 0? 0: 1;
                }
            }
            #endif
            uint8_t line_lpbk_dis_flag = 0;
            if(dsp_canopus.SetLoopbackMode(lpbk_mode, framer, enable)) {
                if( (0 == enable) &&
                    ((CANOPUS_IPHI_LPBK_MODE_LPBK_LINE_CORE == lpbk_mode) ||
                    (CANOPUS_IPHI_LPBK_MODE_LPBK_LINE_FAR == lpbk_mode) ||
                    (CANOPUS_IPHI_LPBK_MODE_LPBK_LINE_VERY_FAR == lpbk_mode))){
                    line_lpbk_dis_flag = 1;
                }
                //workround from qdd
                if  (line_lpbk_dis_flag) {
                    dsp_canopus.ResetTransceiver(CANOPUS_IPHI_PATH_BOTH);              
                }
            } else {
                // val_final = (1 << 15) | (oldVal << 10) | (enable << 7) | (framer << 4) | lpbk_mode; // clear action
                // sys_msa.internal_write(addr, val_final);
                sys_msa.internal_write(addr, (1<<15));
                return false;
            }

            //refresh status    
            for (uint8_t frame = 0; frame < 5; frame++) {
                rsp = dsp_canopus.GetLoopbackMode(lpbk_mode, frame, &rsp_buf);
                if(rsp) {
                    loop_status |= ((rsp->enable) << frame);
                }
            }
            val_final = (loop_status << 10) | (enable << 7) | (framer << 4) | lpbk_mode; // clear action

        }
    
    } else /*DENEB DSP*/{ 
    }
    sys_msa.internal_write(addr, val_final);
    return true;
}

bool cb_9010(uint16_t val, uint16_t oldVal) { //host loopback 
    return set_4frames_loopback_func(0x9010, val, oldVal);
}

bool cb_9011(uint16_t val, uint16_t oldVal) {//Line loopback 
    return set_4frames_loopback_func(0x9011, val, oldVal);
}

bool cb_9012(uint16_t val, uint16_t oldVal) {
    if(task_fsm.is_LowPwr()){   //BringUp_DSP(LowPwr)
        #if REDEFINE_9012
        uint8_t egress_polarity = 0;
        uint8_t ingress_polarity = 0;
    
        for(uint8_t i=0; i<8; i++) {
            egress_polarity |= ((val>>i)&0b1) << sys_ddm.host_egress_con2dsp[i];    //connector line i 
            ingress_polarity |= ((val>>(i+8))&0b1) << sys_ddm.host_ingress_con2dsp[i];
        }
        sys_ddm.ddm_other_inram.host_engress_lane_polarity = egress_polarity ^ sys_ddm.host_egress_lane_polarity_default;
        sys_ddm.ddm_other_inram.host_ingress_lane_polarity = ingress_polarity ^ sys_ddm.host_ingress_lane_polarity_default;   
        #else
        sys_ddm.ddm_other_inram.host_engress_lane_polarity = ((val >> 0) & 0xff);
        sys_ddm.ddm_other_inram.host_ingress_lane_polarity = ((val >> 8) & 0xff);
        #endif
        sys_msa.internal_write(0x9012, val);
        return true;
    }
    //On_Demand(Ready)
    if(!ec::dsp::dsp_is_ready()){
        app::msa::MSA::write_command_error(0x9012, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9012, oldVal);
        return false;
    }
    #if REDEFINE_9012
    uint8_t egress_polarity = 0;
    uint8_t ingress_polarity = 0;

    for(uint8_t i=0; i<8; i++) {
        egress_polarity |= ((val>>i)&0b1) << sys_ddm.host_egress_con2dsp[i];        //connector line i 
        ingress_polarity |= ((val>>(i+8))&0b1) << sys_ddm.host_ingress_con2dsp[i];
    }
    sys_ddm.ddm_other_inram.host_engress_lane_polarity = egress_polarity ^ sys_ddm.host_egress_lane_polarity_default;
    sys_ddm.ddm_other_inram.host_ingress_lane_polarity = ingress_polarity ^ sys_ddm.host_ingress_lane_polarity_default;   
    #else
    sys_ddm.ddm_other_inram.host_engress_lane_polarity = ((val >> 0) & 0xff);
    sys_ddm.ddm_other_inram.host_ingress_lane_polarity = ((val >> 8) & 0xff);
    #endif
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        if(((val >> 0) & 0xff) != ((oldVal >> 0) & 0xff)) {
            dsp_canopus.SetHostEgressLanePolarity(sys_ddm.ddm_other_inram.host_engress_lane_polarity);
        }
        if(((val >> 8) & 0xff) != ((oldVal >> 8) & 0xff)) {
            dsp_canopus.SetHostIngressLanePolarity(sys_ddm.ddm_other_inram.host_ingress_lane_polarity);
        }
    } else /*DENEB DSP*/{ 
    }
    
    MSA::internal_write(0x9012, val);
    return true;
}

bool cb_9013_func(uint16_t val, uint16_t oldVal) {
    if(sys_ddm.is_ZR_Mode()){  //Not support 400ZR Mode
        return false;
    }
    uint8_t channel_sync[4] = {0}; //0:D 1:C 2:B 3:A [CHD,CHC,CHB,CHA].
    uint16_t val_final = 0;
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        for(int i =0; i<4; i++) {
            uint8_t sync_set = (val >> (12 - 4*i)) & 0xf;
            if(sync_set < 3) {
               channel_sync[i] =  sync_set;
            } else  /*out of range*/{
               channel_sync[i] =  (oldVal >> (12 - 4*i)) & 0xf;
            }
            val_final |= (channel_sync[i] << (12 - 4*i));
        }
        dsp_canopus.SetFlexoGroupConfig(channel_sync);
    } else /*DENEB DSP*/{ 
    }
    sys_msa.the9013ValOld = val_final;
    MSA::internal_write(0x9013, val_final);
    return true;
}

bool cb_9013(uint16_t val, uint16_t oldVal) {
    if(task_fsm.is_LowPwr()){   //BringUp_DSP(LowPwr)
        sys_msa.the9013ValOld = val;
        sys_msa.internal_write(0x9013, val);
        return true;
    }
    //On_Demand(Ready)
    if(!ec::dsp::dsp_is_ready()){
        app::msa::MSA::write_command_error(0x9013, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9013, oldVal);
        return false;
    }
    return cb_9013_func(val, oldVal);
}
#if 0
bool cb_9014_func(uint16_t val, uint16_t oldVal) {
    if(sys_ddm.is_ZR_Mode()){  //Not support 400ZR Mode
        return false;
    }
    uint16_t val_final = 0;
    uint8_t mainten_signal;
    uint8_t mainten_signal_old;
    mainten_signal = val & 0xf;
    mainten_signal_old = oldVal & 0xf;
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        for(uint8_t framer=0; framer<4; framer++) {
            if(sys_ddm.ddm_other_inram.signal_type[framer] != 0) /* used framer*/{
                // if(mainten_signal != mainten_signal_old) {//val == oldVal in bringup
                    dsp_canopus.SetEthernetMaintenanceSignalConfig(framer, (mainten_signal>>1)&0b1, (mainten_signal>>0)&0b1);
                    utils::rtos::delay(DSP_DELAY_MS);
                    dsp_canopus.SetOtnMaintenanceSignalConfig(framer, (mainten_signal>>2)&0b1);
                    utils::rtos::delay(DSP_DELAY_MS);
                    dsp_canopus.SetFlexOMaintenanceSignalConfig(framer, (mainten_signal>>3)&0b1);
                    utils::rtos::delay(DSP_DELAY_MS);
                // }
            } 
        }
    } else /*DENEB DSP*/{ 
    }
    val_final = mainten_signal;
    sys_msa.the9014ValOld = val_final;
    MSA::internal_write(0x9014, val_final);
    return true;
}

bool cb_9014(uint16_t val, uint16_t oldVal) {
    if(task_fsm.is_LowPwr()){   //BringUp_DSP(LowPwr)
        sys_msa.the9014ValOld = val;
        sys_msa.internal_write(0x9014, val);
        return true;
    }
    //On_Demand(Ready)
    if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()){
        app::msa::MSA::write_command_error(0x9014, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9014, oldVal);
        return false;
    }
    return cb_9014_func(val, oldVal);
}
#endif

bool cb_9014(uint16_t val, uint16_t oldVal) {
    // if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()) { 
    //     app::msa::MSA::write_command_error(0x9014, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    //     sys_msa.internal_write(0x9014, oldVal);
    //     return false;
    // }

    uint8_t action = BITS(val, 4, 2);
    uint8_t eth_ing_signal_mode = (val>> 5)&0b1;
    uint8_t eth_eg_signal_mode = (val>> 6)&0b1;
    uint8_t otn_signal_mode = (val>> 7)&0b1;
    uint8_t flexo_signal_mode = (val>> 8)&0b1;
    uint8_t channel = BITS(val, 11, 9);

    canopus::IPHI_GetEthernetMaintenanceSignalConfig_rsp_t* eth_ms_rsp, eth_ms_buf;
    canopus::IPHI_GetOtnMaintenanceSignalConfig_rsp_t * otn_ms_rsp, otn_ms_buf;
    canopus::IPHI_GetFlexOMaintenanceSignalConfig_rsp_t * flexo_ms_rsp, flexo_ms_buf;
    if(channel >4 || action > 6 || sys_ddm.is_ZR_Mode()||(!ec::dsp::dsp_is_ready())) { //Not support 400ZR Mode
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    sys_msa.internal_write_bitx(0x9014, 1, 0, 2); //cip
    if(action == 1) { //SetEthernetMaintenanceSignalConfig
        
        if(dsp_canopus.SetEthernetMaintenanceSignalConfig(channel,eth_eg_signal_mode,eth_ing_signal_mode)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //GetEthernetMaintenanceSignalConfig
        eth_ms_rsp = dsp_canopus.GetEthernetMaintenanceSignalConfig(channel, &eth_ms_buf);
        if(eth_ms_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bit(0x9014, 5, eth_ms_rsp->egress_maintenance_signal);
            sys_msa.internal_write_bit(0x9014, 6, eth_ms_rsp->ingress_maintenance_signal);
            goto success;
        }
    }else if(action == 3) { //SetOtnMaintenanceSignalConfig
        
        if(dsp_canopus.SetOtnMaintenanceSignalConfig(channel,otn_signal_mode)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 4) {  //GetOtnMaintenanceSignalConfig
        otn_ms_rsp = dsp_canopus.GetOtnMaintenanceSignalConfig(channel, &otn_ms_buf);
        if(otn_ms_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bit(0x9014, 7, otn_ms_rsp->maintenance_signal);
            goto success;
        }
    } else if(action == 5) { //SetFlexOMaintenanceSignalConfig
        
        if(dsp_canopus.SetFlexOMaintenanceSignalConfig(channel,flexo_signal_mode)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 6) {  //GetFlexOMaintenanceSignalConfig
        flexo_ms_rsp = dsp_canopus.GetFlexOMaintenanceSignalConfig(channel, &flexo_ms_buf);
        if(flexo_ms_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bit(0x9014, 8, flexo_ms_rsp->maintenance_signal);
            goto success;
        }
    } else {
        goto err;
    }
err:
    sys_msa.internal_write_bitx(0x9014, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x9014, 4, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x9014, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x9014, 4, 2, 0); //clear action
    return true;
}

bool cb_9015_func(uint16_t val, uint16_t oldVal) {
    if(sys_ddm.is_ZR_Mode()){  //Not support 400ZR Mode
        return false;
    }
    uint16_t val_final = oldVal;
    uint8_t framer_avail[5] = {0}; //framer available in api:SetPcsMode 
    for(uint8_t i = 0; i<4; i ++) {
        if(sys_ddm.ddm_other_inram.signal_type[i]== 6) {
            memset(framer_avail,0,sizeof(framer_avail));
            framer_avail[4] = 1;
            break;
        } else {
            framer_avail[i] = sys_ddm.ddm_other_inram.signal_type[i]== 0? 0: 1;
        }
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        for(uint8_t framer=0; framer<5; framer++) { //A/B/C/D/X00GE
            if(framer_avail[framer] != 0) /* used framer*/{
                uint8_t mode_val = (val >> (3*framer)) & 0b111;
                uint16_t mode_mask = 0b111 >> (3*framer);
                if(mode_val<=5) {
                    if(dsp_canopus.SetPcsMode(framer, mode_val)) {
                        val_final = (val_final & (~mode_mask)) | ((mode_val<<(3*framer)) & mode_mask);
                        sys_ddm.flexe_en[framer] = CANOPUS_IPHI_PCS_MODE_PCS_MODE__FLEXE == mode_val? 1: 0;                  
                    }
                }
            }
        }
    } else /*DENEB DSP*/{ 
    }
    sys_msa.the9015ValOld = val_final;
    MSA::internal_write(0x9015, val_final);
    return true;
}

bool cb_9015(uint16_t val, uint16_t oldVal) {
    if(task_fsm.is_LowPwr()){   //BringUp_DSP(LowPwr)
        sys_msa.the9015ValOld = val;
        sys_msa.internal_write(0x9015, val);
        return true;
    }
    //On_Demand(Ready)
    if(!ec::dsp::dsp_is_ready()){
        app::msa::MSA::write_command_error(0x9015, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9015, oldVal);
        return false;
    }
    return cb_9015_func(val, oldVal);
}

bool cb_9016_func(uint16_t val, uint16_t oldVal) {
    if(sys_ddm.is_ZR_Mode()){  //Not support 400ZR Mode
        return false;
    }
    uint16_t val_final = 0;
    uint16_t marker_val = 0;
    uint16_t marker_oldval = 0;
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        for(uint8_t framer=0; framer<4; framer++) { //A/B/C/D
            if(sys_ddm.ddm_other_inram.signal_type[framer] != 0) /* used framer*/{
                marker_val = (val >> (4*framer)) & 0xf;
                marker_oldval = (oldVal >> (4*framer)) & 0xf;
                if (marker_val<=4) {
                    // if (marker_val != marker_oldval){ //val == oldVal in bringup
                        dsp_canopus.SetPcsMlgAlignmentMarkers(framer, marker_val);
                    // }                    
                } else  /*out of range*/{
                    marker_val = marker_oldval;
                } 
            } else /* unused framer*/{
                marker_val = 0; //default val
            }
            val_final |= (marker_val << (4*framer));          
        }
    } else /*DENEB DSP*/{ 
    }
    sys_msa.the9016ValOld = val_final;
    MSA::internal_write(0x9016, val_final);
    return true;
}

bool cb_9016(uint16_t val, uint16_t oldVal) {
    if(task_fsm.is_LowPwr()){   //BringUp_DSP(LowPwr)
        sys_msa.the9016ValOld = val;
        sys_msa.internal_write(0x9016, val);
        return true;
    }
    //On_Demand(Ready)    
    if(!ec::dsp::dsp_is_ready()){
        app::msa::MSA::write_command_error(0x9016, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9016, oldVal);
        return false;
    }
    return cb_9016_func(val, oldVal);
}

bool cb_9018(uint16_t val, uint16_t oldVal) {
    if(task_fsm.is_LowPwr()){   //BringUp_DSP(LowPwr)
        int32_t min_cd_set = sys_msa.internal_read_uint32(0x9017, pdBIG_ENDIAN);
        if(min_cd_set < 0 && abs(min_cd_set) < sys_ddm.ddm_other_inram.bcd_mode) {
            sys_ddm.min_cd = min_cd_set;
        } else {
            sys_ddm.min_cd = -1*sys_ddm.ddm_other_inram.bcd_mode;
        }
        MSA::internal_write_uint32(0x9017, sys_ddm.min_cd, pdBIG_ENDIAN);
        return true;
    }
    //On_Demand(Ready)
    if(!ec::dsp::dsp_is_ready()){
        app::msa::MSA::write_command_error(0x9018, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9018, oldVal);
        return false;
    }
    int32_t min_cd_set = sys_msa.internal_read_uint32(0x9017, pdBIG_ENDIAN);
    if(min_cd_set < 0 && abs(min_cd_set) < sys_ddm.ddm_other_inram.bcd_mode) {
        sys_ddm.min_cd = min_cd_set;
    } else {
        sys_ddm.min_cd = -1*sys_ddm.ddm_other_inram.bcd_mode;
    }

    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
        if (ec::dsp::dsp_is_ready()) {
            canopus::IPHI_GetLineIngressFleCdRange_rsp_t _buff, *rsp;
            rsp = dsp_canopus.GetLineIngressFleCdRange(&_buff);
            if (rsp != NULL) {
                dsp_canopus.SetLineIngressFleCdRange(sys_ddm.min_cd, rsp->max_cd);
            }
        }
    } else /*DENEB DSP*/{ 
        // if (dsp_deneb.isReady()) {
        //     deneb::IPHI_GetLineIngressFleCdRange_rsp_t _buff, *rsp;
        //     rsp = dsp_deneb.GetLineIngressFleCdRange();
        //     if (rsp != NULL) {
        //         dsp_deneb.SetLineIngressFleCdRange(sys_ddm.min_cd, rsp->max_cd);
        //     }
        // }    
    }
    // MSA::internal_write(0x9018, val);
    MSA::internal_write_uint32(0x9017, sys_ddm.min_cd, pdBIG_ENDIAN);
    return true;
}

bool cb_901A(uint16_t val, uint16_t oldVal) {
    if(task_fsm.is_LowPwr()){   //BringUp_DSP(LowPwr)
        int32_t max_cd_set = sys_msa.internal_read_uint32(0x9019, pdBIG_ENDIAN);
        if(max_cd_set > 0 && max_cd_set < sys_ddm.ddm_other_inram.bcd_mode) {
            sys_ddm.max_cd = max_cd_set;
        } else {
            sys_ddm.max_cd = sys_ddm.ddm_other_inram.bcd_mode;
        }
        MSA::internal_write_uint32(0x9019, sys_ddm.max_cd, pdBIG_ENDIAN);
        return true;
    }
    //On_Demand(Ready)
    if(!ec::dsp::dsp_is_ready()){
        app::msa::MSA::write_command_error(0x901A, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x901A, oldVal);
        return false;
    }
    int32_t max_cd_set = sys_msa.internal_read_uint32(0x9019, pdBIG_ENDIAN);
    if(max_cd_set > 0 && max_cd_set < sys_ddm.ddm_other_inram.bcd_mode) {
        sys_ddm.max_cd = max_cd_set;
    } else {
        sys_ddm.max_cd = sys_ddm.ddm_other_inram.bcd_mode;
    }

    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
        if (ec::dsp::dsp_is_ready()) {
            canopus::IPHI_GetLineIngressFleCdRange_rsp_t _buff, *rsp;
            rsp = dsp_canopus.GetLineIngressFleCdRange(&_buff);
            if (rsp != NULL) {
                dsp_canopus.SetLineIngressFleCdRange(rsp->min_cd, sys_ddm.max_cd);
            }
        }
    } else /*DENEB DSP*/{ 
        // if (dsp_deneb.isReady()) {
        //     deneb::IPHI_GetLineIngressFleCdRange_rsp_t _buff, *rsp;
        //     rsp = dsp_deneb.GetLineIngressFleCdRange();
        //     if (rsp != NULL) {
        //         dsp_deneb.SetLineIngressFleCdRange(rsp->min_cd, sys_ddm.max_cd);
        //     }
        // }
    }
    MSA::internal_write_uint32(0x9019, sys_ddm.max_cd, pdBIG_ENDIAN);
    return true;
}

bool cb_901B(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){
        app::msa::MSA::write_command_error(0x901B, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x901B, oldVal);
        return false;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
        /*
            Set 1 to mute lane
            [3]: YQ  (LINE_LANE_HI (0)) 
            [2]: YI (LINE_LANE_HQ (1))
            [1]: XQ (LINE_LANE_VI (2))
            [0]: XI  (LINE_LANE_VQ (3))
        */
        for (uint8_t lane = 0; lane < 4; lane++) {
            uint16_t mute_val = (val >> (3-lane)) & 0x1; //bit0:lane3
            uint16_t mute_oldval = (oldVal >> (3-lane)) & 0x1;
            // dsp_canopus.SetLineEgressLaneMute(lane, mute_val);
            if(sys_ddm.ddm_other_inram.ltx_osr == 1) { /*HighSr*/
                dsp_canopus.SetLineEgressHighSrLaneAmplitude(lane, mute_val? 0: sys_ddm.ddm_other_inram.lane_amp_atte);     //mute: 0  unmute:lane_amp_atte
            }else  /*LowSr*/{
                dsp_canopus.SetLineEgressLowSrLaneAttenuation(lane, mute_val? 0xffff: sys_ddm.ddm_other_inram.lane_amp_atte); // mute:0xffff, unmute :lane_amp_atte
            }
            utils::rtos::delay(DSP_DELAY_MS);
        }

    } else /*DENEB DSP*/{ 

    }
    MSA::internal_write(0x901B, val);
    return true;
}

bool cb_901C(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){
        app::msa::MSA::write_command_error(0x901C, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x901C, oldVal);
        return false;
    }
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        if(1 == sys_ddm.ddm_other_inram.ltx_osr) {
            // if((val>>0) & 0x1) /*bit 0*/{   //write to dsp
            if(val == 1) /*1*/{   //write to dsp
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
                    // utils::rtos::delay(DSP_DELAY_MS);
                }
            // } else if((val>>1) & 0x1) /*bit 1*/{   //read from dsp
            } else if(val == 2) /*2*/{   //read from dsp
                canopus::IPHI_GetLineEgressHighSrPreEmphasis_rsp_t *rsp,buff;
                rsp = dsp_canopus.GetLineEgressHighSrPreEmphasis(0, &buff); //4 same lane
                for (int i=0; i<7; i++) {
                    // sys_ddm.ddm_other_inram.high_low_sr_pre_emphasis_coeffs[i] = rsp->coefficients[26+i]; //refresh config or not?
                    sys_msa.internal_write(0x901D+i,  rsp->coefficients[26+i]); //26-32
                }                 
            }
        } else { // ltx_osr = 0/2
            // if((val>>0) & 0x1) /*bit 0*/{   //write to dsp
            if(val == 1) /*1*/{   //write to dsp
                int16_t coefs[7];
                for (int i=0; i<7; i++) {
                    coefs[i] = sys_msa.internal_read(0x901D + i) & 0x1ff;
                    // sys_ddm.ddm_other_inram.high_low_sr_pre_emphasis_coeffs[i] = coefs[i];
                }
                for (int lane = 0; lane < 4; lane++) {
                    
                    dsp_canopus.SetLineEgressLowSrFilterCoefficients( lane, coefs);
                    // utils::rtos::delay(DSP_DELAY_MS);
                }
            // } else if((val>>1) & 0x1) /*bit 1*/{   //read from dsp
            } else if(val == 2) /*2*/{   //read from dsp
                canopus::IPHI_GetLineEgressLowSrFilterCoefficients_rsp_t *rsp,buff;
                rsp = dsp_canopus.GetLineEgressLowSrFilterCoefficients(0, &buff); //4 same lane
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

bool cb_9024(uint16_t val, uint16_t oldVal) {
    if  (   !ec::dsp::dsp_is_ready() ||
            !(  1 == sys_ddm.ddm_other_inram.ltx_osr && /*HighSr*/
                (   ec::dsp::dsp_mode::CANOPUS_MODE_200G_QPSK == sys_ddm.ddm_common_inram.dsp_mode
                ||  ec::dsp::dsp_mode::CANOPUS_MODE_200G_16QAM_PS == sys_ddm.ddm_common_inram.dsp_mode
                ||  ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_SDFEC == sys_ddm.ddm_common_inram.dsp_mode)) //Only support at 200G QPSK/200G 16QAMps/400G_16QAM_SDFEC
        ) {
        app::msa::MSA::write_command_error(0x9024, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9024, oldVal);
        return false;
    }

    uint8_t pulse_shaping_filter = val &0xff;
    uint8_t roll_off_factor = (val>>8) &0xff;
    if(pulse_shaping_filter > 2 || roll_off_factor > 5 || roll_off_factor < 1) {
        app::msa::MSA::write_command_error(0x9024, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9024, oldVal);
        return false;
    }

    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
        for (uint8_t lane = 0; lane < 4; lane++) {
            dsp_canopus.SetLineEgressHighSrPulseShaping(lane, roll_off_factor, pulse_shaping_filter);
            // utils::rtos::delay(DSP_DELAY_MS);
        }
    } else /*DENEB DSP*/{ 

    }        
    return true;
}

bool cb_9025(uint16_t val, uint16_t oldVal) {
    if(!task_fsm.is_Ready()){
        sys_msa.internal_write(0x9025, oldVal);
        return false;        
    }

    uint8_t abc_ctrl_mode = (val >> 0) & 1;

    if (abc_ctrl_mode == (oldVal >> 0) & 1) {
        return true;
    }

    if (abc_ctrl_mode == 0) { //0: normal(default)  means pol = 1
        cb_901B(0, sys_msa.internal_read(0x901B)); //unmute
        imc_abc.service(0);
        imc_abc.polarity(1, 1);
        imc_abc.polarity(2, 1);
        imc_abc.polarity(4, 1);
        imc_abc.polarity(5, 1);
        // adjust cdm bias default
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
        app::msa::MSA::wait_abc_is_ready(90); 

        apc.target(apc.target());
        utils::rtos::delay(5);
        apc.active(true);

    } else if (abc_ctrl_mode == 1) { //1: maxmaxmax  means pol = -1
        apc.active(false);
        cb_901B(0xf, sys_msa.internal_read(0x901B)); //mute
        imc_abc.polarity(1, 0);
        imc_abc.polarity(2, 0);
        imc_abc.polarity(4, 0);
        imc_abc.polarity(5, 0);
    }
    
    sys_msa.internal_write(0x9025, val);
    return true;
}

bool cb_9026(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){
        sys_msa.internal_write(0x9026, oldVal);
        return false;        
    }
    uint8_t enable = (val >> 0) & 1;
    uint8_t direction[2] = {0}; //0: ingress, 1: egress
    uint8_t framer[5] = {0}; //[A,B,C,D,x00ge]


    for(uint8_t i =0; i<5; i++) {
        for(uint8_t j =0; j<2; j++) {
            framer[i] = (val >> (3+i)) &0x1;
            direction[j] = (val >> (1+j)) &0x1;
            if(framer[i] !=0 && direction[j] !=0) {
                if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
                        dsp_canopus.SetEnableConsequentActions(app::ddm::C_Idx2Frm[i], app::ddm::C_Idx2Dir[j], enable);
                        utils::rtos::delay(DSP_DELAY_MS);
                } else /*DENEB DSP*/{ 

                }    
            }
        }

    }
    sys_msa.internal_write(0x9026, val);
    return true;
}

bool cb_902B(uint16_t val, uint16_t oldVal) {
    if (!(task_fsm.is_LowPwr() || task_fsm.is_Ready() || task_fsm.is_TxOff())) {
        sys_msa.internal_write(0x902B, oldVal);
        return false;
    }
    // if((val&0b1) == (oldVal&0b1)) {
    //     return true;
    // }
    if(task_fsm.is_LowPwr()) {
        // if(0xffffffff != s25fl064.get_dsp_fw_image_ver(val&0b1)) {
        if(s25fl064.dsp_fw_is_valid(val&0b1)) {
            sys_msa.internal_write(0x902B, val & 0b1); 
            return true;
        }        
    }
    #if HAS_DSP_HLU_Upgrade
    if((task_fsm.is_Ready() || task_fsm.is_TxOff())
        && ec::dsp::dsp_is_ready() 
        && sys_msa.vendorNvrPasswordVerified) {
        if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
            if(dsp_canopus.fw_hitless_upgrade(val&0b1)) {
                sys_msa.internal_write(0x902B, val & 0b1); 
                return true;
            }
        } else /*DENEB DSP*/{ 
        } 
    }
    #endif
    sys_msa.internal_write(0x902B, oldVal);
    return false;
}
#if 0
bool cb_902C(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){
        app::msa::MSA::write_command_error(0x902C, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x902C, oldVal);
        return false;
    }
    uint8_t channel_list[5] = {0};
    
    uint8_t map_level = (val >> 4) & 0xf;
    uint8_t layer_level = val & 0xf;
    uint8_t mode = (val >> 13) & 0x1;
    uint8_t override_enable = (val >> 14) & 0x1;
    uint8_t override_value = sys_msa.internal_read(0x902D);

    for(uint8_t channel = 0; channel<5; channel++) {
        channel_list[channel] = (val >> (8+channel)) & 0x1;
        if(0 != channel_list[channel]) {
            if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
                dsp_canopus.SetOtnOhpSourceBdi(channel, map_level, layer_level, mode, override_enable, override_value);
                utils::rtos::delay(DSP_DELAY_MS);
            } else /*DENEB DSP*/{ 
            }    
        }
    }
    sys_msa.internal_write(0x902C, val);
    return true;
}
#endif

bool cb_902C(uint16_t val, uint16_t oldVal) {

    uint8_t action = BITS(val, 3, 2);
    uint8_t channel = BITS(val, 6, 4);
    uint8_t map_level = BITS(val, 8, 7);
    uint8_t layer_level = BITS(val, 11, 9);
    uint8_t mode = (val >> 12) & 0b1;
    uint8_t override_enable = (val >> 13) & 0b1;
    uint8_t override_value = sys_msa.internal_read(0x902d);

    canopus::IPHI_GetOtnOhpSourceBdi_rsp_t *_rsp, _buf;

    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    if((channel > 4) || (action > 2) || (map_level>3) || (layer_level > 7)) {
        goto err;
    }
    sys_msa.internal_write_bitx(0x902C, 1, 0, 2); //cip
    if (action == 1) {  //SetOtnOhpSourceBdi

        if(dsp_canopus.SetOtnOhpSourceBdi(channel, map_level, layer_level, mode, override_enable, override_value)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //GetOtnOhpSourceBdi
        _rsp = dsp_canopus.GetOtnOhpSourceBdi(channel, map_level, layer_level, &_buf);
        if(_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_bits_write(0x902C, 0b11 << 12, _rsp ->mode << 12 | _rsp->override_enable << 13 );
            sys_msa.internal_write(0x902D, _rsp->override_value);
            goto success;
        }
    } else {
        //unsupported action
        goto err;        
    }
err:
    sys_msa.internal_write_bitx(0x902C, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x902C, 3, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x902C, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x902C, 3, 2, 0); //clear action
    return true;
}

#if HAS_OHA

bool cb_902E(uint16_t val, uint16_t oldVal) {
    // if ((!ec::dsp::dsp_is_ready()) || sys_ddm.is_ZR_Mode()) {
    //     app::msa::MSA::write_command_error(0x902E, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    //     sys_msa.internal_write(0x902E, oldVal);
    //     return false;
    // }
    uint8_t action = BITS(val, 3, 2);
    uint8_t rx_discard_on_address_mismatch = (val>> 10)&0b1;
    uint8_t sgmii_channel = (val>> 9)&0b1;
    uint8_t sgmii_rate = BITS(val, 8, 7);
    uint8_t lpbk_mode  = BITS(val, 6, 5);
    uint64_t tx_mac_src_address = sys_msa.internal_read_uint64(0x902f, pdBIG_ENDIAN);
    uint64_t tx_mac_dst_address = sys_msa.internal_read_uint64(0x9033, pdBIG_ENDIAN);
    canopus::IPHI_GetOhaGlobalConfig_rsp_t* get_cfg_rsp;
    canopus::IPHI_GetOhaGlobalConfig_rsp_t buf;
    if ((!ec::dsp::dsp_is_ready()) || sys_ddm.is_ZR_Mode()) {
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    sys_msa.internal_write_bitx(0x902E, 1, 0, 2); //cip
    if(action == 1) { //Load OHA Firmware
        
        if(dsp_canopus.load_oha_fw()) {
            sys_msa.internal_write_bit(0x902E, 4, 1);       //fw is ready
            goto success;
        } else {
            sys_msa.internal_write_bit(0x902E, 4, 0);       //fw is not ready
            goto err;
        }
    } else if (action == 2) {  //set config
        if(0 == sys_msa.internal_read_bit(0x902e, 4)) { //not ready
            goto err;
        }
        if(dsp_canopus.SetOhaGlobalConfig(sgmii_channel, sgmii_rate, lpbk_mode, rx_discard_on_address_mismatch, tx_mac_src_address, tx_mac_dst_address)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 3) {  //get config
        get_cfg_rsp = dsp_canopus.GetOhaGlobalConfig(sgmii_channel, &buf);
        if(get_cfg_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bit(0x902e, 10, get_cfg_rsp->rx_discard_on_address_mismatch);
            sys_msa.internal_write_bitx(0x902e, 8, 7, get_cfg_rsp->sgmii_rate);
            sys_msa.internal_write_bitx(0x902e, 6, 5, get_cfg_rsp->lpbk_mode);
            sys_msa.internal_write_uint64(0x902f, get_cfg_rsp->tx_mac_src_address,pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(0x9033, get_cfg_rsp->tx_mac_dst_address,pdBIG_ENDIAN);
            goto success;
        }
    } else {
        //unsupported action
        goto err;        
    }
err:
    sys_msa.internal_write_bitx(0x902E, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x902E, 3, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x902E, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x902E, 3, 2, 0); //clear action
    return true;
}

bool cb_9037(uint16_t val, uint16_t oldVal) {
    // sys_msa.internal_write_bitx(0x9037, 1, 0, 0); //idle
    // if ((!ec::dsp::dsp_is_ready()) || sys_ddm.is_ZR_Mode()) {
    //     app::msa::MSA::write_command_error(0x9037, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    //     sys_msa.internal_write(0x9037, oldVal);
    //     return false;
    // }
    uint8_t action = BITS(val, 3, 2);
    uint8_t channel = BITS(val, 6, 4);
    uint8_t map_level = BITS(val, 8, 7);
    uint8_t sgmii_channel = (val>> 9)&0b1;
    uint8_t add_mfas_align = (val>> 10)&0b1;
    uint8_t port_enable = (val>> 11)&0b1;
    uint8_t drop_ohbu_length = sys_msa.internal_read(0x9038) & 0xff;
    uint8_t *add_byte_select = (uint8_t *)(&sys_ddbg._regs[0xbc00 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET]);
    uint8_t *add_byte_mask = (uint8_t *)(&sys_ddbg._regs[0xbc20 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET]);
    uint8_t *drop_byte_select = (uint8_t *)(&sys_ddbg._regs[0xbc40 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET]);
    
    canopus::IPHI_GetOtnOhaConfig_rsp_t *get_cfg_rsp;
    canopus::IPHI_GetOtnOhaConfig_rsp_t buf;
    if(channel > 4 || (!ec::dsp::dsp_is_ready()) || sys_ddm.is_ZR_Mode()) {
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    sys_msa.internal_write_bitx(0x9037, 1, 0, 2); //cip
    if (action == 1) {  //set config
        // if(0 == sys_msa.internal_read_bit(0x902e, 4)) {
        //     goto err;
        // }
        if(dsp_canopus.SetOtnOhaConfig(channel, map_level, sgmii_channel, add_byte_select, add_byte_mask, add_mfas_align,drop_byte_select,drop_ohbu_length,port_enable)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //get config
        get_cfg_rsp = dsp_canopus.GetOtnOhaConfig(channel, map_level, &buf);
        if(get_cfg_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bit(0x9037, 9, get_cfg_rsp->sgmii_channel);
            sys_msa.internal_write_bit(0x9037, 10, get_cfg_rsp->add_mfas_align);
            sys_msa.internal_write_bit(0x9037, 11, get_cfg_rsp->port_enable);
            sys_msa.internal_write_bitx(0x9038, 7, 0, get_cfg_rsp->drop_ohbu_length);
            memcpy(&sys_ddbg._regs[0xbc00 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET], get_cfg_rsp->add_byte_select, sizeof(get_cfg_rsp->add_byte_select));
            memcpy(&sys_ddbg._regs[0xbc20 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET], get_cfg_rsp->add_byte_mask, sizeof(get_cfg_rsp->add_byte_mask));
            memcpy(&sys_ddbg._regs[0xbc40 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET], get_cfg_rsp->drop_byte_select, sizeof(get_cfg_rsp->drop_byte_select));
            goto success;
        }
    } else {
        //unsupported action
        goto err;        
    }
err:
    sys_msa.internal_write_bitx(0x9037, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x9037, 3, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x9037, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x9037, 3, 2, 0); //clear action
    return true;
}

bool cb_9039(uint16_t val, uint16_t oldVal) {
    // if ((!ec::dsp::dsp_is_ready()) || sys_ddm.is_ZR_Mode()) {
    //     app::msa::MSA::write_command_error(0x9039, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    //     sys_msa.internal_write(0x9039, oldVal);
    //     return false;
    // }
    uint8_t action = BITS(val, 3, 2);
    uint8_t channel = BITS(val, 6, 4);
    uint8_t sgmii_channel = (val>> 7)&0b1;
    uint8_t port_enable = (val>> 8)&0b1;
    uint8_t drop_ohbu_length = sys_msa.internal_read(0x903A) & 0xff;
    uint8_t add_pcs_mask = (sys_msa.internal_read(0x903A) >> 8) & 0xff;

    canopus::IPHI_GetFlexeOhaConfig_rsp_t *get_cfg_rsp;
    canopus::IPHI_GetFlexeOhaConfig_rsp_t buf;
    if(channel > 4 || (!ec::dsp::dsp_is_ready()) || sys_ddm.is_ZR_Mode()) {
        goto err;
    }
    if(sys_ddm.flexe_en[channel] !=1) {
        sys_msa.internal_write(0x9039, oldVal);
        return false;        
    }
    if (action == 0) { //idle
        return true;
    }
    sys_msa.internal_write_bitx(0x9039, 1, 0, 2); //cip
    if (action == 1) {  //set config
        // if(0 == sys_msa.internal_read_bit(0x902e, 4)) {
        //     goto err;
        // }
        if(dsp_canopus.SetFlexeOhaConfig(channel, sgmii_channel, drop_ohbu_length, add_pcs_mask, port_enable)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //get config
        get_cfg_rsp = dsp_canopus.GetFlexeOhaConfig(channel, &buf);
        if(get_cfg_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bit(0x9039, 8, get_cfg_rsp->port_enable);
            sys_msa.internal_write_bit(0x9039, 7, get_cfg_rsp->sgmii_channel);
            sys_msa.internal_write(0x903A, get_cfg_rsp->drop_ohbu_length | (get_cfg_rsp->add_pcs_mask << 8));
            goto success;
        }
    } else {
        //unsupported action
        goto err;        
    }
err:
    sys_msa.internal_write_bitx(0x9039, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x9039, 3, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x9039, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x9039, 3, 2, 0); //clear action
    return true;
}

bool cb_903B(uint16_t val, uint16_t oldVal) {

    // if ((!ec::dsp::dsp_is_ready()) || sys_ddm.is_ZR_Mode()) {
    //     app::msa::MSA::write_command_error(0x903B, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    //     sys_msa.internal_write(0x903B, oldVal);
    //     return false;
    // }
    uint8_t action = BITS(val, 3, 2);
    uint8_t channel = BITS(val, 6, 4);
    uint8_t sgmii_channel = (val>> 7)&0b1;
    uint8_t port_enable = (val>> 8)&0b1;
    uint8_t mfas_insertion_enable = (val>> 9)&0b1;
    uint8_t *add_byte_select = (uint8_t *)(&sys_ddbg._regs[0xbc00 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET]);
    uint8_t *add_byte_mask = (uint8_t *)(&sys_ddbg._regs[0xbc20 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET]);
    uint8_t *drop_byte_select = (uint8_t *)(&sys_ddbg._regs[0xbc40 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET]);
    uint8_t drop_ohbu_length = sys_msa.internal_read(0x903C) & 0xff;

    canopus::IPHI_GetFlexoOhaConfig_rsp_t *get_cfg_rsp;
    canopus::IPHI_GetFlexoOhaConfig_rsp_t buf;
    if(channel > 4 || (!ec::dsp::dsp_is_ready()) || sys_ddm.is_ZR_Mode()) {
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    sys_msa.internal_write_bitx(0x903B, 1, 0, 2); //cip
    if (action == 1) {  //set config
        // if(0 == sys_msa.internal_read_bit(0x902e, 4)) {
        //     goto err;
        // }
        if(dsp_canopus.SetFlexoOhaConfig(channel, sgmii_channel, add_byte_select,
            add_byte_mask, drop_byte_select, drop_ohbu_length, mfas_insertion_enable, port_enable)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //get config
        get_cfg_rsp = dsp_canopus.GetFlexoOhaConfig(channel, &buf);
        if(get_cfg_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bit(0x903B, 7, get_cfg_rsp->sgmii_channel);
            sys_msa.internal_write_bit(0x903B, 8, get_cfg_rsp->port_enable);
            sys_msa.internal_write_bit(0x903B, 9, get_cfg_rsp->mfas_insertion_enable);
            sys_msa.internal_write_bitx(0x903C, 7, 0, get_cfg_rsp->drop_ohbu_length);
            memcpy(&sys_ddbg._regs[0xbc00 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET], get_cfg_rsp->add_byte_select, sizeof(get_cfg_rsp->add_byte_select));
            memcpy(&sys_ddbg._regs[0xbc20 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET], get_cfg_rsp->add_byte_mask, sizeof(get_cfg_rsp->add_byte_mask));
            memcpy(&sys_ddbg._regs[0xbc40 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET], get_cfg_rsp->drop_byte_select, sizeof(get_cfg_rsp->drop_byte_select));
            goto success;
        }
    } else {
        //unsupported action
        goto err;        
    }
err:
    sys_msa.internal_write_bitx(0x903B, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x903B, 3, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x903B, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x903B, 3, 2, 0); //clear action
    return true;
}

#endif

bool cb_903D(uint16_t val, uint16_t oldVal) {

    // if (!ec::dsp::dsp_is_ready()) {
    //     app::msa::MSA::write_command_error(0x903D, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    //     sys_msa.internal_write(0x903D, oldVal);
    //     return false;
    // }
    uint8_t action = BITS(val, 3, 2);
    uint8_t bypass = (val>> 4)&0b1;
    uint8_t window_h = sys_msa.internal_read(0x903E) >>8;
    uint8_t window_v = sys_msa.internal_read(0x903E) &0xff;
    canopus::IPHI_GetLineIngressBps_rsp_t *get_cfg_rsp;
    canopus::IPHI_GetLineIngressBps_rsp_t buf;
    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    sys_msa.internal_write_bitx(0x903D, 1, 0, 2); //cip
    if (action == 1) {  //set config

        if(dsp_canopus.SetLineIngressBps(window_h, window_v, bypass)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //get config
        get_cfg_rsp = dsp_canopus.GetLineIngressBps(&buf);
        if(get_cfg_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bit(0x903D, 4, get_cfg_rsp->bypass);
            sys_msa.internal_write(0x903E, (get_cfg_rsp->window_h << 8) | get_cfg_rsp->window_v);
            goto success;
        }
    } else {
        //unsupported action
        goto err;        
    }
err:
    sys_msa.internal_write_bitx(0x903D, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x903D, 3, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x903D, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x903D, 3, 2, 0); //clear action
    return true;
}

bool cb_903E(uint16_t val, uint16_t oldVal) {
    if(val == oldVal) {
        return true;
    }
    uint8_t window_h_new = val >> 8;
    uint8_t window_v_new = val & 0xff;
    if(window_h_new < 1) {
        window_h_new = 1;
    } else if (window_h_new > 125) {
        window_h_new = 125;
    } else {
        window_h_new = ((uint8_t)((window_h_new - 1)/4)) * 4 +1;
    }
    if(window_v_new < 1) {
        window_v_new = 1;
    } else if (window_v_new > 125) {
        window_v_new = 125;
    } else {
        window_v_new = ((uint8_t)((window_v_new - 1)/4)) * 4 +1;
    }
    sys_msa.internal_write(0x903E, (window_h_new << 8) | window_v_new);
    return true;
}

bool cb_903F(uint16_t val, uint16_t oldVal) {

    // if (!ec::dsp::dsp_is_ready()) {
    //     app::msa::MSA::write_command_error(0x903F, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    //     sys_msa.internal_write(0x903F, oldVal);
    //     return false;
    // }
    uint8_t action = BITS(val, 4, 2);
    uint8_t channel = BITS(val, 7, 5);
    uint32_t gid_value = sys_msa.internal_read_uint32(0x9040, pdBIG_ENDIAN);
    uint8_t pid_value = sys_msa.internal_read(0x9042) >> 8;
    uint8_t avail_value = sys_msa.internal_read(0x9042) & 0xff;
    uint32_t *phy_map_value = (uint32_t *)(&sys_ddbg._regs[0xbc00 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET]);

    canopus::IPHI_GetFlexOOhpSourceMode_rsp_t *_osm_rsp, _osm_buf;
    canopus::IPHI_GetFlexOOhpSinkFieldsExpected_rsp_t *_osfe_rsp,_osfe_buf;
    canopus::IPHI_GetFlexOOhpSinkFieldsAccepted_rsp_t *_osfa_rsp,_osfa_buf;
    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    if((channel > 4) || (action > 5)) {
        return false;
    }
    sys_msa.internal_write_bitx(0x903F, 1, 0, 2); //cip
    if (action == 1) {  //SetFlexOOhpSourceMode

        if(dsp_canopus.SetFlexOOhpSourceMode(channel, phy_map_value, gid_value, pid_value, avail_value)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //GetFlexOOhpSourceMode
        _osm_rsp = dsp_canopus.GetFlexOOhpSourceMode(channel, &_osm_buf);
        if(_osm_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_uint32(0x9040, _osm_rsp->gid_value, pdBIG_ENDIAN);
            sys_msa.internal_write(0x9042, (_osm_rsp->pid_value << 8) | _osm_rsp->avail_value);
            memcpy(&sys_ddbg._regs[0xbc00 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET], _osm_rsp->phy_map_value, sizeof(_osm_rsp->phy_map_value));
            goto success;
        }
    }  else if (action == 3) {  //SetFlexOOhpSinkFieldsExpected
        if(dsp_canopus.SetFlexOOhpSinkFieldsExpected(channel, phy_map_value, gid_value, pid_value)) {
            goto success;
        } else {
            goto err;
        }
    }  else if (action == 4) {  //GetFlexOOhpSinkFieldsExpected
        _osfe_rsp = dsp_canopus.GetFlexOOhpSinkFieldsExpected(channel, &_osfe_buf);
        if(_osfe_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_uint32(0x9040, _osfe_rsp->gid_expected, pdBIG_ENDIAN);
            sys_msa.internal_write_bitx(0x9042, 15, 8, _osfe_rsp->pid_expected);
            memcpy(&sys_ddbg._regs[0xbc00 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET], _osfe_rsp->phy_map_expected, sizeof(_osfe_rsp->phy_map_expected));
            goto success;
        }
    }  else if (action == 5) {  //GetFlexOOhpSinkFieldsAccepted
        _osfa_rsp = dsp_canopus.GetFlexOOhpSinkFieldsAccepted(channel, &_osfa_buf);
        if(_osfa_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_uint32(0x9040, _osfa_rsp->gid_accepted, pdBIG_ENDIAN);
            sys_msa.internal_write(0x9042, (_osfa_rsp->pid_accepted << 8) | _osfa_rsp->avail_accepted);
            memcpy(&sys_ddbg._regs[0xbc00 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET], _osfa_rsp->phy_map_accepted, sizeof(_osfa_rsp->phy_map_accepted));
            goto success;
        }
    } else {
        //unsupported action
        goto err;        
    }
err:
    sys_msa.internal_write_bitx(0x903F, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x903F, 4, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x903F, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x903F, 4, 2, 0); //clear action
    return true;
}


bool cb_9043(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){
        app::msa::MSA::write_command_error(0x9043, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9043, oldVal);
        return false;
    }
    
    for (uint8_t dual = 0; dual < 4; dual++) {
        dsp_canopus.SetHostIngressLaneMute(dual, (val >> dual & 1) ? 1 : 0);
        utils::rtos::delay(DSP_DELAY_MS);
    }
    ec::dsp::canopus::IPHI_GetHostIngressLaneMute_rsp_t *rsp;
    ec::dsp::canopus::IPHI_GetHostIngressLaneMute_rsp_t rsp_buf;
    uint16_t val_final = 0;
    for (uint8_t dual = 0; dual < 4; dual++) {
        rsp = dsp_canopus.GetHostIngressLaneMute(dual, &rsp_buf);
        utils::rtos::delay(DSP_DELAY_MS);
        if(rsp) {
            val_final |= ((rsp->mute) << dual);
        }
    }
    MSA::internal_write(0x9043, val_final);
    return true;
}

bool cb_9045(uint16_t val, uint16_t oldVal) {

    uint8_t action = BITS(val, 3, 2);
    uint8_t channel = BITS(val, 6, 4);
    uint8_t map_level = BITS(val, 8, 7);
    uint8_t csf_mode = (val >> 9) & 0b1;
    uint8_t csf_override_value = (val >> 10) & 0b1;
    uint8_t csf_override_enable = (val >> 11) & 0b1;

    canopus::IPHI_GetOtnOhpSourceCsf_rsp_t *_rsp, _buf;

    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    if((channel > 4) || (action > 2) || (map_level > 3)) {
        goto err;
    }
    sys_msa.internal_write_bitx(0x903F, 1, 0, 2); //cip
    if (action == 1) {  //SetOtnOhpSourceCsf

        if(dsp_canopus.SetOtnOhpSourceCsf(channel, map_level, csf_mode, csf_override_value, csf_override_enable)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //GetOtnOhpSourceCsf
        _rsp = dsp_canopus.GetOtnOhpSourceCsf(channel, map_level, &_buf);
        if(_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_bits_write(0x9045, 0b111 << 9, _rsp ->csf_override_enable << 11 | _rsp->csf_override_value << 10 | _rsp->csf_mode << 9);
            goto success;
        }
    } else {
        //unsupported action
        goto err;        
    }
err:
    sys_msa.internal_write_bitx(0x9045, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x9045, 3, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x9045, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x9045, 3, 2, 0); //clear action
    return true;
}

bool cb_904F(uint16_t val, uint16_t oldVal) {
    if (!ec::dsp::dsp_is_ready()) {
        app::msa::MSA::write_command_error(0x904F, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x904F, oldVal);
        return false;
    }
    if((val>>0) & 1) {
        sys_ddm.clear_ErrorCorrection_buf();
    }
    sys_msa.internal_write(0x904F, 0); //self clear
    return true;
}

bool cb_90A7(uint16_t val, uint16_t oldVal) {

    // if ((!ec::dsp::dsp_is_ready()) || sys_ddm.is_ZR_Mode()) {
    //     app::msa::MSA::write_command_error(0x90A7, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    //     sys_msa.internal_write(0x90A7, oldVal);
    //     return false;
    // }
    uint8_t action = BITS(val, 3, 2);
    uint8_t channel = BITS(val, 6, 4);
    uint8_t direct_idx = (val>> 7)&0b1;
    uint8_t mode = BITS(val, 10, 8);
    uint8_t switch_mode = (val>> 11)&0b1;
    uint8_t consequent_actions_enable = (val>> 12)&0b1;
    uint64_t key_lifetime = sys_msa.internal_read_uint64(0x90A8, pdBIG_ENDIAN);

    canopus::IPHI_GetEncryptionConfig_rsp_t *rsp, buf;

    if(channel > 4 || (!ec::dsp::dsp_is_ready()) || sys_ddm.is_ZR_Mode() || (!sys_ddm.encrypt_supported())) {
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    sys_msa.internal_write_bitx(0x90A7, 1, 0, 2); //cip
    if (action == 1) {  //set config

        if(dsp_canopus.SetEncryptionConfig(channel, app::ddm::C_Idx2Dir[direct_idx], mode, switch_mode, key_lifetime, consequent_actions_enable)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //get config
        rsp = dsp_canopus.GetEncryptionConfig(channel, app::ddm::C_Idx2Dir[direct_idx], &buf);
        if(rsp == NULL) {
            goto err;
        } else {
            // sys_msa.internal_write_bitx(0x90A7, 10, 8, rsp->mode);
            // sys_msa.internal_write_bit(0x90A7, 11, rsp->switch_mode);
            // sys_msa.internal_write_bit(0x90A7, 12, rsp->consequent_actions_enable);
            sys_msa.internal_bits_write(0x90A7, 0b11111<<8, rsp->mode<<8|rsp->switch_mode<<11| rsp->consequent_actions_enable<<12);
            sys_msa.internal_write_uint64(0x90A8, rsp->key_lifetime, pdBIG_ENDIAN);
            goto success;
        }
    } else {
        //unsupported action
        goto err;        
    }
err:
    sys_msa.internal_write_bitx(0x90A7, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x90A7, 3, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x90A7, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x90A7, 3, 2, 0); //clear action
    return true;
}

bool cb_90AC(uint16_t val, uint16_t oldVal) {

    // if ((!ec::dsp::dsp_is_ready()) || sys_ddm.is_ZR_Mode()) {
    //     app::msa::MSA::write_command_error(0x90AC, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    //     sys_msa.internal_write(0x90AC, oldVal);
    //     return false;
    // }
    uint8_t action = BITS(val, 3, 2);
    uint8_t channel = BITS(val, 6, 4);
    uint8_t direct_idx = (val>> 7)&0b1;
    uint8_t *key = (uint8_t *)&sys_ddbg._regs[0xbc00 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET];
    uint32_t iv_nonce = sys_msa.internal_read_uint32(0x90AD, pdBIG_ENDIAN);
    uint64_t iv_to_switch = sys_msa.internal_read_uint64(0x90AF, pdBIG_ENDIAN);
    canopus::IPHI_GetEncryptionKeySwitch_rsp_t *rsp, buf;

    if(channel > 4 || (!ec::dsp::dsp_is_ready()) || sys_ddm.is_ZR_Mode()|| (!sys_ddm.encrypt_supported())) {
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    sys_msa.internal_write_bitx(0x90AC, 1, 0, 2); //cip
    if (action == 1) {  //set config

        if(dsp_canopus.SetEncryptionKeySwitch(channel, app::ddm::C_Idx2Dir[direct_idx], key, iv_nonce, iv_to_switch)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //get config
        rsp = dsp_canopus.GetEncryptionKeySwitch(channel, app::ddm::C_Idx2Dir[direct_idx], &buf);
        if(rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_uint32(0x90AD, rsp->iv_nonce, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(0x90AF, rsp->iv_to_switch, pdBIG_ENDIAN);
            goto success;
        }
    } else {
        //unsupported action
        goto err;        
    }
err:
    sys_msa.internal_write_bitx(0x90AC, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x90AC, 3, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x90AC, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x90AC, 3, 2, 0); //clear action
    return true;
}

bool cb_90B3(uint16_t val, uint16_t oldVal) {

    // if ((!ec::dsp::dsp_is_ready()) || sys_ddm.is_ZR_Mode()) {
    //     app::msa::MSA::write_command_error(0x90B3, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    //     sys_msa.internal_write(0x90B3, oldVal);
    //     return false;
    // }
    uint8_t action = BITS(val, 3, 2);
    uint8_t channel = BITS(val, 6, 4);
    uint8_t direct_idx = (val>> 7)&0b1;
    uint8_t *key = (uint8_t *)&sys_ddbg._regs[0xbc00 - MSA::BULK_DATA_VR_BASEADDR + MSA::BULK_DATA_REDEFINE_OFFSET];
    uint32_t iv_nonce = sys_msa.internal_read_uint32(0x90AD, pdBIG_ENDIAN);
    uint64_t iv_to_switch = sys_msa.internal_read_uint64(0x90AF, pdBIG_ENDIAN);
    canopus::IPHI_GetEncryptorStatus_rsp_t *rsp_es, buf_es;
    canopus::IPHI_GetDecryptorStatus_rsp_t *rsp_ds, buf_ds;
    canopus::IPHI_ClearEncryptionReplayAttackAlarm_rsp_t *rsp_ca, buf_ca;
    uint16_t buff_start_addr = 0x90B4;
    if(channel > 4 || (!ec::dsp::dsp_is_ready()) || sys_ddm.is_ZR_Mode()|| (!sys_ddm.encrypt_supported())) {
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    sys_msa.internal_write_bitx(0x90B3, 1, 0, 2); //cip
    if (action == 1) {  //GetEncryptorStatus

        rsp_es = dsp_canopus.GetEncryptorStatus(channel, &buf_es);
        if(rsp_es == NULL) {
            goto err;
        } else {
            // sys_msa.internal_write_bit(0x90B3, 7, rsp_es->key_swap_alarm);
            // sys_msa.internal_write_bit(0x90B3, 8, rsp_es->key_lifetime_alarm);
            sys_msa.internal_bits_write(0x90B3, 0b11<<7, rsp_es->key_swap_alarm<<7 | rsp_es->key_lifetime_alarm << 8 );

            sys_msa.internal_write_uint64(buff_start_addr, rsp_es->current_iv_count, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(buff_start_addr+4, rsp_es->key_swap_counter, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(buff_start_addr+8, rsp_es->key_lifetime_counter, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(buff_start_addr+12, rsp_es->good_frames_counter, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(buff_start_addr+16, rsp_es->total_frames_counter, pdBIG_ENDIAN);
            
            goto success;
        }
    } else if (action == 2) {  //GetDecryptorStatus
        rsp_ds = dsp_canopus.GetDecryptorStatus(channel, &buf_ds);
        if(rsp_ds == NULL) {
            goto err;
        } else {
            sys_msa.internal_bits_write(0x90B3, 0b111111<<7, rsp_ds->key_swap_alarm<<7 | rsp_ds->key_lifetime_alarm << 8 | rsp_ds->sequence_failure_alarm<<9 | rsp_ds->spi_failure_alarm<<10 | rsp_ds->authentication_failure_alarm<<11 | rsp_ds->replay_attack_alarm<<12);
            
            sys_msa.internal_write_uint64(buff_start_addr, rsp_ds->current_iv_count, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(buff_start_addr+4, rsp_ds->key_swap_counter, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(buff_start_addr+8, rsp_ds->key_lifetime_counter, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(buff_start_addr+12, rsp_ds->good_frames_counter, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(buff_start_addr+16, rsp_ds->total_frames_counter, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(buff_start_addr+20, rsp_ds->sequence_failure_counter, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(buff_start_addr+24, rsp_ds->spi_failure_counter, pdBIG_ENDIAN);
            sys_msa.internal_write_uint64(buff_start_addr+28, rsp_ds->authentication_failure_counter, pdBIG_ENDIAN);
            goto success;
        }
    }  else if (action == 3) {  //ClearEncryptionReplayAttackAlarm
        if(dsp_canopus.ClearEncryptionReplayAttackAlarm(channel)) {
            goto success;
        } else {
            goto err;
        }
    } else {
        //unsupported action
        goto err;        
    }
err:
    sys_msa.internal_write_bitx(0x90B3, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x90B3, 3, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x90B3, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x90B3, 3, 2, 0); //clear action
    return true;
}

bool cb_90DB(uint16_t val, uint16_t oldVal) {

    uint8_t action = BITS(val, 3, 2);
    uint8_t channel = BITS(val, 5, 4);
    uint8_t signal_type = BITS(val, 11, 8);
    // uint8_t signal_type_stm[4] = {0};

    canopus::IPHI_GetTransceiverMode_rsp_t *rsp, buf;
    canopus::IPHI_GetTransceiverMode_rsp_t *rsp2, buf2;

    if(channel > 4 || signal_type >7 ||(!ec::dsp::dsp_is_ready()) || sys_ddm.is_ZR_Mode()) {
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }

    sys_msa.internal_write_bitx(0x90DB, 1, 0, 2); //cip
    if (action == 1) {  //set config
        if(signal_type == 6 
            || signal_type == 7
            || sys_ddm.ddm_other_inram.signal_type[channel] == 6
            || sys_ddm.ddm_other_inram.signal_type[channel] == 7 ) { //This API does not apply for signal types FLEXO_LITE and 400GE.
            goto err;
        }
        if(dsp_canopus.SetHostDynamicReprovisioning(channel, signal_type)) {
            //refresh transceiverMode regs 
            rsp2 = dsp_canopus.GetTransceiverMode(&buf2);
            if(rsp2 != NULL) {
                for (uint8_t i = 0; i<4; i++) {
                    sys_ddm.ddm_other_inram.signal_type[i] = rsp2->signal_type[i];
                    sys_ddm.ddm_other_inram.line_mapping[i] = rsp2->line_mapping[i];
                }
                init_9003();
                init_9004();
                // API available flag
                sys_ddm.set_host_lane_use_flag();
                sys_ddm.get_PM_Framer_flag(); 
            }
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //get config
        rsp = dsp_canopus.GetTransceiverMode(&buf);
        if(rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bitx(0x90DB, 11, 8, buf.signal_type[channel]);
            goto success;
        }
    } else {
        //unsupported action
        goto err;        
    }
err:
    sys_msa.internal_write_bitx(0x90DB, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x90DB, 3, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x90DB, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x90DB, 3, 2, 0); //clear action
    return true;

}
void init_90E6_90E7() {
    int16_t rxlos_assert = (int16_t)(100.0f * sys_ddm.ddm_other_inram.rxLosAssert); 
    int16_t rxlos_deassert = (int16_t)(100.0f * sys_ddm.ddm_other_inram.rxLosDeassert); 
    sys_msa.internal_write(0x90e6, rxlos_assert);
    sys_msa.internal_write(0x90e7, rxlos_deassert);
}
bool cb_90E6(uint16_t val, uint16_t oldVal) {

    int16_t rxlos_assert = (int16_t)val;
    if(rxlos_assert <= 0) {
        sys_ddm.ddm_other_inram.rxLosAssert = rxlos_assert * 0.01;
        sys_ddm.ddm_other_inram.rxLosDeassert = rxlos_assert * 0.01 + 1;
    }
    init_90E6_90E7();
    return true;

}

bool cb_90E7(uint16_t val, uint16_t oldVal) {

    int16_t rxlos_deassert = (int16_t)val;
    int16_t rxlos_deassert_limit = (int16_t)((sys_ddm.ddm_other_inram.rxLosAssert+ 0.5)*100.0f);
    if(rxlos_deassert <= 0 && rxlos_deassert >= rxlos_deassert_limit ) {
        sys_ddm.ddm_other_inram.rxLosDeassert = rxlos_deassert * 0.01;
    }
    init_90E6_90E7();
    return true;

}

bool cb_90EB(uint16_t val, uint16_t oldVal) {

    uint8_t action = BITS(val, 3, 2);
    uint8_t channel = BITS(val, 6, 4);
    uint8_t map_level = BITS(val, 8, 7);
    uint8_t layer_level = BITS(val, 11, 9);
    uint32_t degraded_threshold = sys_msa.internal_read_uint32(0x90EC, pdBIG_ENDIAN);
    uint8_t accum_good_seconds = sys_msa.internal_read(0x90ee) >> 8;
    uint8_t accum_bad_seconds = sys_msa.internal_read(0x90ee) & 0xff;

    canopus::IPHI_GetOtnOhpSinkDdegThreshold_rsp_t *_rsp, _buf;

    if (!ec::dsp::dsp_is_ready()) {
        goto err;
    }
    if(channel !=4 && sys_ddm.is_ZR_Mode()) { //ZR mode only support x00ge
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    if((channel > 4) || (action > 2)) {
        goto err;
    }
    sys_msa.internal_write_bitx(0x90EB, 1, 0, 2); //cip
    if (action == 1) {  //SetOtnOhpSinkDdegThreshold

        if(dsp_canopus.SetOtnOhpSinkDdegThreshold(channel, map_level, layer_level, degraded_threshold, accum_good_seconds, accum_bad_seconds)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //GetOtnOhpSinkDdegThreshold
        _rsp = dsp_canopus.GetOtnOhpSinkDdegThreshold(channel, map_level, layer_level, &_buf);
        if(_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_uint32(0x90EC, _rsp->degraded_threshold, pdBIG_ENDIAN);
            sys_msa.internal_write(0x90EE, (_rsp ->accum_good_seconds << 8) | _rsp ->accum_bad_seconds);
            goto success;
        }
    } else {
        //unsupported action
        goto err;        
    }
err:
    sys_msa.internal_write_bitx(0x90EB, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x90EB, 3, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x90EB, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x90EB, 3, 2, 0); //clear action
    return true;
}

bool cb_90EF(uint16_t val, uint16_t oldVal) {
    if((val >> 15) & 1) { //Bit 15: RW/SC, Set high to refresh all bits status
        s25fl064.refresh_vga_calib_flag();
    }
    return true;
}

/*0x9200 - 0x9400*/
bool imc_write(uint16_t addr, uint16_t val, uint16_t oldVal) {
    if (!sys_msa.vendorNvrPasswordVerified) {
        return false;
    }
    if((addr >=0x9300) && (addr <=0x93ff)) {
        imc_abc_mcu.write_msa(addr, val);
    }
    return true;    
}
bool cb_9302(uint16_t val, uint16_t oldVal) { 
    return imc_write(0x9302,val,oldVal);
}
bool cb_9303(uint16_t val, uint16_t oldVal) { 
    return imc_write(0x9303,val,oldVal);
}
bool cb_9304(uint16_t val, uint16_t oldVal) { 
    return imc_write(0x9304,val,oldVal);
}
/*0x9600 - 0x9700 */

bool cb_9600(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){
        sys_msa.internal_write(0x9600, oldVal);
        return false;        
    }
    if ((val >> 0 & 1) == 1) { // bit 0 Clear Test Pattern all Register Value
        sys_ddm.clear_TestPattern_buf();
    }
    sys_msa.internal_write(0x9600, 0); //self clear
    return true;
}

#if SEPARATE_PRBS_PCS
// PRBS Test Pattern
bool cb_9601(uint16_t val, uint16_t oldVal) {

    if((val & 0xf) > 11 || !ec::dsp::dsp_is_ready() || sys_ddm.is_ZR_Mode()) {  //Not support 400ZR Mode
        sys_msa.write_command_error(0x9601, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9601, oldVal);
        return false;
    }
    uint8_t framer[4] = {0}; //[A,B,C,D]

    uint8_t enable = (val >> 14) & 1;
    // if(enable ==0 ) {
    //     if(sys_ddm.prbs_pcs_enable == TESTPATTERN_PRBS_ENABLE) {
    //         sys_ddm.prbs_pcs_enable = TESTPATTERN_PCS_PRBS_DISABLE;
    //     }
    // }

    uint8_t keep_incoming_fs = (val >> 13) & 1;
    uint8_t gen_direction[2] = {DSP_PATH_INGRESS, DSP_PATH_EGRESS}; // [INGRESS, EGRESS]
    uint8_t check_direction[2]= {DSP_PATH_INGRESS, DSP_PATH_EGRESS}; // [INGRESS, EGRESS]
    for(uint8_t i =0; i<2; i++) {
        gen_direction[i] = ((val >> 4+i) & 1) ? gen_direction[i]: 0;
        check_direction[i] = ((val >> 6+i) & 1) ? check_direction[i]: 0;
    }
    uint8_t signal_type = (val & 0xf) > 11 ? (oldVal & 0xf): (val & 0xf);    //max: 11, invalid: keep old setting

    // memset(sys_ddm.otu_tpcheck_stat_frm_dir, 0, sizeof(sys_ddm.otu_tpcheck_stat_frm_dir)); // clear config 
    for(int i = 0; i < 4; i++) {
        if((val >> (8+i)) & 1) { //FRAMER SELECTED
            framer[i] = i;
            // //GetOtuTestPatternCheckerStatistics(PRBS)
            // if(1 == enable) {
            //     sys_ddm.prbs_pcs_enable = TESTPATTERN_PRBS_ENABLE;
            //     if(check_direction[0] == DSP_PATH_INGRESS) /*Ingress*/{ 
            //         sys_ddm.otu_tpcheck_stat_frm_dir[i][0] = 1;  //0:Ingress
            //     }
            //     if(check_direction[1] == DSP_PATH_EGRESS) /*Ingress*/{ 
            //         sys_ddm.otu_tpcheck_stat_frm_dir[i][1] = 1;  //1:Egress                
            //     }
            // }

            if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
                for(uint8_t dir=0; dir<2; dir ++) { // [dir=0: INGRESS, dir=1: EGRESS]
                    if(gen_direction[dir] != 0) {
                        dsp_canopus.SetOtuClientTestPatternGeneratorConfig(framer[i],gen_direction[dir],signal_type,keep_incoming_fs,enable);
                        utils::rtos::delay(10); //HAS_DSP_DELAY
                    }
                    if(check_direction[dir] != 0) {
                        dsp_canopus.SetOtuClientTestPatternCheckerConfig(framer[i],check_direction[dir],signal_type,enable);
                        utils::rtos::delay(10); //HAS_DSP_DELAY
                    }
                }
            } else /*DENEB DSP*/{  
                for(uint8_t dir=0; dir<2; dir ++) {
                    if(gen_direction[dir] != 0) {
                        dsp_deneb.SetOtuClientTestPatternGeneratorConfig(framer[i],gen_direction[dir],signal_type,keep_incoming_fs,enable);
                        utils::rtos::delay(10); //HAS_DSP_DELAY
                    }
                    if(check_direction[dir] != 0) {
                        dsp_deneb.SetOtuClientTestPatternCheckerConfig(framer[i],check_direction[dir],signal_type,enable);
                        utils::rtos::delay(10); //HAS_DSP_DELAY
                    }
                }          
            }
        }
    }
    val = (val & (~0xf)) | (signal_type & 0xf);
    sys_msa.internal_write(0x9601, val);
    return true;
}
//PCS Test Pattern
bool cb_9602(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready() || (val & 0xf) > 2) {
        sys_msa.write_command_error(0x9602, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9602, oldVal);
        return false;
    }
    uint8_t framer[5] = {0}; //[A,B,C,D,XGE]

    uint8_t enable = (val >> 14) & 1;
    // if(enable ==0 ) {
    //     if(sys_ddm.prbs_pcs_enable == TESTPATTERN_PCS_ENABLE) {
    //         sys_ddm.prbs_pcs_enable = TESTPATTERN_PCS_PRBS_DISABLE;
    //     }
    // }
    uint8_t gen_direction[2] = {DSP_PATH_INGRESS, DSP_PATH_EGRESS}; // [INGRESS, EGRESS]
    uint8_t check_direction[2]= {DSP_PATH_INGRESS, DSP_PATH_EGRESS}; // [INGRESS, EGRESS]
    for(uint8_t i =0; i<2; i++) {
        gen_direction[i] = ((val >> 4+i) & 1) ? gen_direction[i]: 0;
        check_direction[i] = ((val >> 6+i) & 1) ? check_direction[i]: 0;
    }
    uint8_t signal_type = (val & 0xf) > 2 ? (oldVal & 0xf): (val & 0xf);    //max: 2, invalid: keep old setting

    // memset(sys_ddm.pcs_tpcheck_stat_frm_dir, 0, sizeof(sys_ddm.pcs_tpcheck_stat_frm_dir)); // clear config 
    for(int i = 0; i < 5; i++) {
        if((val >> (8+i)) & 1) { //FRAMER SELECTED
            framer[i] = i;
            // //GetPcsTestPatternCheckerStatistics(PCS)
            // if(1 == enable) {
            //     sys_ddm.prbs_pcs_enable = TESTPATTERN_PCS_ENABLE;
            //     if(check_direction[0] == DSP_PATH_INGRESS ) /*Ingress*/{ 
            //         sys_ddm.pcs_tpcheck_stat_frm_dir[i][0] = 1;  //0:Ingress
            //     }
            //     if(check_direction[1] == DSP_PATH_EGRESS ) /*Egress*/{ 
            //         sys_ddm.pcs_tpcheck_stat_frm_dir[i][1] = 1;  //1:Egress                
            //     }
            // }
            if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
                for(uint8_t dir=0; dir<2; dir ++) { // [dir=0: INGRESS, dir=1: EGRESS]
                    if(gen_direction[dir] != 0) {
                        dsp_canopus.SetPcsTestPatternGeneratorConfig(framer[i],gen_direction[dir],signal_type,enable);
                        utils::rtos::delay(10); //HAS_DSP_DELAY
                    }
                    if(check_direction[dir] != 0) {
                        dsp_canopus.SetPcsTestPatternCheckerConfig(framer[i],check_direction[dir],signal_type,enable);
                        utils::rtos::delay(10); //HAS_DSP_DELAY
                    }
                }
            } else /*DENEB DSP*/{  
                for(uint8_t dir=0; dir<2; dir ++) {
                    if(gen_direction[dir] != 0) {
                        dsp_deneb.SetPcsTestPatternGeneratorConfig(framer[i],gen_direction[dir],signal_type,enable);
                        utils::rtos::delay(10); //HAS_DSP_DELAY
                    }
                    if(check_direction[dir] != 0) {
                        dsp_deneb.SetPcsTestPatternCheckerConfig(framer[i],check_direction[dir],signal_type,enable);
                        utils::rtos::delay(10); //HAS_DSP_DELAY
                    }
                }          
            }
        }
    }
    val = (val & (~0xf)) | (signal_type & 0xf);
    sys_msa.internal_write(0x9602, val);
    return true;
}
#else
// PRBS Test Pattern
bool cb_9601(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready() || sys_ddm.is_ZR_Mode()){  //Not support 400ZR Mode
        sys_msa.internal_write(0x9601, oldVal);
        return false;        
    }
    // if(val == oldVal) return true;

    if((val & 0xf) > 11) {
        sys_msa.write_command_error(0x9601, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9601, oldVal);
        return false;
    }
    uint8_t framer[4] = {0}; //[A,B,C,D]

    uint8_t enable = (val >> 14) & 1;
    if(enable ==0 ) {
        if(sys_ddm.prbs_pcs_enable == TESTPATTERN_PRBS_ENABLE) {
            sys_ddm.prbs_pcs_enable = TESTPATTERN_PCS_PRBS_DISABLE;
        }
    }

    uint8_t keep_incoming_fs = (val >> 13) & 1;
    uint8_t gen_direction[2] = {DSP_PATH_INGRESS, DSP_PATH_EGRESS}; // [INGRESS, EGRESS]
    uint8_t check_direction[2]= {DSP_PATH_INGRESS, DSP_PATH_EGRESS}; // [INGRESS, EGRESS]
    for(uint8_t i =0; i<2; i++) {
        gen_direction[i] = ((val >> 4+i) & 1) ? gen_direction[i]: 0;
        check_direction[i] = ((val >> 6+i) & 1) ? check_direction[i]: 0;
    }
    uint8_t signal_type = (val & 0xf) > 11 ? (oldVal & 0xf): (val & 0xf);    //max: 11, invalid: keep old setting

    memset(sys_ddm.otu_tpcheck_stat_frm_dir, 0, sizeof(sys_ddm.otu_tpcheck_stat_frm_dir)); // clear config 
    for(int i = 0; i < 4; i++) {
        if((val >> (8+i)) & 1) { //FRAMER SELECTED
            framer[i] = i;
            //GetOtuTestPatternCheckerStatistics(PRBS)
            if(1 == enable) {
                sys_ddm.prbs_pcs_enable = TESTPATTERN_PRBS_ENABLE;
                if(check_direction[0] == DSP_PATH_INGRESS) /*Ingress*/{ 
                    sys_ddm.otu_tpcheck_stat_frm_dir[i][0] = 1;  //0:Ingress
                }
                if(check_direction[1] == DSP_PATH_EGRESS) /*Ingress*/{ 
                    sys_ddm.otu_tpcheck_stat_frm_dir[i][1] = 1;  //1:Egress                
                }
            }

            if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
                for(uint8_t dir=0; dir<2; dir ++) { // [dir=0: INGRESS, dir=1: EGRESS]
                    if(gen_direction[dir] != 0) {
                        dsp_canopus.SetOtuClientTestPatternGeneratorConfig(framer[i],gen_direction[dir],signal_type,keep_incoming_fs,enable);
                        utils::rtos::delay(10); //HAS_DSP_DELAY
                    }
                    if(check_direction[dir] != 0) {
                        dsp_canopus.SetOtuClientTestPatternCheckerConfig(framer[i],check_direction[dir],signal_type,enable);
                        utils::rtos::delay(10); //HAS_DSP_DELAY
                    }
                }
            } else /*DENEB DSP*/{  
                for(uint8_t dir=0; dir<2; dir ++) {
                    if(gen_direction[dir] != 0) {
                        dsp_deneb.SetOtuClientTestPatternGeneratorConfig(framer[i],gen_direction[dir],signal_type,keep_incoming_fs,enable);
                        utils::rtos::delay(10); //HAS_DSP_DELAY
                    }
                    if(check_direction[dir] != 0) {
                        dsp_deneb.SetOtuClientTestPatternCheckerConfig(framer[i],check_direction[dir],signal_type,enable);
                        utils::rtos::delay(10); //HAS_DSP_DELAY
                    }
                }          
            }
        }
    }
    val = (val & (~0xf)) | (signal_type & 0xf);
    sys_msa.internal_write(0x9601, val);
    return true;
}
//PCS Test Pattern
bool cb_9602(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){ 
        sys_msa.internal_write(0x9602, oldVal);
        return false;        
    }

    // if(val == oldVal) return true;

    if((val & 0xf) > 2) {
        sys_msa.write_command_error(0x9602, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9602, oldVal);
        return false;
    }
    uint8_t framer[5] = {0}; //[A,B,C,D,XGE]

    uint8_t enable = (val >> 14) & 1;
    if(enable ==0 ) {
        if(sys_ddm.prbs_pcs_enable == TESTPATTERN_PCS_ENABLE) {
            sys_ddm.prbs_pcs_enable = TESTPATTERN_PCS_PRBS_DISABLE;
        }
    }
    // uint8_t keep_incoming_fs = (val >> 13) & 1;
    uint8_t gen_direction[2] = {DSP_PATH_INGRESS, DSP_PATH_EGRESS}; // [INGRESS, EGRESS]
    uint8_t check_direction[2]= {DSP_PATH_INGRESS, DSP_PATH_EGRESS}; // [INGRESS, EGRESS]
    for(uint8_t i =0; i<2; i++) {
        gen_direction[i] = ((val >> 4+i) & 1) ? gen_direction[i]: 0;
        check_direction[i] = ((val >> 6+i) & 1) ? check_direction[i]: 0;
    }
    uint8_t signal_type = (val & 0xf) > 2 ? (oldVal & 0xf): (val & 0xf);    //max: 2, invalid: keep old setting

    memset(sys_ddm.pcs_tpcheck_stat_frm_dir, 0, sizeof(sys_ddm.pcs_tpcheck_stat_frm_dir)); // clear config 
    for(int i = 0; i < 5; i++) {
        if((val >> (8+i)) & 1) { //FRAMER SELECTED
            framer[i] = i;
            //GetPcsTestPatternCheckerStatistics(PCS)
            if(1 == enable) {
                sys_ddm.prbs_pcs_enable = TESTPATTERN_PCS_ENABLE;
                if(check_direction[0] == DSP_PATH_INGRESS ) /*Ingress*/{ 
                    sys_ddm.pcs_tpcheck_stat_frm_dir[i][0] = 1;  //0:Ingress
                }
                if(check_direction[1] == DSP_PATH_EGRESS ) /*Egress*/{ 
                    sys_ddm.pcs_tpcheck_stat_frm_dir[i][1] = 1;  //1:Egress                
                }
            }
            if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
                for(uint8_t dir=0; dir<2; dir ++) { // [dir=0: INGRESS, dir=1: EGRESS]
                    if(gen_direction[dir] != 0) {
                        dsp_canopus.SetPcsTestPatternGeneratorConfig(framer[i],gen_direction[dir],signal_type,enable);
                        utils::rtos::delay(10); //HAS_DSP_DELAY
                    }
                    if(check_direction[dir] != 0) {
                        dsp_canopus.SetPcsTestPatternCheckerConfig(framer[i],check_direction[dir],signal_type,enable);
                        utils::rtos::delay(10); //HAS_DSP_DELAY
                    }
                }
            } else /*DENEB DSP*/{  
                for(uint8_t dir=0; dir<2; dir ++) {
                    if(gen_direction[dir] != 0) {
                        dsp_deneb.SetPcsTestPatternGeneratorConfig(framer[i],gen_direction[dir],signal_type,enable);
                        utils::rtos::delay(10); //HAS_DSP_DELAY
                    }
                    if(check_direction[dir] != 0) {
                        dsp_deneb.SetPcsTestPatternCheckerConfig(framer[i],check_direction[dir],signal_type,enable);
                        utils::rtos::delay(10); //HAS_DSP_DELAY
                    }
                }          
            }
        }
    }
    val = (val & (~0xf)) | (signal_type & 0xf);
    sys_msa.internal_write(0x9602, val);
    return true;
}
#endif


bool cb_9603(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){
        sys_msa.internal_write(0x9603, oldVal);
        return false;        
    }
    // if(val == oldVal) return true;
    if((val & 0xf) > 6) {
        sys_msa.write_command_error(0x9603, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9603, oldVal);
        return false;
    }
    uint8_t enable_checker = (val >> 5) & 1;
    uint8_t enable_gen = (val >> 4) & 1;
    uint8_t signal_type = (val & 0xf) > 6 ? (oldVal & 0xf): (val & 0xf);   //max: 6, invalid: keep old setting
    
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
    val = (val & (~0xf)) | (signal_type & 0xf);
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

    // if(val == oldVal) return true;
    if((val & 0xf) > 6) {
        sys_msa.write_command_error(0x9604, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9604, oldVal);
        return false;
    }
    uint8_t enable_checker = (val >> 5) & 1;
    uint8_t enable_gen = (val >> 4) & 1;
    uint8_t signal_type = (val & 0xf) > 6 ? (oldVal & 0xf): (val & 0xf);   //max: 6, invalid: keep old setting

    dsp_deneb.SetCoreOfecTestPatternGeneratorConfig(signal_type,enable_gen);
    utils::rtos::delay(10); //HAS_DSP_DELAY
    dsp_deneb.SetCoreOfecTestPatternCheckerConfig(signal_type,enable_checker);
    utils::rtos::delay(10); //HAS_DSP_DELAY            

    if (1 == enable_gen && 1 == enable_checker ) {
        sys_ddm.core_ofec_enable = true;
    } else {
        sys_ddm.core_ofec_enable = false; //clear flag
    }
    val = (val & (~0xf)) | (signal_type & 0xf);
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

    // if(val == oldVal) return true;
    if((val & 0xf) > 6) {
        sys_msa.write_command_error(0x9607, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9607, oldVal);
        return false;
    }    
    uint8_t enable_checker = (val >> 5) & 1;
    uint8_t enable_gen = (val >> 4) & 1;
    uint32_t prbs_seed = sys_msa.internal_read_uint32(0x9605, pdBIG_ENDIAN);
    uint8_t signal_type = (val & 0xf) > 6 ? (oldVal & 0xf): (val & 0xf);   //max: 6, invalid: keep old setting

    dsp_deneb.SetLineOfecFramedTestPatternGeneratorConfig(signal_type, prbs_seed, enable_gen);
    utils::rtos::delay(10); //HAS_DSP_DELAY
    dsp_deneb.SetLineOfecFramedTestPatternCheckerConfig(signal_type, enable_checker);
    utils::rtos::delay(10); //HAS_DSP_DELAY            

    if (1 == enable_gen && 1 == enable_checker ) {
        sys_ddm.line_ofec_enable = true;
    } else {
        sys_ddm.line_ofec_enable = false; //clear flag
    }
    val = (val & (~0xf)) | (signal_type & 0xf);
    sys_msa.internal_write(0x9607, val);
    return true; 
}

bool cb_9608(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready() || sys_ddm.is_ZR_Mode()){  //Not support 400ZR Mode
        sys_msa.internal_write(0x9608, oldVal);
        return false;        
    }
    // if(val == oldVal) return true;
    if((val & 0xf) > 9) {
        sys_msa.write_command_error(0x9608, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0x9608, oldVal);
        return false;
    } 
    uint8_t dual[4];
    uint8_t enable_checker = (val >> 9) & 1;
    uint8_t enable_gen = (val >> 8) & 1;
    uint8_t prbs_type = (val & 0xf) > 9 ? (oldVal & 0xf): (val & 0xf);   //max: 9, invalid: keep old setting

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
            sys_ddm.host_ufrm_enable = (1 == enable_checker );         //(1 == enable_gen && 1 == enable_checker )  
        }
    }
    val = (val & (~0xf)) | (prbs_type & 0xf);
    sys_msa.internal_write(0x9608, val);
    return true;   
}

bool cb_9609(uint16_t val, uint16_t oldVal) {
    if(val > 7) return false; //max: 7, invalid: keep old setting
    sys_ddm.host_ufrm_tpcheck_stat_hostlane_sel = val;

    sys_msa.internal_write(0x9609, val);
    return true;  
}
 
bool cb_960A(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){
        sys_msa.internal_write(0x960A, oldVal);
        return false;        
    }
    if((val & 0xff) > 7) { //max: 7, invalid: keep old setting
        app::msa::MSA::write_command_error(0x960A, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_OUT_OF_RANGE, true);
        sys_msa.internal_write(0x960A, oldVal);
        return false;
    }
    uint8_t conn_lane = val & 0b111;
    uint8_t dsp_lane = sys_ddm.host_egress_con2dsp[conn_lane];   
    for (int i =0; i<8; i++) { //dsp lane
        // GetHostEgressLaneStatus
        sys_ddm.host_egress_lane_stat_hostlane[i] = i==dsp_lane? 1:0;
        // GetHostRxStatus
        sys_ddm.host_rx_stat_hostlane[i] = i==dsp_lane? 1:0;
        // GetHostPulseResponse
        sys_ddm.host_pulse_resp_hostlane[i] = i==dsp_lane? 1:0;
    }
    //RelinkHostEgress all the lane
    if((val>>8) & 1) {
        for (int i =0; i<8; i++) {
            dsp_canopus.RelinkHostEgress(i);
            utils::rtos::delay(DSP_DELAY_MS);
        }
    }
    //refresh regs
    if((val>>9) & 1){
        sys_ddm.GetHostEgressLaneStatus(); //cb
        utils::rtos::delay(DSP_DELAY_MS);
        sys_ddm.GetHostRxStatus(); //cb
        utils::rtos::delay(DSP_DELAY_MS);
        sys_ddm.GetHostPulseResponse(); //cb
        utils::rtos::delay(DSP_DELAY_MS);
    }
    sys_msa.internal_write(0x960A, val & 0b111); //clear bit 15-7
    return true;
}
 
bool cb_9610(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){
        sys_msa.internal_write(0x9610, oldVal);
        return false;        
    }
    // if(val == oldVal) return true;
    if ((val & 0xf) > 7) {
        app::msa::MSA::write_command_error(0x9610, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_OUT_OF_RANGE, true);
        sys_msa.internal_write(0x9610, oldVal);
        return false;
    }
    uint8_t lane = val & 0b111; //connector lane
    uint8_t dsp_lane = sys_ddm.host_ingress_con2dsp[lane];
    if ((val >> 8) == 1) /*Read*/{
        if (ec::dsp::dsp_is_ready()) {
            if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
                canopus::IPHI_GetHostIngressFilterCoefficients_rsp_t *rsp,_buff;
                rsp = dsp_canopus.GetHostIngressFilterCoefficients(dsp_lane, &_buff);
                if(rsp != NULL) {
                    sys_msa.internal_write(0x960B, rsp->coefficients[0]);
                    sys_msa.internal_write(0x960C, rsp->coefficients[1]);
                    sys_msa.internal_write(0x960D, rsp->coefficients[2]);
                    sys_msa.internal_write(0x960E, rsp->low_eye);
                    sys_msa.internal_write(0x960F, rsp->high_eye);
                }
            } else /*DENEB DSP*/{
                deneb::IPHI_GetHostIngressFilterCoefficients_rsp_t *rsp,_buff;
                rsp = dsp_deneb.GetHostIngressFilterCoefficients(dsp_lane, &_buff);
                if(rsp != NULL) {
                    sys_msa.internal_write(0x960B, rsp->coefficients[0]);
                    sys_msa.internal_write(0x960C, rsp->coefficients[1]);
                    sys_msa.internal_write(0x960D, rsp->coefficients[2]);
                    sys_msa.internal_write(0x960E, rsp->low_eye);
                    sys_msa.internal_write(0x960F, rsp->high_eye);
                }
            } 
        } else {
            sys_msa.internal_write(0x960B, sys_ddm.host_ingress_filter_coefficients[dsp_lane][0]);
            sys_msa.internal_write(0x960C, sys_ddm.host_ingress_filter_coefficients[dsp_lane][1]);
            sys_msa.internal_write(0x960D, sys_ddm.host_ingress_filter_coefficients[dsp_lane][2]);
            sys_msa.internal_write(0x960E, sys_ddm.low_eye);
            sys_msa.internal_write(0x960F, sys_ddm.high_eye);
        }
    } else if ((val >> 8) == 0) /*Write*/{
        #if 1
        //refresh global params
        sys_ddm.host_ingress_filter_coefficients[dsp_lane][0] = sys_msa.internal_read(0x960B);
        sys_ddm.host_ingress_filter_coefficients[dsp_lane][1] = sys_msa.internal_read(0x960C);
        sys_ddm.host_ingress_filter_coefficients[dsp_lane][2] = sys_msa.internal_read(0x960D);
        sys_ddm.low_eye = sys_msa.internal_read(0x960E);
        sys_ddm.high_eye = sys_msa.internal_read(0x960F);
        if (ec::dsp::dsp_is_ready()) {
            if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
                dsp_canopus.SetHostIngressFilterCoefficients(dsp_lane, sys_ddm.host_ingress_filter_coefficients[dsp_lane], sys_ddm.low_eye, sys_ddm.high_eye);
            } else /*DENEB DSP*/{
                dsp_deneb.SetHostIngressFilterCoefficients(dsp_lane, sys_ddm.host_ingress_filter_coefficients[dsp_lane], sys_ddm.low_eye, sys_ddm.high_eye);
            }
        }
        ////refresh config params
        if(CANOPUS_IPHI_HOST_MODULATION_HM_NRZ == sys_ddm.ddm_other_inram.host_modulation){
            sys_ddm.ddm_common_inram.nrz_low_eye = sys_ddm.low_eye;
            sys_ddm.ddm_common_inram.nrz_high_eye = sys_ddm.high_eye;
            for (uint8_t i=0; i<3; i++) {
                sys_ddm.ddm_common_inram.nrz_host_ingress_filter_coefficients[dsp_lane][i] = sys_ddm.host_ingress_filter_coefficients[dsp_lane][i]; 
            }
        } else {
            sys_ddm.ddm_common_inram.pam4_low_eye = sys_ddm.low_eye;
            sys_ddm.ddm_common_inram.pam4_high_eye = sys_ddm.high_eye;
            for (uint8_t i=0; i<3; i++) {
                sys_ddm.ddm_common_inram.pam4_host_ingress_filter_coefficients[dsp_lane][i] = sys_ddm.host_ingress_filter_coefficients[dsp_lane][i]; 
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
        high_eye = sys_msa.internal_read(0x960F);
        if (ec::dsp::dsp_is_ready()) {
            if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
                dsp_canopus.SetHostIngressFilterCoefficients(lane, coefficients[lane], low_eye, high_eye);
            } else /*DENEB DSP*/{
                dsp_deneb.SetHostIngressFilterCoefficients(lane, coefficients[lane], low_eye, high_eye);
            }
        }
        #endif    
    }
    sys_msa.internal_write(0x9610, val & 0xff); //clear bit 15-8
    return true;
}


bool cb_9611(uint16_t val, uint16_t oldVal) {
    if(!ec::dsp::dsp_is_ready()){
        sys_msa.internal_write(0x9611, oldVal);
        return false;        
    }
    // if(val == oldVal) return true;
    if (val & 1) {
        if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{ 
            canopus::IPHI_GetDisruptionTime_rsp_t _buf, *rsp1; 
            rsp1 = dsp_canopus.GetDisruptionTime(&_buf);
            if (rsp1 != NULL) {
                sys_msa.internal_write_uint32(0x9699, rsp1->disruption_time_us, pdBIG_ENDIAN);  
            }
        } else /*DENEB DSP*/{ 
            //deneb no such api
        } 
    }
    sys_msa.internal_write(0x9611, 0); // self clear
    return true;
}
#if SEPARATE_PRBS_PCS
bool cb_9612(uint16_t val, uint16_t oldVal) {

    uint8_t action = BITS(val, 4, 2);
    uint8_t channel = BITS(val, 7, 5);
    uint8_t dir_idx = (val>> 8)&0b1;
    uint8_t enable = (val>> 9)&0b1;
    uint8_t signal_type = BITS(val, 15, 12);
   
    canopus::IPHI_GetOtuClientTestPatternGeneratorConfig_rsp_t* otu_gen_rsp, otu_gen_buf;
    canopus::IPHI_GetOtuClientTestPatternCheckerConfig_rsp_t * otu_chk_rsp, otu_chk_buf;

    if(channel >3 || action > 4 || (!ec::dsp::dsp_is_ready()) || sys_ddm.is_ZR_Mode()) {
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    sys_msa.internal_write_bitx(0x9612, 1, 0, 2); //cip
    if(action == 1) { //SetOtuClientTestPatternGeneratorConfig
        
        if(dsp_canopus.SetOtuClientTestPatternGeneratorConfig(channel, app::ddm::C_Idx2Dir[dir_idx], signal_type, 0, enable)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //GetOtuClientTestPatternGeneratorConfig
        otu_gen_rsp = dsp_canopus.GetOtuClientTestPatternGeneratorConfig(channel, app::ddm::C_Idx2Dir[dir_idx], &otu_gen_buf);
        if(otu_gen_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bitx(0x9612, 15, 12, otu_gen_rsp->signal_type);
            sys_msa.internal_write_bit(0x9612, 9, otu_gen_rsp->enable);
            goto success;
        }
    }else if(action == 3) { //SetOtuClientTestPatternCheckerConfig
        
        if(dsp_canopus.SetOtuClientTestPatternCheckerConfig(channel, app::ddm::C_Idx2Dir[dir_idx], signal_type, enable)) {           
            goto success;
        } else {
            goto err;
        }
    } else if (action == 4) {  //GetOtuClientTestPatternCheckerConfig
        otu_chk_rsp = dsp_canopus.GetOtuClientTestPatternCheckerConfig(channel, app::ddm::C_Idx2Dir[dir_idx], &otu_chk_buf);
        if(otu_chk_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bitx(0x9612, 15, 12, otu_chk_rsp->signal_type);
            sys_msa.internal_write_bit(0x9612, 9, otu_chk_rsp->enable);
            goto success;
        }
    } else {
        goto err;
    }
err:
    sys_msa.internal_write_bitx(0x9612, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x9612, 4, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x9612, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x9612, 4, 2, 0); //clear action
    return true;
}

bool cb_9613(uint16_t val, uint16_t oldVal) {

    uint8_t action = BITS(val, 4, 2);
    uint8_t channel = BITS(val, 7, 5);
    uint8_t dir_idx = (val>> 8)&0b1;
    uint8_t enable = (val>> 9)&0b1;
    uint8_t signal_type = BITS(val, 15, 12);
   
    canopus::IPHI_GetPcsTestPatternGeneratorConfig_rsp_t* pcs_gen_rsp, pcs_gen_buf;
    canopus::IPHI_GetPcsTestPatternCheckerConfig_rsp_t * pcs_chk_rsp, pcs_chk_buf;

    if(channel >4 || action > 4 || (!ec::dsp::dsp_is_ready())) {
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    sys_msa.internal_write_bitx(0x9613, 1, 0, 2); //cip
    if(action == 1) { //SetPcsTestPatternGeneratorConfig
        
        if(dsp_canopus.SetPcsTestPatternGeneratorConfig(channel, app::ddm::C_Idx2Dir[dir_idx], signal_type, enable)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //GetPcsTestPatternGeneratorConfig
        pcs_gen_rsp = dsp_canopus.GetPcsTestPatternGeneratorConfig(channel, app::ddm::C_Idx2Dir[dir_idx], &pcs_gen_buf);
        if(pcs_gen_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bitx(0x9613, 15, 12, pcs_gen_rsp->pcs_signal_type);
            sys_msa.internal_write_bit(0x9613, 9, pcs_gen_rsp->enable);
            goto success;
        }
    }else if(action == 3) { //SetPcsTestPatternCheckerConfig
        
        if(dsp_canopus.SetPcsTestPatternCheckerConfig(channel, app::ddm::C_Idx2Dir[dir_idx], signal_type, enable)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 4) {  //GetPcsTestPatternCheckerConfig
        pcs_chk_rsp = dsp_canopus.GetPcsTestPatternCheckerConfig(channel, app::ddm::C_Idx2Dir[dir_idx], &pcs_chk_buf);
        if(pcs_chk_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bitx(0x9613, 15, 12, pcs_chk_rsp->pcs_signal_type);
            sys_msa.internal_write_bit(0x9613, 9, pcs_chk_rsp->enable);
            goto success;
        }
    } else {
        goto err;
    }
err:
    sys_msa.internal_write_bitx(0x9613, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x9613, 4, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x9613, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x9613, 4, 2, 0); //clear action
    return true;
}
#else
bool all_framer_PrbsChecker_disabled() {
    canopus::IPHI_GetOtuClientTestPatternCheckerConfig_rsp_t * otu_chk_rsp, otu_chk_buf;
    bool all_framer_disabled = true;
    for(uint8_t channel_id = 0; channel_id<4; channel_id ++) {
        otu_chk_rsp = dsp_canopus.GetOtuClientTestPatternCheckerConfig(channel_id, app::ddm::C_Idx2Dir[0], &otu_chk_buf);
        if (1 == otu_chk_rsp ->enable && NULL != otu_chk_rsp) {
            all_framer_disabled = false;
            break;
        }
        otu_chk_rsp = dsp_canopus.GetOtuClientTestPatternCheckerConfig(channel_id, app::ddm::C_Idx2Dir[1], &otu_chk_buf);
        if (1 == otu_chk_rsp ->enable && NULL != otu_chk_rsp) {
            all_framer_disabled = false;
            break;
        }
    }
    return all_framer_disabled;
}

bool all_framer_PcsChecker_disabled() {
    canopus::IPHI_GetPcsTestPatternCheckerConfig_rsp_t * pcs_chk_rsp, pcs_chk_buf;
    bool all_framer_disabled = true;
    for(uint8_t channel_id = 0; channel_id<4; channel_id ++) {
        pcs_chk_rsp = dsp_canopus.GetPcsTestPatternCheckerConfig(channel_id, app::ddm::C_Idx2Dir[0], &pcs_chk_buf);
        if (1 == pcs_chk_rsp ->enable && NULL != pcs_chk_rsp) {
            all_framer_disabled = false;
            break;
        }
        pcs_chk_rsp = dsp_canopus.GetPcsTestPatternCheckerConfig(channel_id, app::ddm::C_Idx2Dir[1], &pcs_chk_buf);
        if (1 == pcs_chk_rsp ->enable && NULL != pcs_chk_rsp) {
            all_framer_disabled = false;
            break;
        }
    }
    return all_framer_disabled;
}

bool cb_9612(uint16_t val, uint16_t oldVal) {
    // if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready() ) { 
    //     app::msa::MSA::write_command_error(0x9612, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    //     sys_msa.internal_write(0x9612, oldVal);
    //     return false;
    // }

    uint8_t action = BITS(val, 4, 2);
    uint8_t channel = BITS(val, 7, 5);
    uint8_t dir_idx = (val>> 8)&0b1;
    uint8_t enable = (val>> 9)&0b1;
    uint8_t signal_type = BITS(val, 15, 12);
   
    canopus::IPHI_GetOtuClientTestPatternGeneratorConfig_rsp_t* otu_gen_rsp, otu_gen_buf;
    canopus::IPHI_GetOtuClientTestPatternCheckerConfig_rsp_t * otu_chk_rsp, otu_chk_buf;

    if(channel >3 || action > 4 || (!ec::dsp::dsp_is_ready()) ) {
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    sys_msa.internal_write_bitx(0x9612, 1, 0, 2); //cip
    if(action == 1) { //SetOtuClientTestPatternGeneratorConfig
        
        if(dsp_canopus.SetOtuClientTestPatternGeneratorConfig(channel, app::ddm::C_Idx2Dir[dir_idx], signal_type, 0, enable)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //GetOtuClientTestPatternGeneratorConfig
        otu_gen_rsp = dsp_canopus.GetOtuClientTestPatternGeneratorConfig(channel, app::ddm::C_Idx2Dir[dir_idx], &otu_gen_buf);
        if(otu_gen_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bitx(0x9612, 15, 12, otu_gen_rsp->signal_type);
            sys_msa.internal_write_bit(0x9612, 9, otu_gen_rsp->enable);
            goto success;
        }
    }else if(action == 3) { //SetOtuClientTestPatternCheckerConfig
        
        if(dsp_canopus.SetOtuClientTestPatternCheckerConfig(channel, app::ddm::C_Idx2Dir[dir_idx], signal_type, enable)) {
            
            if(1 == enable) {
                sys_ddm.prbs_pcs_enable = TESTPATTERN_PRBS_ENABLE;
                sys_ddm.pcs_tpcheck_stat_frm_dir[channel][dir_idx] = 1;  
            } else {
                if(sys_ddm.prbs_pcs_enable == TESTPATTERN_PRBS_ENABLE){
                    if(all_framer_PrbsChecker_disabled()) {
                        sys_ddm.prbs_pcs_enable = TESTPATTERN_PCS_PRBS_DISABLE;
                    }
                }
                sys_ddm.pcs_tpcheck_stat_frm_dir[channel][dir_idx] = 0;     
            }
            goto success;
        } else {
            goto err;
        }
    } else if (action == 4) {  //GetOtuClientTestPatternCheckerConfig
        otu_chk_rsp = dsp_canopus.GetOtuClientTestPatternCheckerConfig(channel, app::ddm::C_Idx2Dir[dir_idx], &otu_chk_buf);
        if(otu_chk_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bitx(0x9612, 15, 12, otu_chk_rsp->signal_type);
            sys_msa.internal_write_bit(0x9612, 9, otu_chk_rsp->enable);
            goto success;
        }
    } else {
        goto err;
    }
err:
    sys_msa.internal_write_bitx(0x9612, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x9612, 4, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x9612, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x9612, 4, 2, 0); //clear action
    return true;
}

bool cb_9613(uint16_t val, uint16_t oldVal) {
    // if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready() ) { 
    //     app::msa::MSA::write_command_error(0x9613, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
    //     sys_msa.internal_write(0x9613, oldVal);
    //     return false;
    // }

    uint8_t action = BITS(val, 4, 2);
    uint8_t channel = BITS(val, 7, 5);
    uint8_t dir_idx = (val>> 8)&0b1;
    uint8_t enable = (val>> 9)&0b1;
    uint8_t signal_type = BITS(val, 15, 12);
   
    canopus::IPHI_GetPcsTestPatternGeneratorConfig_rsp_t* pcs_gen_rsp, pcs_gen_buf;
    canopus::IPHI_GetPcsTestPatternCheckerConfig_rsp_t * pcs_chk_rsp, pcs_chk_buf;

    if(channel >4 || action > 4 || (!ec::dsp::dsp_is_ready())) {
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    sys_msa.internal_write_bitx(0x9613, 1, 0, 2); //cip
    if(action == 1) { //SetPcsTestPatternGeneratorConfig
        
        if(dsp_canopus.SetPcsTestPatternGeneratorConfig(channel, app::ddm::C_Idx2Dir[dir_idx], signal_type, enable)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //GetPcsTestPatternGeneratorConfig
        pcs_gen_rsp = dsp_canopus.GetPcsTestPatternGeneratorConfig(channel, app::ddm::C_Idx2Dir[dir_idx], &pcs_gen_buf);
        if(pcs_gen_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bitx(0x9613, 15, 12, pcs_gen_rsp->pcs_signal_type);
            sys_msa.internal_write_bit(0x9613, 9, pcs_gen_rsp->enable);
            goto success;
        }
    }else if(action == 3) { //SetPcsTestPatternCheckerConfig
        
        if(dsp_canopus.SetPcsTestPatternCheckerConfig(channel, app::ddm::C_Idx2Dir[dir_idx], signal_type, enable)) {
            if(1 == enable) {
                sys_ddm.prbs_pcs_enable = TESTPATTERN_PCS_ENABLE;
                sys_ddm.pcs_tpcheck_stat_frm_dir[channel][dir_idx] = 1;  
            } else {
                if(sys_ddm.prbs_pcs_enable == TESTPATTERN_PCS_ENABLE){
                    if(all_framer_PcsChecker_disabled()) {
                        sys_ddm.prbs_pcs_enable = TESTPATTERN_PCS_PRBS_DISABLE;
                    }
                }
                sys_ddm.pcs_tpcheck_stat_frm_dir[channel][dir_idx] = 0;     
            }
            goto success;
        } else {
            goto err;
        }
    } else if (action == 4) {  //GetPcsTestPatternCheckerConfig
        pcs_chk_rsp = dsp_canopus.GetPcsTestPatternCheckerConfig(channel, app::ddm::C_Idx2Dir[dir_idx], &pcs_chk_buf);
        if(pcs_chk_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bitx(0x9613, 15, 12, pcs_chk_rsp->pcs_signal_type);
            sys_msa.internal_write_bit(0x9613, 9, pcs_chk_rsp->enable);
            goto success;
        }
    } else {
        goto err;
    }
err:
    sys_msa.internal_write_bitx(0x9613, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x9613, 4, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x9613, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x9613, 4, 2, 0); //clear action
    return true;
}
#endif

bool cb_9614(uint16_t val, uint16_t oldVal) {

    uint8_t action = BITS(val, 4, 2);
    uint8_t dual = BITS(val, 7, 5);
    uint8_t enable = (val>> 9)&0b1;
    uint8_t signal_type = BITS(val, 15, 12);
   
    canopus::IPHI_GetHostUnframedTestPatternGeneratorConfig_rsp_t* unframer_gen_rsp, unframer_gen_buf;
    canopus::IPHI_GetHostUnframedTestPatternCheckerConfig_rsp_t * unframer_chk_rsp, unframer_chk_buf;

    if(dual >3 || action > 5 || (!ec::dsp::dsp_is_ready())) {
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    sys_msa.internal_write_bitx(0x9614, 1, 0, 2); //cip
    if(action == 1) { //SetHostUnframedTestPatternGeneratorConfig
        
        if(dsp_canopus.SetHostUnframedTestPatternGeneratorConfig(dual, signal_type, signal_type, enable)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //GetHostUnframedTestPatternGeneratorConfig
        unframer_gen_rsp = dsp_canopus.GetHostUnframedTestPatternGeneratorConfig(dual, &unframer_gen_buf);
        if(unframer_gen_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bitx(0x9614, 15, 12, unframer_gen_rsp->prbs_type_1); //type1 == type2
            sys_msa.internal_write_bit(0x9614, 9, unframer_gen_rsp->enable);
            goto success;
        }
    }else if(action == 3) { //SetHostUnframedTestPatternCheckerConfig
        
        if(dsp_canopus.SetHostUnframedTestPatternCheckerConfig(dual, signal_type, signal_type, enable)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 4) {  //GetHostUnframedTestPatternCheckerConfig
        unframer_chk_rsp = dsp_canopus.GetHostUnframedTestPatternCheckerConfig(dual, &unframer_chk_buf);
        if(unframer_chk_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bitx(0x9614, 15, 12, unframer_chk_rsp->prbs_type_1);
            sys_msa.internal_write_bit(0x9614, 9, unframer_chk_rsp->enable);
            goto success;
        }
    } else {
        goto err;
    }
err:
    sys_msa.internal_write_bitx(0x9614, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x9614, 4, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x9614, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x9614, 4, 2, 0); //clear action
    return true;
}

bool cb_9615(uint16_t val, uint16_t oldVal) {

    uint8_t action = BITS(val, 4, 2);
    uint8_t channel = BITS(val, 7, 5);
    uint8_t enable = (val>> 8)&0b1;
    uint8_t signal_type = BITS(val, 15, 9);
   
    canopus::IPHI_GetOtuServerTestPatternGeneratorConfig_rsp_t* gen_rsp, gen_buf;
    canopus::IPHI_GetOtuServerTestPatternCheckerConfig_rsp_t * chk_rsp, chk_buf;

    if(channel >4 || action > 5 ||(!ec::dsp::dsp_is_ready())) {
        goto err;
    }
    if (action == 0) {//idle
        return true;
    }
    sys_msa.internal_write_bitx(0x9615, 1, 0, 2); //cip
    if(action == 1) { //SetOtuServerTestPatternGeneratorConfig
        
        if(dsp_canopus.SetOtuServerTestPatternGeneratorConfig(channel, signal_type, enable)) {
            goto success;
        } else {
            goto err;
        }
    } else if (action == 2) {  //GetOtuServerTestPatternGeneratorConfig
        gen_rsp = dsp_canopus.GetOtuServerTestPatternGeneratorConfig(channel, &gen_buf);
        if(gen_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bitx(0x9615, 15, 9, gen_rsp->signal_type); //type1 == type2
            sys_msa.internal_write_bit(0x9615, 8, gen_rsp->enable);
            goto success;
        }
    }else if(action == 3) { //SetOtuServerTestPatternCheckerConfig
        
        if(dsp_canopus.SetOtuServerTestPatternCheckerConfig(channel, signal_type, enable)) {
            #if !SEPARATE_PRBS_PCS
            //GetOtuTestPatternCheckerStatistics(PRBS)
            if(1 == enable) {
                sys_ddm.prbs_pcs_enable = TESTPATTERN_PRBS_ENABLE;
                sys_ddm.otu_tpcheck_stat_frm_dir[channel][0] = 1;  //0:Ingress
                sys_ddm.otu_tpcheck_stat_frm_dir[channel][1] = 0;  //1:Egress     
            }
            #endif
            goto success;
        } else {
            goto err;
        }
    } else if (action == 4) {  //GetOtuServerTestPatternCheckerConfig
        chk_rsp = dsp_canopus.GetOtuServerTestPatternCheckerConfig(channel, &chk_buf);
        if(chk_rsp == NULL) {
            goto err;
        } else {
            sys_msa.internal_write_bitx(0x9615, 15, 9, chk_rsp->signal_type);
            sys_msa.internal_write_bit(0x9615, 8, chk_rsp->enable);
            goto success;
        }
    } else {
        goto err;
    }
err:
    sys_msa.internal_write_bitx(0x9615, 1, 0, 3);  //Command failed
    sys_msa.internal_write_bitx(0x9615, 4, 2, 0);   //clear action
    return false;
success:
    sys_msa.internal_write_bitx(0x9615, 1, 0, 1); //cmd success
    sys_msa.internal_write_bitx(0x9615, 4, 2, 0); //clear action
    return true;
}
/*0x9700 - 0x9800 */
/*0x9800 - 0x9C00 */

/*****            D000 call-back function        *****/
/*0xD000 - 0xD400  */

/*0xD400 - 0xD800  */
//vga
bool cb_D44B(uint16_t val, uint16_t oldVal) {
    uint16_t vga_debug_gain = imc_abc.vga_debug_gain();
    uint16_t d_val_with_gain = uint16_t((float)val *vga_debug_gain / 100000.0f * 0xff);  //notice precision loss compensation of float
    uint16_t d_oldval_with_gain = uint16_t((float)oldVal*vga_debug_gain / 100000.0f * 0xff); //notice precision loss compensation of float

    if(d_oldval_with_gain != d_val_with_gain) {
        if(d_val_with_gain > 0xff) {
            d_val_with_gain = 0xff;
        }
        imc_abc.vga_gain_base(d_val_with_gain); 
    }
    return true;
}

bool cb_D52D(uint16_t val, uint16_t oldVal) {
    uint16_t vga_debug_gain = imc_abc.vga_debug_gain();
    uint16_t d_val_with_gain_parent = uint16_t((float)val *vga_debug_gain*VGA_RATIO / 100000.0f * 0xff);  //notice precision loss compensation of float
    uint16_t d_oldval_with_gain_parent = uint16_t((float)oldVal*vga_debug_gain*VGA_RATIO / 100000.0f * 0xff); //notice precision loss compensation of float

    if(d_oldval_with_gain_parent != d_val_with_gain_parent) {
        if(d_val_with_gain_parent > 0xff) { //VGA_BASE MAX = 0xff
            d_val_with_gain_parent = 0xff;
        }
        imc_abc.vga_gain_base_parent(d_val_with_gain_parent);
  
    }
    return true;
}
bool cb_D52F(uint16_t val, uint16_t oldVal) {
    float demodCalcFactor_child = sys_msa.internal_read_float(0xd52e, pdLITTLE_ENDIAN);
    imc_abc.demodCalcFactor_child(demodCalcFactor_child);
    return true;
}
bool cb_D531(uint16_t val, uint16_t oldVal) {
    float demodCalcFactor_parent = sys_msa.internal_read_float(0xd530, pdLITTLE_ENDIAN);
    imc_abc.demodCalcFactor_parent(demodCalcFactor_parent);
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
    if ((val >> 3 & 1) != (oldVal >> 3 & 1)) { // bit 3 cdm.squelch_all
        if(task_fsm.is_txOffOrAbove()) {
            utils::imc::IMC_CDM_DRV imc_cdm_drv;
            imc_cdm_drv.squelch_all((val >> 3 & 1) == 1);
        }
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
    // MSA::internal_write(0xD802, val); // must remove, d802.val will auto refresh by pid.active(), not equal to val
    return true;
}

// Internal Test
bool cb_D803(uint16_t val, uint16_t oldVal) { 
    if (!sys_msa.vendorNvrPasswordVerified) {
        return false;
    }
    uint16_t mask = (1<<12) | (1<<13);
#ifdef DEBUG
    if ((val >> 0 & 1) == 1) { // bit 0
        utils::rtos::delay(1000 * 60);
    }
#endif
    if ((val >> 1 & 1) == 1) { // bit 1  recovery ddb          
        sys_ddbg.restart();
        sys_ddbg.initialize();
    }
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
    if ((val >> 2 & 1) == 1) { // bit 2
        uint16_t demod_tar_child = sys_msa.internal_read(0xd81c);
        uint16_t demod_tar_offset_child = sys_msa.internal_read(0xd81d);
        uint16_t demod_tar_parent = sys_msa.internal_read(0xd81f);
        uint16_t demod_tar_offset_parent = sys_msa.internal_read(0xd820);
        imc_abc.calib_vga(demod_tar_child, demod_tar_offset_child, 0, 0.05, 5, true, true);
        imc_abc.calib_vga(demod_tar_parent, demod_tar_offset_parent, 1, 0.05, 30, true, true);
    } 
    if ((val >> 3 & 1) == 1) { // bit 3
        utils::debug::write_log("test fault");
        #if HAS_LOGGER
        logger.log_HTP(utils::log::HTP_ID::HTP_DSP, 123.3f);
        logger.log_FAULT(utils::log::FAULT_DSP_JUN_TEMP, 0);
        #endif      
        task_fsm.goto_fault();
    }

    if ((val >> 4 & 1) == 1) { // bit 4  hitless reset          
        imc_flash.reset();  // reset slave
        NVIC_SystemReset(); // reset main
    }

    if ((val >> 5 & 1) == 1) { // bit 5  un-hitless(only main) reset          
        imc_flash.reset();  // reset slave
        a_cfp2::hitless_state.magic_word = 1;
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
    if ((val >> 8 & 1) == 1) { // bit 8 
        uint16_t child_demod, parent_demod;
        uint16_t vga_gain_base = imc_abc.vga_gain_base();
        imc_abc.test_demod_under_offset_and_vga_gain_base(&child_demod, &parent_demod, vga_gain_base, 0, 0.05, 30);
        debug_printf("check result: parent_demod= %d, child_demod=%d\n", parent_demod, child_demod);
    }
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
    if ((val >> 12 & 1) != sys_msa.hold_power_after_fault) { //bit12: hold_power_after_fault
        sys_msa.hold_power_after_fault = 1==(val >> 12 & 1);
    }
    #if HAS_WDT_BREATH
    if ((0==(val >> 13 & 1)) != wdt_task.wdg_enable()) { //bit13: watch dog enable, 0: enable(default), 1: disable
        bool en = 0==(val >> 13 & 1);
        wdt_task.wdg_enable(en);
        wdt_task.init();
        imc_wdt.enable(en);
    }
    #endif
    MSA::internal_write(0xD803, val&mask);
    return true;
}

bool cb_D813(uint16_t val, uint16_t oldVal) {
    if (!sys_msa.vendorNvrPasswordVerified) {
        MSA::internal_write(0xD813, oldVal);
        return false;
    }
    if(val > 1000 || val < 10) {
        MSA::internal_write(0xD813, oldVal);
        return false;
    }
    MSA::internal_write(0xD813, val);
    return true;
}

bool cb_D814(uint16_t val, uint16_t oldVal) {
    if (!sys_msa.vendorNvrPasswordVerified || !task_fsm.is_LowPwr()) {
        MSA::internal_write(0xD814, oldVal);
        return false;
    }
    if((val & 0xff) < 1 || (val & 0xff) > 30) { //1 ~30 (*0.1s) = 0.1s ~ 3s
        MSA::internal_write(0xD814, oldVal);
        return false;
    }
    sys_ddm.avs_cycle = 0.1f * (float)(val & 0xff);    //unit:s
    sys_ddm.avs_boost_pesis_time = ((uint16_t)(1000*sys_ddm.avs_cycle) + 1000)/1000; //unit:s

    MSA::internal_write(0xD814, (uint16_t)(10*sys_ddm.avs_cycle) | sys_ddm.avs_boost_pesis_time << 8);  

    return true;
}

bool cb_D816(uint16_t val, uint16_t oldVal) {
    if (!sys_msa.vendorNvrPasswordVerified ) {
        MSA::internal_write(0xD816, oldVal);
        return false;
    }
    uint8_t level = val &0xff;
    uint8_t disable = (val >> 8) &0x1;
    if (level > 5) {
        MSA::internal_write(0xD816, oldVal);
        return false;
    }
    if((val>>15) & 1) {
        logger.clear_all_log();
        s25fl064.erase_sector(bd::flash::S25FL064::MODULE_STATUS_BASEADDR / bd::flash::S25FL064::SECTOR_SIZE); // clear module running status
    }

    logger.enable(disable==0);
    logger.level(val);

    MSA::internal_write(0xD816, (disable << 8) | level);  
    return true;
}

bool cb_D822(uint16_t val, uint16_t oldVal) {
    if (!sys_msa.vendorNvrPasswordVerified ) {
        MSA::internal_write(0xD822, oldVal);
        return false;
    }
    sys_msa.itla_delay_ms = val;
    MSA::internal_write(0xD822, val);  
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
    // uint32_t new_password;
    if(!sys_msa.anyNvrPasswordIsVerified()) {
        return false;
    }
    sys_msa.internal_bits_write(0xB004, 1 << 2 | 1 << 3, 2 << 2); // set command in progress flag

    if (2 == (val & 0x3)) {   // 0x22, save user password
        if (val & (1 << 5)) { // execute save user password
            uint32_t newPassword = (sys_msa.internal_read(0xB002) << 16) | (sys_msa.internal_read(0xB003));
            if (newPassword <= 0x7FFFFFFF) {
                if (sys_msa.anyNvrPasswordIsVerified()) {
                    s25fl064.erase_sector( bd::flash::S25FL064::USER_NVR_PASSWORD_ADDR / bd::flash::S25FL064::SECTOR_SIZE);
                    s25fl064.program(bd::flash::S25FL064::USER_NVR_PASSWORD_ADDR, (uint8_t *)&newPassword, 4);
                }
            }
        }
    } else if (3 == (val & 0x3)) { // restore/save user nvr
        if (val & (1 << 5)) {      // 0x23, save user nvr
            // s25fl064.read(bd::flash::S25FL064::USER_NVR_PASSWORD_ADDR, (uint8_t *)&new_password, 4);
            sys_msa.save_user_nvr();
            // s25fl064.read(bd::flash::S25FL064::USER_NVR_PASSWORD_ADDR, (uint8_t *)&new_password, 4);
        } else { // restore user nvr
            sys_msa.restore_user_nvr();
        }
    }

    sys_msa.internal_bits_write(0xB004, 1 << 2 | 1 << 3, 1 << 2); // set command complete flag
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
            task_fsm.fast_lowpwr_flag = true;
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

    if (b010Val.bit.softModuleRst_RWSC) {  //no hitless reset
        b010Val.bit.softModuleRst_RWSC = 0; // Self clear
        sys_msa.internal_write(0xB010, b010Val.word);
        // app::vio::DIO itla_dis(app::vio::DIO::ITLA_DIS);
        // itla_dis.state(app::vio::DIO::State::LOW);
        sys_hrc.wait_us(100);
        mcu::gpio::Pin pin(mcu::gpio::ID::INNER_RST1);
        pin.state(mcu::gpio::State::LOW);
    }

    if (b010Val.bit.processorRst_RWSC) {    //hitless reset
        b010Val.bit.processorRst_RWSC = 0; // Self clear
        sys_msa.internal_write(0xB010, b010Val.word);
        a_cfp2::hitless_state.magic_word = a_cfp2::HITLESS_MAGIC_WORD;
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
#endif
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

#if 0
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
static uint16_t upload_rest_len;        //16bit data len
static uint16_t upload_offset;          //8bit data offset
static uint16_t last_upload_rest_len;   //16bit data len
static uint16_t last_upload_offset;     //8bit data offset
static uint8_t upload_n_cycles;
static canopus::IPHI_GetDiagnosticUnitCaptureData_rsp_t *capture_data;
static uint8_t *capture_data_buff;
static bool upload_is_started = false;
static uint8_t valid_data_elements; //len of 32bits data, <=96
static uint8_t remaining_pages;
static uint16_t remaining_cycles;

#define UPLOAD_TYPE_DSP_DU 7

void clear_update_status() {
    upload_type = 0;
    upload_block_size = 0;
    upload_rest_len = 0;
    upload_offset = 0;
    last_upload_rest_len = 0;
    last_upload_offset = 0;
    upload_n_cycles = 0;
    upload_is_started = false;
    valid_data_elements = 0;
    remaining_pages = 0;
    remaining_cycles = 0;
}

void upload_send_block() {
    static uint8_t try_count = 0;

    if (((sys_msa.internal_read(0xB04A) >> 11) & 0b11) == 1) { // CRC error, retry
        upload_rest_len = last_upload_rest_len;
        upload_offset = last_upload_offset;
        try_count++;
        if (try_count > 3) {
            sys_msa.internal_write(0xB04A, 1 << 13);                   // send abort
            sys_msa.internal_bits_write(0xB050, 0b11 << 7, 0b01 << 7); // not Available + Completed
            sys_msa.internal_write_bit(0xB04B, 15, 1);                 // set BLOCK READY, notice host to read
            return;
        }
    } else {
        try_count = 0;
    }
    //1.update max to upload_block_size of current page api.data to reg buff
    int len = upload_rest_len >= upload_block_size ? upload_block_size : upload_rest_len;
    sys_msa.internal_write(0xBE00, len);
    int idx;
    for (int i = 0; i < len; i++) {
        idx = upload_offset + 2 * i;
        sys_msa.internal_write(0xBE01 + i, (capture_data_buff[idx] << 8) | capture_data_buff[idx + 1]);//big-endian
    }
    uint32_t crc_accum = Crc32(DEFAULT_CRC32_INIT_VALUE, &(capture_data_buff[upload_offset]), len * 2);
    MSA::internal_write_uint32(0xBE01 + len, crc_accum, pdBIG_ENDIAN); 

    last_upload_rest_len = upload_rest_len;
    last_upload_offset = upload_offset;
    upload_rest_len -= len;
    upload_offset += len * 2;

    //2.prepare next update block data
    if (upload_rest_len > 0) { //no need execute api, just move rest API-data to buff(0xBExx)
        sys_msa.internal_bits_write(0xB050, 0b11 << 7, 0b10 << 7); // Available + NOT Completed
    } else { //upload last api-data complete, check if there are remaining page or cycle
        if (remaining_pages == 0) { // current cycle done
            upload_n_cycles -= 1;
            sys_msa.internal_write_bitx(0x9044, 15, 8, upload_n_cycles);
            if (upload_n_cycles == 0) { // no new cycle, all completed
                //auto abort
                if(upload_is_started) {
                    dsp_canopus.ReleaseDiagnosticUnit();
                }
                clear_update_status();
                sys_msa.internal_bits_write(0xB050, 0b11 << 7, 0b11 << 7); // Available + Completed
            } else { //new cycle, first page
                sys_msa.internal_bits_write(0xB050, 0b11 << 7, 0b10 << 7); // Available + NOT Completed
                upload_GetDiagnosticUnitCaptureData();                     // get next page of current cycle
            }
        } else {// get next page of current cycle
            sys_msa.internal_bits_write(0xB050, 0b11 << 7, 0b10 << 7); // Available + NOT Completed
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

    sys_msa.internal_bits_write(0xB050, 0b11 << 7, 0b00 << 7); // NOT Available + NOT Completed
    sys_msa.internal_write_bit(0xB04B, 15, 0);                 // clear BLOCK READY

    if (regval & (1 << 13)) { // abort
        sys_msa.internal_write_bit(0xB04A, 13, 0); // self clear
        if(upload_is_started) {
            dsp_canopus.ReleaseDiagnosticUnit();
        }
        clear_update_status();
    } else if (regval & (1 << 15)) { // start
        sys_msa.internal_write_bit(0xB04A, 15, 0); // self clear
        clear_update_status();
        upload_block_size = sys_msa.internal_read(0xB04B) & 0x7fff;
        if (upload_block_size > 0x80 || upload_block_size == 0) { // max size: 0x80
            upload_block_size = 0x80;
        }
        upload_type = regval & 0xf;
        if (upload_type == UPLOAD_TYPE_DSP_DU) { // if upload DSP Diagnostic Unit Data
            upload_n_cycles = (uint8_t)(sys_msa.internal_read(0x9044)&0xff);
            // uint8_t signal_source = v_9044 >> 8;        
            uint8_t signal_source = regval >> 4 & 0xf; //0x17:ADC, 0X27: FCR
            if (signal_source < 1 || signal_source > 2|| upload_n_cycles < 1) {
                goto err;
            }
            // if (signal_source == 6) { // 0x17:ADC, 0x67: FCR, 0x37: HDAC, 0x47:VDAC, 0x57: H-CFCR, 0x27: V-CFCR
            //     signal_source = CANOPUS_IPHI_DU_SIGNAL_SOURCE_DU_SIGNAL_SOURCE__FCR_OUTPUT; 
            // }
            // else if (signal_source == 2) {
            //     signal_source = CANOPUS_IPHI_DU_SIGNAL_SOURCE_DU_SIGNAL_SOURCE__V_CFCR_OUTPUT;
            // }
            dsp_canopus.RunDiagnosticUnitCapture(signal_source); // 0x17:ADC, 0x27: FCR
            upload_is_started = true;
            sys_msa.internal_write_bitx(0x9044, 15, 8, upload_n_cycles);
            upload_GetDiagnosticUnitCaptureData(); // get first page of first cycle
            if (remaining_cycles < upload_n_cycles) {
                upload_n_cycles = remaining_cycles;
            }
            upload_send_block(); // first block
        } else { // unsupported upload_type
            goto err;
        }

    } else if (regval & (1 << 14)) { // read BLOCK DONE
        if (upload_is_started) {
            upload_send_block();
        }
    }

    sys_msa.internal_write_bit(0xB04A, 14, 0); // clear BLOCK Processed
    return true;
err:
    if(upload_is_started) {
        dsp_canopus.ReleaseDiagnosticUnit();
    }
    clear_update_status();
    app::msa::MSA::write_command_error(0xB04A, regval, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR | mcu::mdio::VENDOR_ERROR_UPLOAD_INVALID_SIGNAL_SOURCE, true);
    // sys_msa.internal_write(0xB04A, oldVal);
    sys_msa.internal_write_bitx(0xB04A, 12, 11, 2);
    return false;
}

void upload_GetDiagnosticUnitCaptureData() {
    capture_data = dsp_canopus.GetDiagnosticUnitCaptureData();
    capture_data_buff = (uint8_t *)(&capture_data->data[0]);    //data buff of current page
    valid_data_elements = capture_data->valid_data_elements;    //32bits data len of current page
    remaining_cycles = capture_data->remaining_cycles;
    remaining_pages = capture_data->remaining_pages;
    app::ddm::DDM::changeDoubleWordOrder((uint8_t *)capture_data_buff, 4 * valid_data_elements);
    upload_rest_len = valid_data_elements * 2;      // rest 16bits data len tobe uploaded
    upload_offset = 0;                              // upload address offset in capture_data_buff
    last_upload_offset = upload_offset;             // saved for retry
    last_upload_rest_len = upload_rest_len;         // saved for retry
}

bool cb_B04B(uint16_t regval, uint16_t oldVal) {
    if(regval > 0x80 || regval == 0) {
        regval = 0x80;
    }
    sys_msa.internal_write(0xB04B, regval);
    return true;
}
#endif

// itla_grid_100mhz: ITLA CMD_GRID setting(Unit:0.1GHz),return: Unit:GHz
float get_itla_grid(uint8_t msa_grid_spacing, uint16_t *itla_grid_100mhz) {
    uint16_t grid_100mhz;
    float msa_grid_ghz;
    switch (msa_grid_spacing) {
    case 0:
        grid_100mhz = 1000;
        msa_grid_ghz = 100.0f;
        break;
    case 1:
        grid_100mhz = 500;
        msa_grid_ghz = 50.0f;
        break;
    case 2:
        grid_100mhz = 330;
        msa_grid_ghz = 33.0f;
        break;
    case 3:
        grid_100mhz = 250;
        msa_grid_ghz = 25.0f;
        break;
    case 4:
        grid_100mhz = 125;
        msa_grid_ghz = 12.5f; 
        break;
    case 5:
        grid_100mhz = 1; // for our ITLA has no 6.25 Ghz grid, use 0.1 Ghz insteadly, so grid is 6.2GHz in reality
        msa_grid_ghz = 6.25f;
        break;
    default:
        grid_100mhz = 1; // for our ITLA has no 6.25 Ghz grid, use 0.1 Ghz insteadly, so grid is 6.2GHz in reality
        msa_grid_ghz = 6.25f;
        break;  
    }
    *itla_grid_100mhz = grid_100mhz;
    return msa_grid_ghz;
}
/*0xB400 - 0xB500*/


// B420-B42F Network Lane n RX Channel Control
bool cb_B400(uint16_t regval, uint16_t oldVal) { // Network Lane n TX Channel Control
    if (regval == oldVal) return false;
    NETWORK_TX_RX_CH_CTRL b400Val, b400LocalVal;
    b400Val.word = regval;
    uint16_t val = 0;
    if(b400Val.bit.gridSpacing > 5) {   //un-supported grid
        app::msa::MSA::write_command_error(0xB400, regval, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0xB400, sys_msa.theB400ValOld);
        sys_msa.internal_write(0xB420, sys_msa.theB400ValOld);
        return false;    
    }
    float grid = get_itla_grid(b400Val.bit.gridSpacing, &val);

    // check channelNo_RW first
    auto minMHz = app::msa::MSA::getNvrMinLaserFrequency(); // C++ min:190.675f   C min: 191.3
    auto maxMHz = app::msa::MSA::getNvrMaxLaserFrequency(); // C++ max:196.675f;  C max: 196.05
    auto itla_MHz = (int)(grid * 1000) * (b400Val.bit.channelNo_RW - 1) + minMHz;
    if (itla_MHz < minMHz || itla_MHz > maxMHz) {
        app::msa::MSA::write_command_error(0xB400, regval, 1 << mcu::mdio::COMMAND_ERROR_STATUS_OUT_OF_RANGE, true);
        sys_msa.internal_write(0xB400, sys_msa.theB400ValOld);
        sys_msa.internal_write(0xB420, sys_msa.theB400ValOld);
#ifdef DEBUG
        utils::debug::printf("invalid grid or channel, itla_MHz=%x, minMHz=%x, maxMHz=%x \n", itla_MHz, minMHz, maxMHz);
#endif
        return false;
    }

    if (task_fsm.is_Transient()) {
        app::msa::MSA::write_command_error(0xB400, regval, 1 << mcu::mdio::COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR, true);
        sys_msa.internal_write(0xB400, sys_msa.theB400ValOld);
        sys_msa.internal_write(0xB420, sys_msa.theB400ValOld);
        return false;
    }

    if (task_fsm.is_LowPwr()) {
        sys_msa.theB400ValOld = regval;
        sys_msa.internal_write(0xB420, regval); // RX control register = TX
        return true;
    }

    sys_msa.dis_abc_polling = true;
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

    app::vio::DIO itla_dis(app::vio::DIO::ITLA_DIS);
    // itla_dis.state(app::vio::DIO::State::LOW);
    cb_B400_sub(regval, oldVal);
    itla_dis.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(50);
    itla.write(oc::itla::ITLA::CMD_RESET_ENABLE, 8);
    // while (itla.wip())
    //     ;  
    
    utils::rtos::delay(5000);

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

    sys_msa.theB400ValOld = regval;
    sys_msa.internal_write(0xB420, regval); // RX control register = TX
    sys_msa.dis_abc_polling = false;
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
            itla.write(oc::itla::ITLA::CMD_GRID, val); // ghz part, Unit:0.1GHz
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

bool cb_B410(uint16_t regval, uint16_t oldVal) { // Tx desired ouput power, use voa after cal
    int16_t val;
    val = (int16_t)regval;
    int16_t limit_lowest;
    limit_lowest = sys_msa.vendorNvrPasswordVerified? -7000: -2000;
    if (val < limit_lowest || val > 1000) {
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
    uint16_t max_tx_fine_tune_in_nvr = MSA::read_nvr_word(0x8194);
    if (abs((int16_t)regval) > max_tx_fine_tune_in_nvr) {
        app::msa::MSA::write_command_error(0xB430, regval, 1 << mcu::mdio::COMMAND_ERROR_STATUS_OUT_OF_RANGE, true);
        sys_msa.internal_write(0xB430, sys_msa.theB430ValOld);
        return false;
    }
    sys_msa.theB430ValOld = regval;
    sys_msa.internal_write(0xB440, regval); //tx=rx
    if(task_fsm.is_Ready()) {
        itla.write(oc::itla::ITLA::CMD_FINE_TUNE_FREQUENCY, regval);
        sys_msa.check_itla_isReady_en = true;
        sys_hrc.wait_us(50 * 1000);
        itla.refreshRegister();
    }
    return true;
}

bool cb_B440(uint16_t regval, uint16_t oldVal) { // set Rx Fine Tune Frequency
    uint16_t max_rx_fine_tune_in_nvr = MSA::read_nvr_word(0x8192);
    if (abs((int16_t)regval) > max_rx_fine_tune_in_nvr) {
        app::msa::MSA::write_command_error(0xB440, regval, 1 << mcu::mdio::COMMAND_ERROR_STATUS_OUT_OF_RANGE, true);
        sys_msa.internal_write(0xB440, oldVal);
        return false;
    }
    sys_msa.internal_write(0xB430, regval); //tx=rx
    sys_msa.theB430ValOld = regval;
    if(task_fsm.is_Ready()) {
        itla.write(oc::itla::ITLA::CMD_FINE_TUNE_FREQUENCY, regval);
        sys_msa.check_itla_isReady_en = true;
        sys_hrc.wait_us(50 * 1000);
        itla.refreshRegister();
    }
    return true;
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
        // sys_msa.getHostRXStatusData(lane); //rm 2021.10.21

        sys_msa.internal_write_bit(regAddr, 13, 0); // self clear
    }

    return true;
}

uint32_t MSA::itlaStatusF __attribute__((section(".state_hitless"))); //0x20 reg, init: 0
uint32_t MSA::itlaStatusW __attribute__((section(".state_hitless"))); //0x21 reg, init: 0
uint8_t MSA::msm_cur_state __attribute__((section(".state_hitless")));  //fsm_state
// uint8_t networkCheckerEn = 0; // network checker 
// uint8_t hostUnframeCheckerEn = 0; // host unframe checker
// uint8_t hostFramePrbsCheckerEn = 0; // host frame checker
uint8_t MSA::pmInterval __attribute__((section(".state_hitless")));          // init: 0, 0:1s, 1:2s, 7:8s, ..., 63:64s
bool MSA::HW_interlock __attribute__((section(".state_hitless")));           // init: false
bool MSA::INIT_DONE __attribute__((section(".state_hitless")));      // init: false
bool MSA::rxSquelchOnLOL __attribute__((section(".state_hitless")));        // init: false
bool MSA::rxSquelchOnLOLStatus __attribute__((section(".state_hitless")));  // init: false
bool MSA::rxLosStaus __attribute__((section(".state_hitless")));            // init: false
bool MSA::rxLolStaus __attribute__((section(".state_hitless")));            // init: false

// bool MSA::nvrDownloaded __attribute__((section(".state_hitless"))); // = false;
bool MSA::userNvrPasswordVerified __attribute__((section(".state_hitless")));   // init: false
bool MSA::vendorNvrPasswordVerified __attribute__((section(".state_hitless"))); // init: false

uint8_t MSA::prgAlarm1Src __attribute__((section(".state_hitless")));        // init: MSA::PRGALRM_HIPWRON
uint8_t MSA::prgAlarm2Src __attribute__((section(".state_hitless")));      // init: MSA::PRGALRM_READY
uint8_t MSA::prgAlarm3Src __attribute__((section(".state_hitless")));      // init: MSA::PRGALRM_FAULT

uint16_t MSA::theB011ValOld __attribute__((section(".state_hitless")));
uint16_t MSA::theB012ValOld __attribute__((section(".state_hitless")));
uint16_t MSA::theB014ValOld __attribute__((section(".state_hitless")));
uint16_t MSA::theB400ValOld __attribute__((section(".state_hitless")));
uint16_t MSA::theB430ValOld __attribute__((section(".state_hitless")));
uint16_t MSA::the9013ValOld __attribute__((section(".state_hitless")));
uint16_t MSA::the9014ValOld __attribute__((section(".state_hitless")));
uint16_t MSA::the9015ValOld __attribute__((section(".state_hitless")));
uint16_t MSA::the9016ValOld __attribute__((section(".state_hitless")));

bool MSA::dis_abc_polling __attribute__((section(".state_hitless")));
bool MSA::dis_vcc_detect __attribute__((section(".state_hitless")));

bool MSA::flag_DspFwLoad __attribute__((section(".state_hitless")));
bool MSA::flag_DspBringUp __attribute__((section(".state_hitless")));
bool MSA::flag_ItlaRdy __attribute__((section(".state_hitless")));
bool MSA::flag_AbcLock __attribute__((section(".state_hitless")));
bool MSA::flag_ApcLock __attribute__((section(".state_hitless")));

bool MSA::check_itla_isReady_en __attribute__((section(".state_hitless")));
bool MSA::check_abc_isReady_en __attribute__((section(".state_hitless")));
bool MSA::upgrade_with_itla __attribute__((section(".state_hitless")));
bool MSA::upgrade_between_encrrypt_unencrypt_dsp __attribute__((section(".state_hitless")));

uint32_t MSA::overtemp_sec_start __attribute__((section(".state_hitless")));
uint32_t MSA::overtemp_sec_current __attribute__((section(".state_hitless")));

uint32_t MSA::overtemp_hour_keep_current __attribute__((section(".state_hitless")));
uint32_t MSA::overtemp_hour_keep __attribute__((section(".state_hitless")));
uint32_t MSA::overtemp_hour_accum __attribute__((section(".state_hitless")));

VAL97DD MSA::val_97dd __attribute__((section(".state_hitless")));
VAL97E0 MSA::val_97e0 __attribute__((section(".state_hitless")));
B01DVAL MSA::val_b01d __attribute__((section(".state_hitless")));
B023VAL MSA::val_b023 __attribute__((section(".state_hitless")));

uint16_t MSA::itla_delay_ms __attribute__((section(".state_hitless")));
bool MSA::hold_power_after_fault __attribute__((section(".state_hitless")));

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
#if HAS_ODCC
uint16_t MSA::_odcc_private[ODCC_PRIVATE_SIZE] __attribute__((section(".state_hitless")));
// uint16_t MSA::_vendor_0xAC00[VENDOR_0xAC00_SIZE] __attribute__((section(".state_hitless")));
#endif
uint16_t MSA::_vendor_0x9600[VENDOR_0x9600_SIZE] __attribute__((section(".state_hitless")));
uint16_t MSA::_vendor_0x9700[VENDOR_0x9700_SIZE] __attribute__((section(".state_hitless")));
uint16_t MSA::_vendor_0x9800[VENDOR_0x9800_SIZE] __attribute__((section(".state_hitless")));
uint16_t MSA::_vendor_0x9E00[VENDOR_0x9E00_SIZE] __attribute__((section(".state_hitless")));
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
        0x200; // MDIO upgrade ready time 1*5s 
    itla_delay_ms = ITLA_READ_DELAY_MS;
#if HAS_MODULE_HITLESS
    if (a_cfp2::hitless_flag) {
        return;
    }
#endif
    msa_init_variable(); 
    check_itla_isReady_en = false;
    check_abc_isReady_en = false;
    upgrade_with_itla = false;
    upgrade_between_encrrypt_unencrypt_dsp = false;

    overtemp_sec_start = 0;
    overtemp_sec_current = 0;
    overtemp_hour_keep_current = 0;
    overtemp_hour_keep = 0;
    overtemp_hour_accum = 0;
    memset(&val_97dd,0,sizeof(val_97dd));
    memset(&val_97e0,0,sizeof(val_97e0));
    hold_power_after_fault = false;
}

void MSA::msa_init_variable() {
    itlaStatusF = 0; //0x20 reg, init: 0
    itlaStatusW = 0; //0x21 reg, init: 0
    msm_cur_state = utils::cfpmsa::fsm::ms_Reset;  //fsm_state
    // uint8_t networkCheckerEn = 0; // network checker 
    // uint8_t hostUnframeCheckerEn = 0; // host unframe checker
    // uint8_t hostFramePrbsCheckerEn = 0; // host frame checker
    pmInterval= 0;          // init: 0, 0:1s, 1:2s, 7:8s, ..., 63:64s
    HW_interlock = false;           // init: false
    INIT_DONE = false;      // init: false
    rxSquelchOnLOL = false;        // init: false
    rxSquelchOnLOLStatus = false;  // init: false
    rxLosStaus = false;            // init: false
    rxLolStaus = false;
    // nvrDownloaded = false; // = false;
    userNvrPasswordVerified = false;   // init: false
    vendorNvrPasswordVerified = false; // init: false

    prgAlarm1Src = MSA::PRGALRM_HIPWRON;        // init: MSA::PRGALRM_HIPWRON
    // prgAlarm1Src = MSA::PRGALRM_RX_LOF;
    prgAlarm2Src = MSA::PRGALRM_READY;      // init: MSA::PRGALRM_READY
    prgAlarm3Src = MSA::PRGALRM_FAULT;      // init: MSA::PRGALRM_FAULT

    theB011ValOld = 0;
    theB012ValOld = 0;
    theB014ValOld = 0;
    theB400ValOld = 0;
    theB430ValOld = 0;
    // defaultVal_9015 = 0; // pcs_mode
    the9013ValOld = 0;
    the9014ValOld = 0;
    // the9015ValOld = 0; // move to ddm()
    the9016ValOld = 0;

    dis_abc_polling = true;
    dis_vcc_detect = false;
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
    
    //TODO:move to after hitless under next magic version
    internal_word_write_sub(0xD81B, 200, REG_TYPE::VENDOR_0xD800);
    internal_word_write_sub(0xD81C, 1100, REG_TYPE::VENDOR_0xD800);
    internal_word_write_sub(0xD81D, 110, REG_TYPE::VENDOR_0xD800);
    internal_word_write_sub(0xD81F, 70, REG_TYPE::VENDOR_0xD800);
    internal_word_write_sub(0xD820, 7, REG_TYPE::VENDOR_0xD800);
    internal_word_write_sub(0x90f0, 15, REG_TYPE::VENDOR_PRIVATE);
    internal_word_write_sub(0xD822, sys_msa.itla_delay_ms, REG_TYPE::VENDOR_0xD800);
#if HAS_MODULE_HITLESS
    if(a_cfp2::hitless_flag) {
        return;
    }
#endif

#if HAS_ODCC
    // internal_write(0x9521, SCB->CPUID & 0xffff);
    internal_write(0x9521, pADI_MISC->CHIPID & 0xffff);
    internal_write(0x9523, 0x20);   //ICT&ICR  version identification 
    internal_write(0x9466, sys_odcc._line_BER_alarm_threshold_limit);   //Line side PRE-FEC limit for the running line mode
#endif
    // internal_write(0xb050, 1 << 15); // Module Ready for MDIO Write  // move it at the end
    #if !REDEFINE_9008 
    internal_write_bit(0x9008, app::msa::Bit_9008_RSVD0, 1);
    #endif
    // for the registers which has no relational config item
    internal_write(0xb00b, pmInterval << 4); // bit13 TX FEC, BIT12 RX FEC, BIT4-9 PM INTERVAL

    internal_write(0xb007, 0x0001);
    internal_write(0xb008, 0x0003);
    internal_write(0xb009, 0x0002);
    internal_write(0xb00a, PRGALRM_HIPWRON);  //msa default 0x1, self-definition, 0x11(rx_lof), so PIN-25(RX_LOS) = rx_los, PIN_20(PRG_ALRM1)=RX_LOF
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
    internal_write(0xB04A, 0x27);    // UPLOAD_TYPE_CONSTELLATION
    internal_write(0xB04B, 0x80);   // Maximum Upload Data Block Size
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
        sys_msa.theB400ValOld = val;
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

    internal_write(0x900A, 0);
    internal_write(0x9010, 0x4);
    internal_write(0x9011, 0x7);
    //0x9012 -->ddm
    init_9013();
    // init_9014();
    init_9016();
    internal_word_write_sub(0x9026, 0x1, REG_TYPE::VENDOR_PRIVATE);
    init_9027_902A();
    init_902B();
    //0x9017-1A -->ddm
    // internal_write(0x901b, 0x0); // default 0
    // internal_write(0x901c, 0x0); // default 0
    //0x901d-0x9023   default 0
    internal_write(0x9044, 1);      //upload_n_cycles = 1
    internal_write(0x903E, 0x7D7D);
    internal_write_uint48(0x90D4,0xffffffffffff,pdBIG_ENDIAN); //LLDP_mac_source_address_mask
    internal_write_uint48(0x90D7,0xffffffffffff,pdBIG_ENDIAN); //LLDP_mac_destination_address_mask
    internal_write(0x90DA,0xffff);  //LLDP_mac_ethertype_mask
    
    MSA::internal_write(0x9000, sys_msa.anyNvrPasswordIsVerified() << 0);
    MSA::internal_write(0xD800, sys_msa.vendorNvrPasswordVerified << 0);

    internal_word_write_sub(0x9601, 0x7, REG_TYPE::VENDOR_0x9600);
    internal_word_write_sub(0x9602, 0x1, REG_TYPE::VENDOR_0x9600);
    internal_word_write_sub(0x9603, 0x0, REG_TYPE::VENDOR_0x9600);
    internal_word_write_sub(0x9604, 0x0, REG_TYPE::VENDOR_0x9600);
    internal_word_write_sub(0x9607, 0x0, REG_TYPE::VENDOR_0x9600);
    internal_word_write_sub(0x9608, 0x0, REG_TYPE::VENDOR_0x9600);

    internal_word_write_sub(0xD813, 1000, REG_TYPE::VENDOR_0xD800);


    init_D814();
    init_D817();
    internal_word_write_sub(0xD818, 110, REG_TYPE::VENDOR_0xD800);
    internal_word_write_sub(0xD819, 24, REG_TYPE::VENDOR_0xD800);
    internal_word_write_sub(0xD81A, 3600, REG_TYPE::VENDOR_0xD800);  
    #if HAS_ODCC
    internal_write_bit(0x9459,8,1);
    #endif
    #if HAS_LOGGER
    internal_word_write_sub(0xD816, ((!logger.enable()) << 8) | logger.level(), REG_TYPE::VENDOR_0xD800); 
    #endif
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
    if(1 <= img_state &&  5 >= img_state)    return true;
    return false;
}
bool MSA::image_state_is_SB(){
    uint16_t img_state = (uint16_t)image_state();
    if(6 <= img_state &&  10 >= img_state)    return true;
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
        mcu_flash.valid_flag_set();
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
    //refresh b051 and flag in mcu-flash
    mcu_flash.running_flag_set();
    mcu_flash.commit_flag_set();
    mcu_flash.valid_flag_set();
    // mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A));    // Image A
    // mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B));      // Image B   
    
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
    // utils::debug::write_log("0x%x, %d\n",state_val.word,  (uint16_t)(image_state()));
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
    upgrade_with_itla =false;
    upgrade_between_encrrypt_unencrypt_dsp = false;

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
    // uint8_t error_code;
    if(len > 0x80) {
        internal_bits_write(0xb051, 0x7f, (uint16_t)UPGRADE_FAILURE_REASON::OTHER_ERROR); // block length error
        internal_bits_write(0xb051, 0b11 << 14, (uint16_t)UPGRADE_COMMAND_STATUS::FAILED << 14);
        return;
    }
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
            upgrade_with_itla = true; 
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
    upgrade_with_itla = false;
    upgrade_between_encrrypt_unencrypt_dsp = false;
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
            if (dspFwCrc) { //add header in dsp store addr 
                s25fl064.program(stored_addr, (uint8_t *)&npsbf.components[npsbf_component::IDX_DSP].len, sizeof(npsbf.components[npsbf_component::IDX_DSP].len));
                s25fl064.program(stored_addr + 4, (uint8_t *)&npsbf.components[npsbf_component::IDX_DSP].crc32, sizeof(npsbf.components[npsbf_component::IDX_DSP].crc32));
                s25fl064.program(stored_addr + 8, (uint8_t *)&npsbf.components[npsbf_component::IDX_DSP].revision, sizeof(npsbf.components[npsbf_component::IDX_DSP].revision));
                if((npsbf.header_component_valid_flags >>npsbf_component::IDX_ENCRYPT_FLAG) & 0x1) {
                    uint32_t encrpyt_flag = bd::flash::S25FL064::DSP_ENCRYPT_FLAG_VAL;
                    s25fl064.program(stored_addr + 12, (uint8_t *)&encrpyt_flag, sizeof(encrpyt_flag));
                }
                init_9027_902A();  //dsp fw version
                init_D817();  //dsp encryption type             
            }
            // upgrade_between_encrrypt_unencrypt_dsp = s25fl064.dsp_AB_encrypt_type_is_diff(); //moved to RUN()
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
        bool has_two_valid_dsp_img = (0xffffffff != s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_A)) && (0xffffffff != s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_B));
        upgrade_between_encrrypt_unencrypt_dsp = s25fl064.dsp_AB_encrypt_type_is_diff() && has_two_valid_dsp_img;
        bool degrade_dsp_fw = (s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_A) < s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_B)) && has_two_valid_dsp_img;
        if(upgrade_with_itla 
            || upgrade_between_encrrypt_unencrypt_dsp   //unsupport hitless upgrade between encrypt and unencrypt fw
            || (degrade_dsp_fw && !sys_msa.ENABLE_DSP_HITLESS_DOWNGRADE())) { //if disable DSP_HITLESS_DOWNGRADE

            imc_upgrade.run_image_A_force_no_hitless(); //mcu-abc: force no hitless
            a_cfp2::hitless_state.magic_word = 0;  //mcu-main: force no hitless
            upgrade_with_itla =false;
            upgrade_between_encrrypt_unencrypt_dsp =false;
        }else {
            imc_upgrade.run_image_A();
        }
        for (int i = 0; i < 10000; i++) { 
        }
        mcu_flash.trial_run_image(mcu::flash::FLASH::IMAGE_A);
 
        NVIC_SystemReset();
        return (uint8_t)UPGRADE_COMMAND_STATUS::COMPLETED; // never reach 
    } break;
    case IMAGE_STATE::SA4:{
#ifdef DEBUG
        utils::debug::printf("run_image_A() from SA4 \n");
#endif
        bool has_two_valid_dsp_img = (0xffffffff != s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_A)) && (0xffffffff != s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_B));
        upgrade_between_encrrypt_unencrypt_dsp = s25fl064.dsp_AB_encrypt_type_is_diff() && has_two_valid_dsp_img;
        bool degrade_dsp_fw = (s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_A) < s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_B)) && has_two_valid_dsp_img;

        if(upgrade_with_itla 
            || upgrade_between_encrrypt_unencrypt_dsp   //unsupport hitless upgrade between encrypt and unencrypt fw
            || (degrade_dsp_fw && !sys_msa.ENABLE_DSP_HITLESS_DOWNGRADE())) { //if disable DSP_HITLESS_DOWNGRADE

            imc_upgrade.run_image_A_force_no_hitless(); //mcu-abc: force no hitless
            a_cfp2::hitless_state.magic_word = 0;  //mcu-main: force no hitless
            upgrade_with_itla =false;
            upgrade_between_encrrypt_unencrypt_dsp =false;
        }else {
            imc_upgrade.run_image_A();
        }
        for (int i = 0; i < 10000; i++) { 
        }
        mcu_flash.trial_run_image(mcu::flash::FLASH::IMAGE_A);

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
        bool has_two_valid_dsp_img = (0xffffffff != s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_A)) && (0xffffffff != s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_B));      
        upgrade_between_encrrypt_unencrypt_dsp = s25fl064.dsp_AB_encrypt_type_is_diff() && has_two_valid_dsp_img;
        bool degrade_dsp_fw = (s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_B) < s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_A)) && has_two_valid_dsp_img;
        
        if(upgrade_with_itla 
            || upgrade_between_encrrypt_unencrypt_dsp   //unsupport hitless upgrade between encrypt and unencrypt fw
            || (degrade_dsp_fw && !sys_msa.ENABLE_DSP_HITLESS_DOWNGRADE())) { //if disable DSP_HITLESS_DOWNGRADE

            imc_upgrade.run_image_B_force_no_hitless(); //mcu-abc: force no hitless
            a_cfp2::hitless_state.magic_word = 0;  //mcu-main: force no hitless
            upgrade_with_itla =false;
            upgrade_between_encrrypt_unencrypt_dsp = false;
        }else {
            imc_upgrade.run_image_B();
        }
        for (int i = 0; i < 10000; i++) { 
        }
        mcu_flash.trial_run_image(mcu::flash::FLASH::IMAGE_B);

        NVIC_SystemReset();
        return (uint8_t)UPGRADE_COMMAND_STATUS::COMPLETED; // never reach 
    } break;
    case IMAGE_STATE::SB4:{
#ifdef DEBUG
        utils::debug::printf("run_image_B() from SB4 \n");
#endif
        bool has_two_valid_dsp_img = (0xffffffff != s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_A)) && (0xffffffff != s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_B));      
        upgrade_between_encrrypt_unencrypt_dsp = s25fl064.dsp_AB_encrypt_type_is_diff() && has_two_valid_dsp_img;
        bool degrade_dsp_fw = (s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_B) < s25fl064.get_dsp_fw_image_ver(bd::flash::S25FL064::DSP_IMAGE_ID_A)) && has_two_valid_dsp_img;
        
        if(upgrade_with_itla 
            || upgrade_between_encrrypt_unencrypt_dsp   //unsupport hitless upgrade between encrypt and unencrypt fw
            || (degrade_dsp_fw && !sys_msa.ENABLE_DSP_HITLESS_DOWNGRADE())) { //if disable DSP_HITLESS_DOWNGRADE

            imc_upgrade.run_image_B_force_no_hitless(); //mcu-abc: force no hitless
            a_cfp2::hitless_state.magic_word = 0;  //mcu-main: force no hitless
            upgrade_with_itla =false;
            upgrade_between_encrrypt_unencrypt_dsp = false;
        }else {
            imc_upgrade.run_image_B();
        }
        for (int i = 0; i < 10000; i++) { 
        }
        mcu_flash.trial_run_image(mcu::flash::FLASH::IMAGE_B);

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
        #if HAS_DSP_HLU_Upgrade
        if((task_fsm.is_Ready() || task_fsm.is_TxOff())
            && ec::dsp::dsp_is_ready() ) {
            uint32_t active_dsp_fw_ver = internal_read_uint32(0x900c, pdBIG_ENDIAN);
            uint16_t active_fw_image_id = (uint16_t)mcu_flash.image_running_at();
            // if(active_dsp_fw_ver != s25fl064.get_dsp_fw_image_ver(active_fw_image_id)) {
            // if(0xffffffff != s25fl064.get_dsp_fw_image_ver(active_fw_image_id)) {
            if(s25fl064.dsp_fw_is_valid(active_fw_image_id)) {
                if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
                    dsp_canopus.fw_hitless_upgrade(active_fw_image_id);
                } else /*DENEB DSP*/{ 
                } 
            }
        } else {
            uint16_t active_fw_image_id = (uint16_t)mcu_flash.image_running_at();
            // if(0xffffffff != s25fl064.get_dsp_fw_image_ver(active_fw_image_id)) {
            if(s25fl064.dsp_fw_is_valid(active_fw_image_id)) {
                sys_msa.internal_write(0x902B, active_fw_image_id & 0b1); 
            }        
        }
        #endif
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
        #if HAS_DSP_HLU_Upgrade
        if((task_fsm.is_Ready() || task_fsm.is_TxOff())
            && ec::dsp::dsp_is_ready() ) {
            uint32_t active_dsp_fw_ver = internal_read_uint32(0x900c, pdBIG_ENDIAN);
            uint16_t active_fw_image_id = (uint16_t)mcu_flash.image_running_at();
            // if(0xffffffff != s25fl064.get_dsp_fw_image_ver(active_fw_image_id)) {
            if(s25fl064.dsp_fw_is_valid(active_fw_image_id)) {
                if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{
                    dsp_canopus.fw_hitless_upgrade(active_fw_image_id);
                } else /*DENEB DSP*/{ 
                } 
            }
        } else {
            uint16_t active_fw_image_id = (uint16_t)mcu_flash.image_running_at();
            // if(0xffffffff != s25fl064.get_dsp_fw_image_ver(active_fw_image_id)) {
            if(s25fl064.dsp_fw_is_valid(active_fw_image_id)) {
                sys_msa.internal_write(0x902B, active_fw_image_id & 0b1); 
            }  
        }
        #endif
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
    upgrade_with_itla =false;
    upgrade_between_encrrypt_unencrypt_dsp = false;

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
void MSA::refresh_user_nvr_crc(uint16_t len) {
    if(len > (256-2)) return;
    uint16_t crcAccum = DEFAULT_CRC16_INIT_VALUE;
    crcAccum = Crc16(crcAccum, _user_nvr, len, true);
    _user_nvr[len] = (crcAccum >> 8) & 0xff;    //modified as Big-endian
    _user_nvr[len + 1] = (crcAccum >> 0) & 0xff;
}

void MSA::save_user_nvr() {
    refresh_user_nvr_crc(USER_NVR_LEN);
    s25fl064.erase_sector(bd::flash::S25FL064::USER_NVR_ADDR /
                          bd::flash::S25FL064::SECTOR_SIZE);
    s25fl064.program(bd::flash::S25FL064::USER_NVR_ADDR, _user_nvr, CFP_USER_NVR_SIZE);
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
//Unit: MHz
uint32_t MSA::getNvrMinLaserFrequency() {
    uint16_t thz = MSA::external_read_nvr_word(0x818a);
    uint16_t ghz = MSA::external_read_nvr_word(0x818c);
    return thz * 1000 * 1000 + ghz * 50;
}
//Unit: MHz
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
#if HAS_ODCC        
    } else if ((addr >= ODCC_PRIVATE_BASEADDR && addr < ODCC_PRIVATE_BASEADDR + ODCC_PRIVATE_SIZE)) {
        return REG_TYPE::ODCC_PRIVATE;
    // } else if ((addr > cdb::CDB::CDB_BASEADDR && addr < cdb::CDB::CDB_BASEADDR + cdb::CDB::CDB_SIZE)) { // CDB_BASEADDR can only be set by CDB task, so !=CDB_BASEADDR
    //     return REG_TYPE::CDB_0xAC00;
#endif        
    } else if ((addr >= VENDOR_0x9600_BASEADDR && addr < VENDOR_0x9600_BASEADDR + VENDOR_0x9600_SIZE)) {
        return REG_TYPE::VENDOR_0x9600;
    } else if ((addr >= VENDOR_0x9700_BASEADDR && addr < VENDOR_0x9700_BASEADDR + VENDOR_0x9700_SIZE)) {
        return REG_TYPE::VENDOR_0x9700;
    } else if ((addr >= VENDOR_0x9800_BASEADDR && addr < VENDOR_0x9800_BASEADDR + VENDOR_0x9800_SIZE)) {
        return REG_TYPE::VENDOR_0x9800;
    } else if ((addr >= VENDOR_0x9E00_BASEADDR && addr < VENDOR_0x9E00_BASEADDR + VENDOR_0x9E00_SIZE)) {
        return REG_TYPE::VENDOR_0x9E00;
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

void MSA::internal_write_latch(uint16_t addr, uint16_t val) {
    uint16_t oldval = internal_read(addr);
    uint16_t newval = oldval | val;
    if(oldval != newval) {
        internal_word_write(addr, newval);
    }
}

void MSA::internal_bits_write(uint16_t addr, uint16_t bits, uint16_t val) { // bits 1 for write
    val = (internal_read(addr) & (~bits)) | val;
    internal_word_write(addr, val);
}

void MSA::internal_bits_write_latch(uint16_t addr, uint16_t bits, uint16_t val) { // bits 1 for write
    // val = (internal_read(addr) & (~bits)) | val;
    // internal_write_latch(addr, val);
    uint16_t oldval = internal_read(addr);
    uint16_t newval = oldval | (val & bits);
    if(oldval != newval) {
        internal_word_write(addr, newval);
    }
}

void MSA::internal_write_bit(uint16_t addr, uint8_t idx, uint8_t val) { // idx: 0-15, val:0-1
    internal_bits_write(addr, 1 << idx, val << idx);
}

void MSA::internal_write_bit_latch(uint16_t addr, uint8_t idx, uint8_t val) {
    uint16_t oldval = internal_read(addr);
    uint16_t newval = oldval | (val << idx);
    if(oldval != newval) {
        internal_word_write(addr, newval);
    }
}

void MSA::internal_write_bitx(uint16_t addr, uint8_t bit_end, uint8_t bit_start, uint16_t data) {
    uint16_t val = internal_read(addr);
    uint16_t mask = app::msa::get_mask(bit_end, bit_start) & 0xffff;
    val &= ~mask;
    val |= (data << bit_start) & mask;
    internal_word_write(addr, val);
}

void MSA::internal_write_bitx_latch(uint16_t addr, uint8_t bit_end, uint8_t bit_start, uint16_t data) {
    uint16_t val = internal_read(addr);
    uint16_t mask = app::msa::get_mask(bit_end, bit_start) & 0xffff;
    // val &= ~mask; //do not clear mask in latch reg
    val |= (data << bit_start) & mask;
    internal_word_write(addr, val);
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

// void MSA::internal_write_multiword(uint16_t start_addr, uint8_t* data, uint8_t datasize) {
//     REG_TYPE regType = within(start_addr);
//     if(regType != within(start_addr + (datasize / sizeof(uint16_t) - 1))) { // end_addr= start_addr + (datasize / sizeof(uint16_t) - 1)
//         return;
//     }

//     uint64_t startTick = sys_hrc.current();
//     while (sys_hrc.gettime_diff(startTick) < (DATA_COHERENCY_TIMEOUT * sys_hrc.MS_TICKS)) {
//         #if MULTI_WORD_WRITE_DIS_ISR
//         taskDISABLE_INTERRUPTS(); //dis read isr before check flag
//         #endif
//         if (!sys_msa.check_multi_word_read_flag(regType)) {

//             internal_write_multiword_sub(start_addr, data, datasize, regType);

//             #if MULTI_WORD_WRITE_DIS_ISR
//             taskENABLE_INTERRUPTS();
//             #endif
//             return;
//         }
//         #if MULTI_WORD_WRITE_DIS_ISR
//         taskENABLE_INTERRUPTS();
//         #endif
//     }
//     //if timeout, write val and clear flag
//     internal_write_multiword_sub(start_addr, data, datasize, regType);
//     sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 0; 

// }

void MSA::internal_write_multiword(uint16_t start_addr, uint8_t* data, uint8_t datasize, uint16_t step) {
    REG_TYPE regType = within(start_addr);
    if(regType != within(start_addr + step *(datasize / sizeof(uint16_t) - 1))) { // end_addr= start_addr + step *(datasize / sizeof(uint16_t) - 1)
        return;
    }
    uint16_t *data_ptr = (uint16_t *)data;
    uint16_t dataRegLen = datasize / sizeof(uint16_t);
    if( dataRegLen > 4) { //max uint64_t
        return;
    }

    uint64_t startTick = sys_hrc.current();
    while (sys_hrc.gettime_diff(startTick) < (DATA_COHERENCY_TIMEOUT * sys_hrc.MS_TICKS)) {
        #if MULTI_WORD_WRITE_DIS_ISR
        taskDISABLE_INTERRUPTS(); //dis read isr before check flag
        #endif
        if (!sys_msa.check_multi_word_read_flag(regType)) {

            if(step ==1) { //method 1
                internal_write_multiword_sub(start_addr, data, datasize, regType);
            } else {    //method 2
                for(uint16_t i=0; i<dataRegLen; i++) {
                    internal_word_write_sub(start_addr + i*step, data_ptr[i], regType);
                }
            }

            #if MULTI_WORD_WRITE_DIS_ISR
            taskENABLE_INTERRUPTS();
            #endif
            return;
        }
        #if MULTI_WORD_WRITE_DIS_ISR
        taskENABLE_INTERRUPTS();
        #endif
    }
    //if timeout, write val and clear flag
    if(step ==1) { //method 1
        internal_write_multiword_sub(start_addr, data, datasize, regType);
    } else {    //method 2
        for(uint16_t i=0; i<dataRegLen; i++) {
            internal_word_write_sub(start_addr + i*step, data_ptr[i], regType);
        }
    }
    sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 0; 

}

void MSA::internal_write_multiword_sub(uint16_t start_addr, uint8_t* data, uint8_t datasize, REG_TYPE regType) {

    if (REG_TYPE::INVALID_REG != regType) {
        switch (regType /* expression */) {
        case REG_TYPE::CFP_NVR /* value */:
            //_cfp_nvr[addr - CFP_NVR_BASEADDR] = val;
            break;
        case REG_TYPE::USER_NVR /* All  */:
            memcpy(&_user_nvr[start_addr - CFP_USER_NVR_BASEADDR], data, datasize);
            break;
        case REG_TYPE::MODULE_VR1 /* value */:
            memcpy(&_module_vr1[start_addr - MODULE_VR1_BASEADDR], data, datasize);
            break;
        case REG_TYPE::NETWORK_VR1 /* value */:
            memcpy(&_network_vr1[start_addr - NETWORK_VR1_BASEADDR], data, datasize);
            break;
        case REG_TYPE::NETWORK_VR2 /* value */:
            memcpy(&_network_vr2[start_addr - NETWORK_VR2_BASEADDR], data, datasize);
            break;
        case REG_TYPE::HOST_VR1 /* value */:
            memcpy(&_host_vr1[start_addr - HOST_VR1_BASEADDR], data, datasize);
            break;
        case REG_TYPE::NETWORK_PM_VR2 /* value */:
            memcpy(&_network_pm_vr2[start_addr - NETWORK_PM_VR2_BASEADDR], data, datasize);
            break;
        case REG_TYPE::BULK_DATA_VR /* value */:
            memcpy(&sys_ddbg._regs[start_addr - BULK_DATA_VR_BASEADDR + BULK_DATA_REDEFINE_OFFSET], data, datasize);
            break;
        case REG_TYPE::BULK1_DATA_VR /* value */:
            memcpy(&sys_ddbg._regs[start_addr - BULK1_DATA_VR_BASEADDR + BULK_DATA_REDEFINE_OFFSET], data, datasize);
            break;
        case REG_TYPE::VENDOR_PRIVATE /* value */:
            memcpy(&_vendor_private[start_addr - VENDOR_PRIVATE_BASEADDR], data, datasize);
            break;
        case REG_TYPE::EXT_VENDOR_PRIVATE /* value */:
            memcpy(&_ext_vendor_private[start_addr - EXT_VENDOR_PRIVATE_BASEADDR], data, datasize);
            break;
#if HAS_ODCC                
        case REG_TYPE::ODCC_PRIVATE /* value */:
            memcpy(&_odcc_private[start_addr - ODCC_PRIVATE_BASEADDR], data, datasize);
            break;
        // case REG_TYPE::CDB_0xAC00 /* value */:
        //     *((uint64_t *)&sys_cdb._regs[start_addr - cdb::CDB::CDB_BASEADDR]) = mem_data;
        //     break;
#endif            
        case REG_TYPE::VENDOR_0x9600 /* value */:
            memcpy(&_vendor_0x9600[start_addr - VENDOR_0x9600_BASEADDR], data, datasize);
            break;
        case REG_TYPE::VENDOR_0x9700 /* value */:
            memcpy(&_vendor_0x9700[start_addr - VENDOR_0x9700_BASEADDR], data, datasize);
            break;
        case REG_TYPE::VENDOR_0x9800 /* value */:
            memcpy(&_vendor_0x9800[start_addr - VENDOR_0x9800_BASEADDR], data, datasize);
            break;
        case REG_TYPE::VENDOR_0x9E00 /* value */:
            memcpy(&_vendor_0x9E00[start_addr - VENDOR_0x9E00_BASEADDR], data, datasize);
            break;
        case REG_TYPE::CFG_COMMON_PRIVATE /* value */:
            memcpy(&sys_msa._cfp_cfg_common_ptr[start_addr - CFG_COMMON_BASEADDR], data, datasize);
            break;
        case REG_TYPE::CFG_OTHER_PRIVATE /* value */:
            memcpy(&sys_msa._cfp_cfg_other_ptr[start_addr - CFG_OTHER_BASEADDR], data, datasize);
            break;
        case REG_TYPE::VENDOR_0xD800 /* value */:
            memcpy(&sys_msa._vendor_0xD800[start_addr - VENDOR_0xD800_BASEADDR], data, datasize);
            break;
        }
    }
  

}

void MSA::internal_write_uint64(uint16_t start_addr, uint64_t data, uint8_t endian, uint16_t step) {
    #if HAS_DATA_COHERENCY
    uint16_t memdata[4];

    if (endian == pdLITTLE_ENDIAN) { 
        memcpy(memdata, &data, sizeof(memdata));
    } else {
        memdata[0] = (data >> 48 & 0xffff);
        memdata[1] = (data >> 32 & 0xffff);
        memdata[2] = (data >> 16 & 0xffff);
        memdata[3] = (data >> 0 & 0xffff);
    }

    internal_write_multiword(start_addr, (uint8_t *)memdata, sizeof(memdata), step);
    
    #else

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
    #endif
}

void MSA::internal_write_uint48(uint16_t start_addr, uint64_t data, uint8_t endian, uint16_t step) {
    #if HAS_DATA_COHERENCY
    uint16_t memdata[3];

    if (endian == pdLITTLE_ENDIAN) { 
        memcpy(memdata, &data, sizeof(memdata));
    } else {
        memdata[0] = (data >> 32 & 0xffff);
        memdata[1] = (data >> 16 & 0xffff);
        memdata[2] = (data >> 0 & 0xffff);
    }

    internal_write_multiword(start_addr, (uint8_t *)memdata, sizeof(memdata), step);
    
    #else

    if (endian == pdLITTLE_ENDIAN) {  
        MSA::internal_write(start_addr, (data >> 0) & 0xffff);
        MSA::internal_write(start_addr + 1, (data >> 16) & 0xffff);
        MSA::internal_write(start_addr + 2, (data >> 32) & 0xffff);
    } else {
        MSA::internal_write(start_addr, (data >> 32) & 0xffff);
        MSA::internal_write(start_addr + 1, (data >> 16) & 0xffff);
        MSA::internal_write(start_addr + 2, (data >> 0) & 0xffff);
    }
    #endif
}

void MSA::internal_write_string(uint16_t start_addr, uint8_t *data, uint16_t data_len, uint8_t endian) { // data_len must be a even number
        uint16_t i, val;
        for (i = 0; i < data_len / 2; i++) {
            if (endian == pdLITTLE_ENDIAN) {
                val = data[2 * i + 1] << 8 | data[2 * i]; //little-endian
            }else {
                val = data[2 * i] << 8 | data[ 2 * i + 1]; //big-endian
            }
            MSA::internal_write(start_addr, val);
            start_addr += 1;
        }
}

void MSA::internal_read_string(uint16_t start_addr, uint16_t reg_len, uint8_t *data, uint8_t endian) {
        uint16_t i, val;
        for (i = 0; i < reg_len; i++) {
            val = MSA::internal_read(start_addr);
            if (endian == pdLITTLE_ENDIAN) {
                data[2 * i] = val & 0xff;  //little-endian
                data[2 * i + 1] = val >> 8 & 0xff;
            }else {
                data[2 * i] = val >> 8 & 0xff;  //big-endian
                data[2 * i + 1] = val & 0xff;
            }
            start_addr += 1;
        }
}

void MSA::internal_write_uint32(uint16_t start_addr, uint32_t data, uint8_t endian, uint16_t step) {
    #if HAS_DATA_COHERENCY
    uint16_t memdata[2];

    if (endian == pdLITTLE_ENDIAN) { 
        memcpy(memdata, &data, sizeof(memdata));
    } else {
        memdata[0] = (data >> 16 & 0xffff);
        memdata[1] = (data >> 0 & 0xffff);
    }

    internal_write_multiword(start_addr, (uint8_t *)memdata, sizeof(memdata), step);
    
    #else

    if (endian == pdLITTLE_ENDIAN) {  
        MSA::internal_write(start_addr, (data >> 0) & 0xffff);
        MSA::internal_write(start_addr + 1, (data >> 16) & 0xffff);
    } else {
        MSA::internal_write(start_addr, (data >> 16) & 0xffff);
        MSA::internal_write(start_addr + 1, (data >> 0) & 0xffff);
    }

    #endif
}

void MSA::internal_write_uint32_latch(uint16_t start_addr, uint32_t data, uint8_t endian, uint16_t step) {
    uint32_t oldval = internal_read_uint32(start_addr, endian);
    if(oldval == 0 && data != 0) {
        internal_write_uint32(start_addr, data, endian);
    }
}

void MSA::internal_write_float(uint16_t start_addr, float data, uint8_t endian, uint16_t step) {
    #if HAS_DATA_COHERENCY
    uint16_t memdata[2];

    if (endian == pdLITTLE_ENDIAN) { 
        memcpy(memdata, &data, sizeof(memdata));
    } else {
        uint16_t ratioInt[2];
        memcpy(ratioInt, &data, 4);
        memdata[0] = ratioInt[1];
        memdata[1] = ratioInt[0];
    }

    internal_write_multiword(start_addr, (uint8_t *)memdata, sizeof(memdata), step);
    
    #else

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
    #endif
}

void MSA::internal_word_write(uint16_t addr, uint16_t val) { // internal write, without regMask/RegCb
    REG_TYPE regType = within(addr);
    if(REG_TYPE::INVALID_REG != regType) {
        internal_word_write_sub(addr, val, regType);
    } 
    // else if (cdb::CDB::within(addr)) { 
    //     cdb::CDB::internal_write(addr, val);
    // }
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
#if HAS_ODCC                
        case REG_TYPE::ODCC_PRIVATE /* value */:
            _odcc_private[addr - ODCC_PRIVATE_BASEADDR] = val;
            break;
        // case REG_TYPE::CDB_0xAC00 /* value */:
        //     sys_cdb._regs[addr - cdb::CDB::CDB_BASEADDR] = val;
        //     break;
#endif            
        case REG_TYPE::VENDOR_0x9600 /* value */:
            _vendor_0x9600[addr - VENDOR_0x9600_BASEADDR] = val;
            break;
        case REG_TYPE::VENDOR_0x9700 /* value */:
            _vendor_0x9700[addr - VENDOR_0x9700_BASEADDR] = val;
            break;
        case REG_TYPE::VENDOR_0x9800 /* value */:
            _vendor_0x9800[addr - VENDOR_0x9800_BASEADDR] = val;
            break;
        case REG_TYPE::VENDOR_0x9E00 /* value */:
            _vendor_0x9E00[addr - VENDOR_0x9E00_BASEADDR] = val;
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
#if TIMING_DEBUG
static uint64_t mdio_write_sub_ticks_used;  //34-54ticks
static uint64_t mdio_write_sub1_ticks_used; //7ticks
static uint64_t mdio_write_sub2_ticks_used; //19ticks
#endif
// external write, with regMask/RegCb
void MSA::external_write(uint16_t addr, uint16_t val) {
    REG_TYPE regType = within(addr);
    sys_msa.external_write_sub(addr, val, regType);
}

void MSA::external_write_sub(uint16_t addr, uint16_t val, REG_TYPE regType) {
    #if TIMING_DEBUG
    uint64_t ticks_start = sys_hrc.current();
    #endif
    uint16_t regMask;
    uint16_t postion;
    uint16_t finalVal;
    uint16_t oldVal = internal_read_sub(addr, regType);
    // oldVal = MSA::internal_read(addr);

    #if TIMING_DEBUG
    mdio_write_sub1_ticks_used = sys_hrc.current() - ticks_start; //7ticks(before), 4ticks(optimized)
    #endif

    switch (regType /* expression */) {
    case REG_TYPE::CFP_NVR /* All RO  */:
        break;
    case REG_TYPE::USER_NVR /* All  */:
        if (sys_msa.anyNvrPasswordIsVerified()) {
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
        if (addr >= 0x9080) { // 0x9080 ~0x90ff
            if(addr == 0x90A7) {
                regMask = 0xe003;
            } else if (addr == 0x90AC) {
                regMask = 0xff03;
            } else if (addr == 0x90B3) {
                regMask = 0xff83; //0b1111111110000011
            } else if (addr == 0x90DB) {
                regMask = 0xf0C3; //0b1111000011000011
            } else if (addr == 0x90EB) {
                regMask = 0xf003; //0b1111000000000011
            }  else if (addr == 0x90EF) {
                regMask = 0x7FFF; //only bit15 RW
            #if HAS_SOP_AVERAGE
            }   else if (addr == 0x90f0) {
                regMask = 0xfff0; //bit0~3 RW
            #endif
            } else if ((addr >= 0x90A8 && addr <= 0x90AB)
                        || (addr >= 0x90AD && addr <= 0x90B2)
                        || (addr >= 0x90D4 && addr <= 0x90DA)
                        || (addr >= 0x90EC && addr <= 0x90EE)) {
                regMask = 0;
            } else {
                regMask = 0xffff;
            }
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
#if HAS_ODCC        
    case REG_TYPE::ODCC_PRIVATE /* value */:
        regMask = app::odcc::getRegMask(addr);
        finalVal = _odcc_private[addr - ODCC_PRIVATE_BASEADDR];
        finalVal = (val & (~regMask)) /* get RW bit*/ | (finalVal & regMask);  /*mask RO bit*/
        _odcc_private[addr - ODCC_PRIVATE_BASEADDR] = finalVal;
        break;
    // case REG_TYPE::VENDOR_0xAC00 /* value */:
    //     _vendor_0xAC00[addr - VENDOR_0xAC00_BASEADDR] = val;
    //     break;
#endif
    case REG_TYPE::VENDOR_0x9600 /* value */:
        // regMask = addr<VENDOR_0x9600_BUFF_ADDR? 0x0000: 0xffff; 
        if((addr >= 0x960B && addr <=0x960F) || (addr >= 0x9605 && addr <=0x9606)) {
            regMask = 0x0000;
        } else if(addr == 0x9612 || addr == 0x9613) {
            regMask = 0x0C03;  //0b110000000011
        } else if(addr == 0x9614) {
            regMask = 0x0D03;  //0b110100000011
        } else {
            regMask = 0xffff;
        }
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
    case REG_TYPE::VENDOR_0x9E00 /* value */:
        regMask = 0x0000; 
        finalVal = _vendor_0x9E00[addr - VENDOR_0x9E00_BASEADDR];
        finalVal = (val & (~regMask)) /* get RW bit*/ | (finalVal & regMask);  /*mask RO bit*/
        _vendor_0x9E00[addr - VENDOR_0x9E00_BASEADDR] = finalVal;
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
        if(sys_msa.vendorNvrPasswordVerified) {
            if(addr == 0xd818 || addr == 0xd819 || addr == 0xd81A|| addr == 0xd81B || addr == 0xd81C|| addr == 0xd81D
               || addr == 0xd81F|| addr == 0xd820) {
                regMask = 0x0000;    //RW
            } else if (addr >= 0xD800 && addr <= 0xD8FF) { //RO, Call back regs using 0xffff
                regMask = 0xFFFF;
            } else {
                regMask = 0x0000;    //RW
            }
        } else {
            regMask = 0xFFFF;
        }
        
        finalVal = _vendor_0xD800[addr - VENDOR_0xD800_BASEADDR];
        finalVal = (val & (~regMask)) /* get RW bit*/ | (finalVal & regMask);  /*mask RO bit*/
        _vendor_0xD800[addr - VENDOR_0xD800_BASEADDR] = finalVal; 
        break;
    default:
        break;
    }
    #if TIMING_DEBUG
    mdio_write_sub2_ticks_used = sys_hrc.current() - ticks_start; //30ticks(before),19ticks(optimized)
    #endif

    if (lookup_regCb_only(addr, val, oldVal)) {
        task_dip.write(addr, val, oldVal);
    }

    #if TIMING_DEBUG
    mdio_write_sub_ticks_used = sys_hrc.current() - ticks_start; //105ticks(before),34 -54ticks(binarysearch)
    #endif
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
    if ((addr >= 0xbc00) && (addr <= 0xbdff)) { //bulk data donot support cb
        return false;
    }
    if ((addr >= 0xB640) && (addr <= 0xB647)) { // set host ingress pre emp, lane 0 - 7
        return true;
    }
    #if 1

    int idx= 0;
    if( -1 != (idx = BinarySearch_regcb(addr))) {
        return true;
    }
    
    #else 
    for (int i = 0; i < (sizeof(reg_cb) / sizeof(REG_CALLBACK)); i++) {
        if (addr == reg_cb[i].regAddr) {
            return true;
        }
    }
    
    #endif

    return false;
}

bool lookup_regCb(uint16_t addr, uint16_t val, uint16_t oldVal) {
    if ((addr >= 0xB640) &&
        (addr <= 0xB647)) { // set host ingress pre emp, lane 0 - 7
        return cb_B64x(addr, val, oldVal);
    }

    #if 1

    int idx= 0;
    if( -1 != (idx = BinarySearch_regcb(addr))) {
        #if HAS_LOGGER
        if(addr!=0xb001) { //not record msa password
            logger.log_MSA(addr, val, oldVal);
        }
        #endif
        return reg_cb[idx].reg_callback(val, oldVal); 
    }

    #else
    for (int i = 0; i < (sizeof(reg_cb) / sizeof(REG_CALLBACK)); i++) {
        if (addr == reg_cb[i].regAddr) {            
            // if (!check_before(addr, val, oldVal)) { // on-demand
            //     return false;
            // }
            #if HAS_LOGGER
            if(addr!=0xb001) { //not record msa password
                logger.log_MSA(addr, val, oldVal);
            }
            #endif
            return reg_cb[i].reg_callback(val, oldVal); 
        }
    }
    #endif

    return false;


}

int BinarySearch_regcb(uint16_t addr) {
    int low = 0;
    int high = (sizeof(reg_cb) / sizeof(REG_CALLBACK)) - 1;
    int mid = 0;
    while(low <= high) {
        mid = (low + high) /2;
        if(addr < reg_cb[mid].regAddr) {
            high = mid - 1;
        } else if (addr > reg_cb[mid].regAddr) {
            low = mid + 1;
        } else {
            return mid;
        }
    }
    return -1;
}

int BinarySearch_multi_regs(const MULTI_WORD_REGS * multi_regs, int arr_len, uint16_t addr, int type) {
    int low = 0;
    int high = arr_len - 1;
    int mid = 0;
    if(0 == type) {  //startAddr
        while(low <= high) {
            mid = (low + high) /2;
            if(addr < multi_regs[mid].startAddr) {
                high = mid - 1;
            } else if (addr > multi_regs[mid].startAddr) {
                low = mid + 1;
            } else {
                return mid;
            }
        }
    } else { //endAddr
        while(low <= high) {
            mid = (low + high) /2;
            if(addr < multi_regs[mid].endAddr) {
                high = mid - 1;
            } else if (addr > multi_regs[mid].endAddr) {
                low = mid + 1;
            } else {
                return mid;
            }
        }    
    }

    return -1;
}

//clear buff addr 0x9630-0x96ff
void MSA::clear_all_9600_test_buffer() {
    memset((void*)(&_vendor_0x9600[VENDOR_0x9600_BUFF_ADDR - VENDOR_0x9600_BASEADDR]), 0, (size_t)(2*(VENDOR_0x9600_SIZE +VENDOR_0x9600_BASEADDR-VENDOR_0x9600_BUFF_ADDR)));
}

void MSA::clear_all_9700_alarm_opmon_buf() {
    memset((void*)(&_vendor_0x9700), 0, (size_t)(_vendor_0x9700));
    memset(&val_97dd, 0, sizeof(val_97dd));
    memset(&val_97e0, 0, sizeof(val_97e0));
}

// internal read, no cor
uint16_t MSA::internal_read(uint16_t addr) { // internal read, no cor
    REG_TYPE regType = within(addr);
    if (REG_TYPE::INVALID_REG != regType) {
        return internal_read_sub(addr, regType);
    } else if (cdb::CDB::within(addr)) {
        return cdb::CDB::internal_read(addr);
    }
    return 0xffff;
}

uint16_t MSA::internal_read_sub(uint16_t addr, REG_TYPE regType) { // internal read, no cor
    // uint16_t ret = 0;
    uint16_t ret = 0xffff;
    switch (regType) {
        case REG_TYPE::CFP_NVR /* value */:
            if (sys_ddm.nvrDownloaded) {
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
            #if REDEFINE_9008
            if(0x9008 == addr) {
                return (sys_msa.flag_ApcLock << 5) | (sys_msa.flag_AbcLock << 4) | (sys_msa.flag_ItlaRdy << 3) | (sys_msa.flag_DspBringUp << 2) | (sys_msa.flag_DspFwLoad << 1) | 1;
            }
            #endif 
            ret = _vendor_private[addr - VENDOR_PRIVATE_BASEADDR];
            break;
        case REG_TYPE::EXT_VENDOR_PRIVATE /* value */:
            ret = _ext_vendor_private[addr - EXT_VENDOR_PRIVATE_BASEADDR];
            break;
#if HAS_ODCC            
        case REG_TYPE::ODCC_PRIVATE /* value */:
            ret = _odcc_private[addr - ODCC_PRIVATE_BASEADDR];
            break;
        // case REG_TYPE::VENDOR_0xAC00 /* value */:
        //     ret = _vendor_0xAC00[addr - VENDOR_0xAC00_BASEADDR];
        //     break;
#endif            
        case REG_TYPE::VENDOR_0x9600 /* value */:
            ret = _vendor_0x9600[addr - VENDOR_0x9600_BASEADDR];
            break;
        case REG_TYPE::VENDOR_0x9700 /* value */:
            ret = _vendor_0x9700[addr - VENDOR_0x9700_BASEADDR];
            break;
        case REG_TYPE::VENDOR_0x9800 /* value */:
            ret = _vendor_0x9800[addr - VENDOR_0x9800_BASEADDR];
            break;
        case REG_TYPE::VENDOR_0x9E00 /* value */:
            ret = _vendor_0x9E00[addr - VENDOR_0x9E00_BASEADDR];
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

uint64_t MSA::internal_read_uint48(uint16_t start_addr, uint8_t endian) {
    if (endian == pdLITTLE_ENDIAN) {
        return ((uint64_t)sys_msa.internal_read(start_addr + 2) << 32) | ((uint64_t)sys_msa.internal_read(start_addr + 1) << 16) | (uint64_t)sys_msa.internal_read(start_addr);
    } else {
        return ((uint64_t)sys_msa.internal_read(start_addr) << 32) | ((uint64_t)sys_msa.internal_read(start_addr + 1) << 16) | (uint64_t)sys_msa.internal_read(start_addr + 2);
    }
}
uint64_t MSA::internal_read_uint64(uint16_t start_addr, uint8_t endian) {
    if (endian == pdLITTLE_ENDIAN) {
        return ((uint64_t)sys_msa.internal_read(start_addr + 3) << 48) | ((uint64_t)sys_msa.internal_read(start_addr + 2) << 32) | ((uint64_t)sys_msa.internal_read(start_addr + 1) << 16) | (uint64_t)sys_msa.internal_read(start_addr);
    } else {
        return ((uint64_t)sys_msa.internal_read(start_addr) << 48) | ((uint64_t)sys_msa.internal_read(start_addr + 1) << 32) | ((uint64_t)sys_msa.internal_read(start_addr + 2) << 16)| (uint64_t)sys_msa.internal_read(start_addr + 3);
    }
}

float MSA::internal_read_float(uint16_t start_addr, uint8_t endian) {
    float val;
    uint16_t temp[2];
    if (endian == pdLITTLE_ENDIAN) {
        temp[0] = sys_msa.internal_read(start_addr);
        temp[1] = sys_msa.internal_read(start_addr +1);
        memcpy(&val, temp, sizeof(float));
        return val;
    } else {
        temp[1] = sys_msa.internal_read(start_addr);
        temp[0] = sys_msa.internal_read(start_addr +1);
        memcpy(&val, temp, sizeof(float));
        return val;    }    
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

#if TIMING_DEBUG
static uint64_t mdio_read_sub_ticks_used;
#endif

uint16_t MSA::external_read_sub(uint16_t addr, REG_TYPE regType) { // add cor func at last, exec in mdio ISR
    #if TIMING_DEBUG
    uint64_t tickstart =sys_hrc.current();
    #endif

    #if HAS_DATA_COHERENCY
    auto_set_multi_word_read_flag(addr, regType);
    #endif
    // uint16_t ret = 0;
    uint16_t ret = 0xffff;
    switch (regType) {
    case REG_TYPE::CFP_NVR:
        // FW version format: customer.major.minor.build.little., for example, 0.2.13.19.1, 
        if (addr == 0x806c) {
            return utils::version::image_A_version() >> 24 & 0xf; // image A, major (x) = 2 
        } else if (addr == 0x806d) {
            return utils::version::image_A_version() >> 16 & 0xff; // image A, minor (y) = 13
        } else if (addr == 0x807b) {                                                                            
            return utils::version::image_B_version() >> 24 & 0xf; // image B, major (x)
        } else if (addr == 0x807c) {
            return utils::version::image_B_version() >> 16 & 0xff; // image B, minor (y)
        } else if (addr == 0x807f) {
            return _v807f;
        } else if (addr == 0x81ff) {
            return _v81ff;
        }

        if (sys_ddm.nvrDownloaded) {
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
        // ret = sys_msa.anyNvrPasswordIsVerified() ?  _user_nvr[addr - CFP_USER_NVR_BASEADDR] : 0xffff;//remove read password
        ret = _user_nvr[addr - CFP_USER_NVR_BASEADDR];
        break;
    case REG_TYPE::VENDOR_NVR /* value */:
        // ret = _vendor_nvr[addr - CFP_VENDOR_NVR_BASEADDR];
        ret = sys_msa.vendorNvrPasswordVerified ? _vendor_nvr[addr - CFP_VENDOR_NVR_BASEADDR] : 0xffff;
        break;
    case REG_TYPE::MODULE_VR1 /* value */:
        ret = (addr >= 0xB000 && addr <= 0xB003) ? 0xffff : _module_vr1[addr - MODULE_VR1_BASEADDR];
        if(addr == 0xb01d){
            ret = sys_msa.val_b01d.word;
        } else if(addr == 0xb023){
            ret = sys_msa.val_b023.word;
        }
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
            return (image_A_build<< 8 | image_B_build);
        }
        #if REDEFINE_9008
        if(0x9008 == addr) {
            return (sys_msa.flag_ApcLock << 5) | (sys_msa.flag_AbcLock << 4) | (sys_msa.flag_ItlaRdy << 3) | (sys_msa.flag_DspBringUp << 2) | (sys_msa.flag_DspFwLoad << 1) | 1;
        }
        #endif
        static uint32_t current_sec = sys_hrc.current()/utils::clock::hrc::SEC_TICKS;
        if(0x90DC ==addr) { //MSB
            // return task_polling_slow.total_seconds;
            current_sec = sys_hrc.current()/utils::clock::hrc::SEC_TICKS;
            return (uint16_t)(current_sec >>16 & 0xffff);
        } else if(0x90dd == addr) {    //LSB
            return (uint16_t)(current_sec & 0xffff);
        } else if(0x90de == addr) {
            uint8_t image_A_little = utils::version::image_A_version() & 0xff;
            uint8_t image_B_little = utils::version::image_B_version() & 0xff;
            return (image_A_little<< 8 | image_B_little); 
        } else if(0x90df == addr) {
            return _vendor_0xD800[0xd808 - VENDOR_0xD800_BASEADDR]; // Copy of 0xD808
        } else if(0x90e0 == addr) {
            return _vendor_0xD800[0xd809 - VENDOR_0xD800_BASEADDR]; // Copy of 0xD809
        } else if(0x90e1 == addr) {
            return _vendor_0xD800[0xd80a - VENDOR_0xD800_BASEADDR]; // Copy of 0xD80A
        } else if(0x90e2 == addr) {
            return _vendor_0xD800[0xd80b - VENDOR_0xD800_BASEADDR]; // Copy of 0xD80B
        } else if(0x90e3 == addr) {
            return mcu_flash.hardware_version_id();  //Hardware Version ID
        } else if(0x90e4 == addr) {
            return mcu_flash.dsp_encryption_type(); //DSP Encryption Type
        } else if(0x90e5 == addr) {
            return _vendor_0xD800[0xd817 - VENDOR_0xD800_BASEADDR]; // Copy of 0xD817
        } else if(0x90e9 == addr) {
            return (uint16_t)(sys_msa.overtemp_hour_keep & 0xffff);
        }
        #if !HAS_DATA_COHERENCY
        sys_msa.set_multi_word_flag(addr);
        #endif
        ret = _vendor_private[addr - VENDOR_PRIVATE_BASEADDR];
        break;
    case REG_TYPE::EXT_VENDOR_PRIVATE /* value */:     
        if(0x926f == addr) {
            ret = sys_msa.vendorNvrPasswordVerified ? _ext_vendor_private[addr - EXT_VENDOR_PRIVATE_BASEADDR] : 0xffff;
        } else {
            ret = _ext_vendor_private[addr - EXT_VENDOR_PRIVATE_BASEADDR];
        }
        break;
#if HAS_ODCC        
    case REG_TYPE::ODCC_PRIVATE /* value */:
        if (0x951E == addr) {
            return (utils::version::Active_version() >> 16) & 0x0fff;
        } else if (0x951F == addr) {
            return utils::version::Inactive_version() >> 16 & 0x0fff;
        }

        ret = _odcc_private[addr - ODCC_PRIVATE_BASEADDR];
        break;
    // case REG_TYPE::VENDOR_0xAC00 /* value */:
    //     ret = _vendor_0xAC00[addr - VENDOR_0xAC00_BASEADDR];
    //     break;
#endif        
    case REG_TYPE::VENDOR_0x9600 /* value */:
        ret = _vendor_0x9600[addr - VENDOR_0x9600_BASEADDR];
        break;
    case REG_TYPE::VENDOR_0x9700 /* value */:
        if(0x97dd == addr) {
            ret = sys_msa.val_97dd.word;
            memset(&sys_msa.val_97dd,0,sizeof(sys_msa.val_97dd)); //COR
            return ret;
        }
        if(0x97e0 == addr) {
            ret = sys_msa.val_97e0.word;
            memset(&sys_msa.val_97e0,0,sizeof(sys_msa.val_97e0));//COR
            return ret;
        }   
        ret = _vendor_0x9700[addr - VENDOR_0x9700_BASEADDR];
        break;
    case REG_TYPE::VENDOR_0x9800 /* value */:
        ret = _vendor_0x9800[addr - VENDOR_0x9800_BASEADDR];
        break;
    case REG_TYPE::VENDOR_0x9E00 /* value */:
        ret = _vendor_0x9E00[addr - VENDOR_0x9E00_BASEADDR];
        break;
    case REG_TYPE::CFG_COMMON_PRIVATE /* value */:
        ret = sys_msa.vendorNvrPasswordVerified ? sys_msa._cfp_cfg_common_ptr[addr - CFG_COMMON_BASEADDR] : 0xffff;
        // ret = sys_msa._cfp_cfg_common_ptr[addr - CFG_COMMON_BASEADDR];
        break;
    case REG_TYPE::CFG_OTHER_PRIVATE /* value */:
        ret = sys_msa.vendorNvrPasswordVerified ? sys_msa._cfp_cfg_other_ptr[addr - CFG_OTHER_BASEADDR] : 0xffff;
        // ret = sys_msa._cfp_cfg_other_ptr[addr - CFG_OTHER_BASEADDR];
        break;
    case REG_TYPE::VENDOR_0xD800 /* value */:
        if(!sys_msa.vendorNvrPasswordVerified) return 0xffff;
    
        if (0xD804 == addr) {
            return utils::version::image_A_version() >> 16;
        } else if (0xD805 == addr) {
            return utils::version::image_A_version() & 0xffff;
        } else if (0xD806 == addr) {
            return utils::version::image_B_version() >> 16;
        } else if (0xD807 == addr) {
            return utils::version::image_B_version() & 0xffff;
        } else if (0xD80D == addr) {
            return utils::version::Active_version() >> 16;
        } else if (0xD80E == addr) {
            return utils::version::Active_version() & 0xffff;
        } else if (0xD80F == addr) {
            return utils::version::Inactive_version() >> 16;
        } else if (0xD810 == addr) {
            return utils::version::Inactive_version() & 0xffff;
        } else if (0xD811 == addr) {
            return mcu_flash.hardware_version_id();
        } else if (0xD815 == addr) {
            return mcu_flash.dsp_encryption_type();
        }    
        ret = _vendor_0xD800[addr - VENDOR_0xD800_BASEADDR];
        break;
    }
    sys_msa.cor_sub(addr, regType);
    #if TIMING_DEBUG
    // sys_hrc.wait_us(16);
    mdio_read_sub_ticks_used = sys_hrc.gettime_diff(tickstart); //max 45ticks/5= 9us
    #endif
    return ret;
}
//multi-word(float) read
void MSA::set_multi_word_flag(uint16_t addr) {
    if (!(  (addr >=0x905A && addr <= 0x906D) 
         || (addr >=0x9098 && addr <= 0x909D)
         || (addr >=0x9050 && addr <= 0x9051) )){
        return;
    }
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
    if (!(  (addr >=0x905A && addr <= 0x906D) 
         || (addr >=0x9098 && addr <= 0x909D)
         || (addr >=0x9050 && addr <= 0x9051) )){
        return false;
    }
    for (int i = 0; i < (sizeof(reg_multi) / sizeof(REG_MULTI)); i++) {
        if (addr == reg_multi[i].regAddr) {
            return multi_word_flag(reg_multi[i].flag_id);
        }
    }
    return false;
}

#if TIMING_DEBUG
static uint64_t readflag_ticks_used;
#endif
//exec in mdio ISR, need short time consuming 
void MSA::auto_set_multi_word_read_flag(uint16_t addr, REG_TYPE regType) {
    #if TIMING_DEBUG 
    uint64_t tick_start = sys_hrc.current();
    #endif
    switch (regType) {
    case REG_TYPE::NETWORK_VR2: {
        for(uint16_t i = 0; i < (sizeof(NETWORK_VR2_MULTI_WORD_ADDR)/sizeof(MULTI_WORD_REGS)); i ++) {
            if(addr == NETWORK_VR2_MULTI_WORD_ADDR[i].startAddr) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 1;
                // sys_msa.multi_word_flag((int)(regType) - 1, true);
            } else if(addr == NETWORK_VR2_MULTI_WORD_ADDR[i].endAddr) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 0;
                // sys_msa.multi_word_flag((int)(regType) - 1, false);
            }
        } 
    } break; 
    case REG_TYPE::HOST_VR1: {
        for(uint16_t i = 0; i < (sizeof(HOST_VR1_MULTI_WORD_ADDR)/sizeof(MULTI_WORD_REGS)); i ++) {
            if(addr == HOST_VR1_MULTI_WORD_ADDR[i].startAddr) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 1;
            } else if(addr == HOST_VR1_MULTI_WORD_ADDR[i].endAddr) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 0;
            }
        } 
    } break;
    case REG_TYPE::NETWORK_PM_VR2: {
        if(addr >= 0xb800 && addr <= 0xb870) {  // 0xb800 - 0xb870
            if(0 == (addr - 0xb800) % 0x20) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 1;
            } else if(0 == (addr - 0xb810) % 0x20) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 0;
            }
        } 
    } break;
    case REG_TYPE::VENDOR_PRIVATE: {
        if(addr >= 0x905a && addr <= 0x906d) {  // 0x905a - 0x906d
            if(0 == (addr - 0x905a) %2) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 1;
                // sys_msa.multi_word_flag((int)(regType) - 1, true);
            } else if(0 == (addr - 0x905b) %2) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 0;
                // sys_msa.multi_word_flag((int)(regType) - 1, false);
            }
        } else if (addr >= 0x906e && addr <= 0x9095) { // 0x906e - 0x9095
            if(0 == (addr - 0x906e) %4) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 1;
                // sys_msa.multi_word_flag((int)(regType) - 1, true);
            } else if(0 == (addr - 0x9071) %4) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 0;
                // sys_msa.multi_word_flag((int)(regType) - 1, false);
            }
        } else {
            #if 0
            int idx =0;
            if( -1 != (idx = BinarySearch_multi_regs(VENDOR_PRIVATE_MULTI_WORD_ADDR, sizeof(VENDOR_PRIVATE_MULTI_WORD_ADDR)/sizeof(MULTI_WORD_REGS), addr, 0))) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 1;
            } else if( -1 != (idx = BinarySearch_multi_regs(VENDOR_PRIVATE_MULTI_WORD_ADDR, sizeof(VENDOR_PRIVATE_MULTI_WORD_ADDR)/sizeof(MULTI_WORD_REGS), addr, 1))) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 0;
            }
            #else
            for(uint16_t i = 0; i < (sizeof(VENDOR_PRIVATE_MULTI_WORD_ADDR)/sizeof(MULTI_WORD_REGS)); i ++) {
                if(addr == VENDOR_PRIVATE_MULTI_WORD_ADDR[i].startAddr) {
                    sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 1;
                    // sys_msa.multi_word_flag((int)(regType) - 1, true);
                } else if(addr == VENDOR_PRIVATE_MULTI_WORD_ADDR[i].endAddr) {
                    sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 0;
                    // sys_msa.multi_word_flag((int)(regType) - 1, false);
                }
            } 
            #endif
        }       
    } break;
    case REG_TYPE::ODCC_PRIVATE: {
        if(addr >= 0x94dc && addr <= 0x951a) {  // 0x94dc - 0x951a
            if((0 == (addr - 0x94dc) %9 ) || (0 == (addr - 0x94e0) %9 )) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 1;
            } else if((0 == (addr - 0x94df) %9 ) || (0 == (addr - 0x94e3) %9 )) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 0;
            }
        } else {
            for(uint16_t i = 0; i < (sizeof(ODCC_PRIVATE_MULTI_WORD_ADDR)/sizeof(MULTI_WORD_REGS)); i ++) {
                if(addr == ODCC_PRIVATE_MULTI_WORD_ADDR[i].startAddr) {
                    sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 1;
                } else if(addr == ODCC_PRIVATE_MULTI_WORD_ADDR[i].endAddr) {
                    sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 0;
                }
            } 
        }
    } break;
    case REG_TYPE::VENDOR_0x9600: {
        if(addr >= 0x9630 && addr <= 0x968b) {  // 0x9630 - 0x968b
            if(0 == (addr - 0x9630) %4) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 1;
            } else if(0 == (addr - 0x9633) %4) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 0;
            }
        } else if (addr >= 0x969b && addr <= 0x96ea) { // 0x969b - 0x96ea
            if(0 == (addr - 0x969b) %4) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 1;
            } else if(0 == (addr - 0x969e) %4) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 0;
            }
        } else {
            for(uint16_t i = 0; i < (sizeof(VENDOR_0x9600_MULTI_WORD_ADDR)/sizeof(MULTI_WORD_REGS)); i ++) {
                if(addr == VENDOR_0x9600_MULTI_WORD_ADDR[i].startAddr) {
                    sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 1;
                } else if(addr == VENDOR_0x9600_MULTI_WORD_ADDR[i].endAddr) {
                    sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 0;
                }
            }
        }
    } break;
    case REG_TYPE::VENDOR_0x9800: {
        if(addr <= 0x9BEF) { //lookup table takes too long
            if(0 == (addr - 0x9800) % 4) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 1;
            } else if (0 == (addr - 0x9803) % 4) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 0;
            } 
        }
    } break;

    case REG_TYPE::VENDOR_0x9E00: {
        if(addr <= 0x9f66) { //lookup table takes too long
            if((0 == (addr - 0x9e00) % 9) || (0 == (addr - 0x9e04) % 9)){
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 1;
            } else if ((0 == (addr - 0x9e03) % 9) || (0 == (addr - 0x9e07) % 9)) {
                sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = 0;
            } 
        }
    } break;

    } //end of switch
    #if TIMING_DEBUG
    readflag_ticks_used = sys_hrc.gettime_diff(tick_start);
    #endif
}
void MSA::set_multi_word_read_flag(REG_TYPE regType, uint8_t val) {
    sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1] = val;
}

bool MSA::check_multi_word_read_flag(REG_TYPE regType) {
    return 1 == sys_msa._multi_word_read_flag[(uint8_t)(regType) - 1];
    // return sys_msa.multi_word_flag((int)(regType) - 1);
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
            if(addr == 0xb023) {
                memset(&sys_msa.val_b023.word, 0, sizeof(sys_msa.val_b023.word)); 
            }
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
    case REG_TYPE::VENDOR_PRIVATE:
        if (((addr >=0x9100) && (addr <=0x91ae))
            ||(addr == 0x9097)) {
            _vendor_private[addr - VENDOR_PRIVATE_BASEADDR] = 0;
        }
        break;
    case REG_TYPE::EXT_VENDOR_PRIVATE:
        break;
#if HAS_ODCC
    case REG_TYPE::ODCC_PRIVATE /* value */:
        if ((addr >= 0x9467 && addr <= 0x94D6) ||
            (addr >= 0x9441 && addr <= 0x9442)) {
            _odcc_private[addr - ODCC_PRIVATE_BASEADDR] = 0;
        }
        break;
#endif
    case REG_TYPE::VENDOR_0x9700 /* value */:
        if ((addr >= 0x97dc && addr <= 0x97e2)) {   //ALARM 
            _vendor_0x9700[addr - VENDOR_0x9700_BASEADDR] = 0;
        }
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
    uint8_t state;
    switch (prgAlrmSrc) {
    case PRGALRM_NOT_ACTIVE:
        state = 0;
        break;
    case PRGALRM_HIPWRON:
        state = val_b01d.bit.hiPwrOn_RO || task_fsm.is_txOffOrAbove() ? 1 : 0;
        break;
    case PRGALRM_READY:
        state = task_fsm.is_Ready() ? 1 : 0;
        break;
    case PRGALRM_FAULT:
        state = task_fsm.is_Fault() ? 1 : 0;
        break;
    case PRGALRM_RX_ALRM: // RX_LOS + RX_NETWORK_LOL
        state = val_b01d.bit.rxLOS_RO || val_b01d.bit.rxNetworkLOL_RO;
        break;
    case PRGALRM_TX_ALRM: // TX_LOSF + TX_HOST_LOL + TX_CMU_LOL
        state = val_b01d.bit.txLOSF_RO || val_b01d.bit.txHostLOL_RO || val_b01d.bit.txCmuLOL_RO;
        break;
    case PRGALRM_RX_NETWORK_LOL:
        state = val_b01d.bit.rxNetworkLOL_RO;
        break;
    case PRGALRM_TX_LOSF:
        state = val_b01d.bit.txLOSF_RO;
        break;
    case PRGALRM_TX_HOST_LOL:
        state = val_b01d.bit.txHostLOL_RO;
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

void MSA::write_exponent_odcc(uint16_t addr, float val) {
    uint16_t reg_val = app::odcc::reg_val_from_exponent_odcc(val);
    internal_write(addr, reg_val);
}

#if 0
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
#endif 

#if REDEFINE_9008 

void MSA::check_itla_is_ready() {
    if (!itla.wip()) {
        sys_msa.check_itla_isReady_en = false;
        sys_msa.flag_ItlaRdy = true;
        app::msa::MSA::internal_write_bit(0x9009, 1, 1);
    } else {
        sys_msa.flag_ItlaRdy = false;
        app::msa::MSA::internal_write_bit(0x9009, 1, 0);
    }
}

void MSA::check_abc_is_ready() {
    if (imc_abc.stage_get_all() == 0x3f) {
        sys_msa.check_abc_isReady_en = false;
        sys_msa.flag_AbcLock = true;
    } else {
        sys_msa.flag_AbcLock = false;
    }
}


void MSA::wait_itla_is_ready(uint8_t seconds) {
    uint64_t lastTime = sys_hrc.current();
    sys_msa.check_itla_isReady_en = true;
    while (true) {
        if (!sys_msa.flag_ItlaRdy) { // wait itla ready
            utils::rtos::delay(50);
            if (llabs(sys_hrc.current() - lastTime) > (uint64_t)seconds * (uint64_t)utils::clock::hrc::TICKS_PER_S) {
                sys_msa.check_itla_isReady_en = false;
                break;
            }
        } else {
            sys_msa.check_itla_isReady_en = false;
            break;
        }
    }
}

void MSA::wait_abc_is_ready(uint8_t seconds) {
    uint64_t lastTime = sys_hrc.current();
    sys_msa.check_abc_isReady_en = true;
    while (true) {
        if (!sys_msa.flag_AbcLock) { // wait abc ready
            utils::rtos::delay(50);
            if (llabs(sys_hrc.current() - lastTime) > (uint64_t)seconds * (uint64_t)utils::clock::hrc::TICKS_PER_S) {
                sys_msa.check_abc_isReady_en = false;
                break;
            }
        } else {
            sys_msa.check_abc_isReady_en = false;
            break;
        }
    }
}

void MSA::wait_itla_abc_is_ready(uint8_t seconds) {
    uint64_t lastTime = sys_hrc.current();
    sys_msa.check_itla_isReady_en = true;
    sys_msa.check_abc_isReady_en = true;
    while (true) {
        if (sys_msa.flag_AbcLock && sys_msa.flag_ItlaRdy) {
            sys_msa.check_itla_isReady_en = false;
            sys_msa.check_abc_isReady_en = false;
            break;
        }
        if (llabs(sys_hrc.current() - lastTime) > (uint64_t)seconds * (uint64_t)utils::clock::hrc::TICKS_PER_S) {
            sys_msa.check_itla_isReady_en = false;
            sys_msa.check_abc_isReady_en = false;
            break;
        }
        utils::rtos::delay(50);
    }
}

#else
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
            app::msa::MSA::internal_write_bit(0x9008, app::msa::Bit_9008_AbcLock, 1);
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
                app::msa::MSA::internal_write_bit(0x9008, app::msa::Bit_9008_AbcLock, 1);
            }
        }
        if (!itla_is_ready) {
            if (!itla.wip()) {
                itla_is_ready = true;
                app::msa::MSA::internal_write_bit(0x9008, app::msa::Bit_9008_ItlaRdy, 1);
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
#endif

void MSA::stat_pm_over_interval() {
    int16_t outputDBM;
    int16_t inputDBM;
    float outputMW;

    outputDBM = (int16_t)(sys_ddm.getDDMTxPower() * 100);
    inputDBM = (int16_t)(sys_ddm.DDMRxPower() * 100);
    sys_msa.internal_write(0xB4B0, outputDBM); // avg, unit: 0.01dbm
    sys_msa.internal_write(0xB4C0, outputDBM); // minimum
    sys_msa.internal_write(0xB4D0, outputDBM); // maximum
    sys_msa.internal_write(0xB4F0, inputDBM);  // average
    sys_msa.internal_write(0xB500, inputDBM);  // minimum
    sys_msa.internal_write(0xB510, inputDBM);  // maximum
}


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