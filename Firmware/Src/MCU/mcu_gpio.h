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

#include <DioLib.h>
#include <stdint.h>
#include "IntLib.h"

namespace mcu {
namespace gpio {

enum class State : int8_t { LOW, HIGH };

enum class InOut : int8_t { IN, OUT };

enum class Type : int8_t { PUSH_PULL, OPEN_DRAIN };

enum class PushPull : int8_t { PULL_NONE, PULL };

struct gpio_cfg_t {
    ADI_GPIO_TypeDef *p_port;
    int i_pin;
    InOut io;
    Type type;
    PushPull pull;
    State init;
    int8_t hwDependence = 0; // for all PCBA version
};

#if defined(MCU_MAIN)

enum class ID : int8_t {  // PORT0 PORT1 need to select power rail
    DSP_CS,             // P0.3
    RX_SSF_0_1,         // p1.2 1v8
    RX_SSF_2_3,         // p1.3 1v8
    CLK_SEC,            // P1.4 1v8
    DSP_GPIO0,          // P1.5 1v8    
    DSP_GPIO1,          // P1.6 1v8
    LINE_LOS,           // P1.7
    MCU_INT_MAIN,	    // P2.0
    MCU_INT2_MAIN,      // P2.2       
    PRG_CNTL2,          // P2.7    
    MCU1_SPI2_CS2,      // P3.3
    LOW_PWR_MAIN,       // P3.4
    RX_LOS,             // P3.7
    MCU1_SPI2_CS1,      // P4.0
    GLB_ALRM_N,         // P4.1
    BER_THD_ALRM,       // P4.2
    INNER_RST1,         // P4.3
    MCU1_SPI2_CS3,      // P4.4
    EN_PS,              // P4.5
    TX_DIS,             // P4.7
    EN_3V3_TEC,         // P5.0
    EN_3V3_DRV,         // P5.1
    EN_3V3_ICR,         // P5.2
    ITLA_OIF_RST_N,     // P5.3
    PRG_CNTL1,          // P5.4
    PRG_CNTL3,          // P5.5
    INNER_RST2,         // P5.6
    ID_MAX
};

#elif defined(MCU_ABC)

enum class ID : int8_t {
    MCU2_SPI0_CS,       // P0.3
    DSP_RST_N,          // P1.0
    ITLA_DIS,           // P1.1    
    ITLA_OIF_MODSEL,    // P1.2          
    AD5272_RST_N,	    // P1.3
    ITLA_OIF_SRQ_N,     // P1.4
    EN_TEC,             // P1.5
    EN_SOA_PW,          // P1.6
    TRACE_BER_SEL,      // P1.7
    LOW_PWR_SLAVE,      // P2.0 
    MCU_INT2_SLAVE,     // P2.2
    AD5274_RST_N,       // P2.5
    MCU2_SPI2_CS,       // P2.7
    MCU_INT_SLAVE,      // P3.0
    EN_DSP_VDD18,       // P3.1
    EN_N4V,             // P3.2
    UMOD_SPI_RST,       // P3.3 
    EN_DSP_VDDA,        // P3.4
    EN_5V_RX,           // P3.5
    EN_5V_TX,           // P3.6
    EN_15V,             // P3.7
    EN_DSP_VDDA12,      // P4.3
    ICR_SD_N,           // P4.5
    MC_AGC_SEL,         // P4.7
    EN_DSP_VDDM,        // P5.4
    EN_DSP_VDD,         // P5.5
    EN_4V_DRV,          // P5.6 
    ID_MAX
};
#else
#warning "only support MCU_MAIN and MCU_ABC"
#endif

class Pin {
   public:
    Pin(ID);
    Pin() = delete;
    ~Pin() = default;

    void state(State s); 
    State state(void);

//     void state(State s) {
//         if (State::HIGH == s) {
//             DioSetPin(_p_port, _i_pin);
//         } else {
//             DioClrPin(_p_port, _i_pin);
//         }
//     }


//     State state(void) {
//         if (InOut::OUT == _direction) {
//             if (_p_port->OUT & (_i_pin))
//                 return State::HIGH;
//             else
//                 return State::LOW;
//         } else {
//         //} else if (InOut::IN == _direction) {
//             if (DioRd(_p_port) & (_i_pin))
//                 return State::HIGH;
//             else
//                 return State::LOW;
//         }
//     }

   private:
    ADI_GPIO_TypeDef *_p_port;
    int _i_pin;
    InOut _direction;
};

void GPIO_Initialize(void);
void EXT_INT_Initialize();

bool imc_is_busy();
#if defined(MCU_ABC)
void set_imc_idle();
void set_imc_busy();
void ABC_Process_Lowpwr(void);

#endif
}  // namespace gpio
}  // namespace mcu

extern "C" bool has_lof_alarm;