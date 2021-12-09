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

#pragma once

#include <stdint.h>

#include <DacLib.h>
#include <DioLib.h>

namespace mcu {
namespace dac {

enum class ID : uint8_t {

#if defined(MCU_MAIN)

    TX_VOA_DAC,     //DAC0  TX VOA control, Vtx_voa = Vdac * 3
    DRV_4V_DAC,     //DAC1  4V_DRV Control, 4V_DRV = 5.03 -Vdac
    TEC_DAC,        //DAC4  TEC control, VTEC= -5* (Vdac - 1.25)


#elif defined(MCU_ABC)
    RX_LOS_TH_DAC,  //DAC1  //RX_LOS_TH control, V = Vdac
    MOD_VBX_DAC,    //DAC3/P4.0 //modulator bias voltage, V = 6.17* Vdac
    MOD_VBY_DAC,    //DAC4      //modulator bias voltage, V = 6.17* Vdac
    PH_XI_AC_DAC,   //DAC5/P4.4 //modulator dither AC signal, V =  Vdac/3
    PH_XQ_AC_DAC,   //DAC6/P4.1 //modulator dither AC signal, V =  Vdac/3
    PH_YI_AC_DAC,   //DAC7/P4.2 //modulator dither AC signal, V =  Vdac/3
    PH_YQ_AC_DAC,   //DAC8/P5.0 //modulator dither AC signal, V =  Vdac/3
    PH_XP_AC_DAC,   //DAC9/P5.1 //modulator dither AC signal, V =  Vdac/3
    PH_YP_AC_DAC,   //DAC10/P5.2    //modulator dither AC signal, V =  Vdac/3
    SOA_PW_DAC,     //DAC11/P5.3,    used to control the output voltage of SOA_PW.  Vout = 3.3V - 2.249*VDAC
#else
#warning "only support MCU_MAIN and MCU_ABC"
#endif
    ID_MAX
};

class VDAC {
   public:
    VDAC();
    ~VDAC() = default;

    float aval(int);
    void aval(int, float);
    uint16_t dval(int);
    void dval(int, uint16_t);
};

}  // namespace dac
}  // namespace mcu

extern mcu::dac::VDAC mcu_vdac;
