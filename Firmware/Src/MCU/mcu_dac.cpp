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

#include "mcu_dac.h"
#include "prj_common.h"

namespace mcu {
namespace dac {
DAC_SETUP_t gDACSetup;

static ADI_DACx_TypeDef *VDAC_CHANNELS[] = {
#if defined(MCU_MAIN)
    pADI_DAC0, pADI_DAC1, pADI_DAC4    
#elif defined(MCU_ABC)
    pADI_DAC1, pADI_DAC3, pADI_DAC4,
    pADI_DAC5, pADI_DAC6, pADI_DAC7, pADI_DAC8, pADI_DAC9, pADI_DAC10, pADI_DAC11
#endif
};

VDAC::VDAC() {
    if (a_cfp2::hitless_flag) return;
    
#if defined(MCU_MAIN)
    uint8_t powerDownlist[12] = {0,0,1,1,0,1,1,1,1,1,1,1}; //0: powerup 1:powerdown
    for(int i=0;i<12;i++){
        gDACSetup.dacChan[i].driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL; // drive ability normal
        gDACSetup.dacChan[i].powerDown = powerDownlist[i]; // DAC Top enable
        gDACSetup.dacChan[i].fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5; // DAC fullscale is 2.5V
        gDACSetup.dacChan[i].dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF; // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data),
        gDACSetup.dacChan[i].data = 0;//0x08000000;
    }
#elif defined(MCU_ABC)
    DioCfgPin(pADI_GPIO4,PIN0,P4_0_VDAC3);   // DAC3/P4.0, Refer to Table 204. GPIO Multiplex Table
    DioCfgPin(pADI_GPIO4,PIN1,P4_1_VDAC6);   // DAC6/P4.1
    DioCfgPin(pADI_GPIO4,PIN2,P4_2_VDAC7);   // DAC7/P4.2 
    DioCfgPin(pADI_GPIO4,PIN4,P4_4_VDAC5);   // DAC5/P4.4
    DioCfgPin(pADI_GPIO5,PIN0,P5_0_VDAC8);   // DAC8/P5.0
    DioCfgPin(pADI_GPIO5,PIN1,P5_1_VDAC9);   // DAC9/P5.1
    DioCfgPin(pADI_GPIO5,PIN2,P5_2_VDAC10);  // DAC10/P5.2
    DioCfgPin(pADI_GPIO5,PIN3,P5_3_VDAC11);  // DAC11/P5.3
    uint8_t powerDownlist[12] = {1,0,1,0,0,0,0,0,0,0,0,0}; //0: powerup 1:powerdown
    for(int i=0;i<12;i++){
        gDACSetup.dacChan[i].driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL; // drive ability normal
        gDACSetup.dacChan[i].powerDown = powerDownlist[i]; // DAC Top enable
        gDACSetup.dacChan[i].fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5; // DAC fullscale is 2.5V
        gDACSetup.dacChan[i].dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF; // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data),
        gDACSetup.dacChan[i].data = 0;//0x08000000;
    }
#endif

    DACSetup(&gDACSetup);
}

float VDAC::aval(int i) {
    uint16_t v = dval(i);
    return 1.0f * v / 4095 * 2.5f;
}

void VDAC::aval(int i, float v) {
    if (v < 0.0f) v = 0.0f;
    if (v > 2.5f) v = 2.5f;
    uint16_t d = (uint16_t)(v / 2.5f * 4095);
    dval(i, d);
}

uint16_t VDAC::dval(int i) { return (VDAC_CHANNELS[i]->DACDAT >> 16) & 0xfff; }
void VDAC::dval(int i, uint16_t val) { VDAC_CHANNELS[i]->DACDAT = (uint32_t)val << 16; }
}   // namespace dac
}   // namespace mcu
