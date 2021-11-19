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

#include "mcu_gpio.h"
#include <cassert>
#include "PlaLib.h"
#include "prj_common.h"
#include "IntLib.h"

#include "app_msa.h"
#include "app_odcc.h"
#include "app_ddm.h"
#include "app_vio.h"
#include "app_dip.h"
#include "app_pm.h"
#include "util_fsm.h"
#include "util_abc.h"
#include "ec_dsp.h"
#include "ec_dsp_canopus.h"
#include "ec_dsp_deneb.h"
#include "bd_ad5668.h"
#include "mcu_gpio.h"
#include "mcu_dac.h"
#include "mcu_i2c.h"

namespace mcu {
namespace gpio {

#if defined(MCU_MAIN)

static gpio_cfg_t gpio_cfgs[] = {
    {pADI_GPIO0, PIN3, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},      // DSP_CS,          // P0.3 1v8
    {pADI_GPIO1, PIN2, InOut::IN, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},        // RX_SSF_0_1,      // P1.2 1v8
    {pADI_GPIO1, PIN3, InOut::IN, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},        // RX_SFF_2_3,      // P1.3 1v8
    {pADI_GPIO1, PIN4, InOut::OUT, Type::PUSH_PULL, PushPull::PULL, State::LOW},            // CLK_SEC,         // P1.4 1v8
    {pADI_GPIO1, PIN5, InOut::IN, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},       // DSP_GPIO0,       // P1.5 1v8
    {pADI_GPIO1, PIN6, InOut::IN, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},       // DSP_GPIO1,       // P1.6 1v8
    {pADI_GPIO1, PIN7, InOut::IN, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},        // LINE_LOS,        // P1.7 1v8
    
    {pADI_GPIO2, PIN0, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},      // MCU_INT_MAIN,    // P2.0     connected to MCU_INT_SLAVE
    {pADI_GPIO2, PIN2, InOut::IN, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},        // MCU_INT2_MAIN,   // P2.2     imc_busy  high:busy  low: idle
    {pADI_GPIO2, PIN7, InOut::IN, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},       // PRG_CNTL2,       // P2.7

    {pADI_GPIO3, PIN3, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},      // MCU1_SPI2_CS2,   // P3.3
    {pADI_GPIO3, PIN4, InOut::IN, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},       // LOW_PWR_MAIN,    // P3.4    0:Lowpwr 1:pwr on
    {pADI_GPIO3, PIN7, InOut::OUT, Type::PUSH_PULL, PushPull::PULL, State::LOW},            // RX_LOS,          // P3.7    1:has_Loss, 0: no_loss

    {pADI_GPIO4, PIN0, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},      // MCU1_SPI2_CS1,   // P4.0
    {pADI_GPIO4, PIN1, InOut::OUT, Type::PUSH_PULL, PushPull::PULL, State::HIGH},           // GLB_ALRM_N,      // P4.1    0:has alarm, 1: no alarm
    {pADI_GPIO4, PIN2, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},       // BER_THD_ALRM,    // P4.2    1:has alarm, 0: no alarm
    {pADI_GPIO4, PIN3, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},      // INNER_RST1,      // P4.3    1 = not reset,  0 = reset
    {pADI_GPIO4, PIN4, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},      // MCU1_SPI2_CS3,   // P4.4
    {pADI_GPIO4, PIN5, InOut::OUT, Type::PUSH_PULL, PushPull::PULL, State::LOW},            // EN_PS,           // P4.5    1 = enable, 0 = disable
    {pADI_GPIO4, PIN7, InOut::IN, Type::PUSH_PULL, PushPull::PULL, State::HIGH},            // TX_DIS,          // P4.7    1 =  trans disabled, 0 = transmitter enabled
    
    {pADI_GPIO5, PIN0, InOut::OUT, Type::PUSH_PULL, PushPull::PULL, State::LOW},            // EN_3V3_TEC,      // P5.0    1 = enable, 0 = disable
    {pADI_GPIO5, PIN1, InOut::OUT, Type::PUSH_PULL, PushPull::PULL, State::LOW},            // EN_3V3_DRV,      // P5.1    1 = enable, 0 = disable
    {pADI_GPIO5, PIN2, InOut::OUT, Type::PUSH_PULL, PushPull::PULL, State::LOW},            // EN_3V3_ICR,      // P5.2    1 = enable, 0 = disable
    {pADI_GPIO5, PIN3, InOut::OUT, Type::PUSH_PULL, PushPull::PULL, State::HIGH},            // ITLA_OIF_RST_N,  // P5.3    1 = not reset,  0 = reset
    {pADI_GPIO5, PIN4, InOut::IN, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},       // PRG_CNTL1,       // P5.4
    {pADI_GPIO5, PIN5, InOut::IN, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},       // PRG_CNTL3,       // P5.5
    {pADI_GPIO5, PIN6, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},      // INNER_RST2,      // P5.6

};

#elif defined(MCU_ABC)

static gpio_cfg_t gpio_cfgs[] = {
    {pADI_GPIO0, PIN3, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},      // MCU2_SPI0_CS,    // P0.3

    {pADI_GPIO1, PIN0, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},       // DSP_RST_N,       // P1.0    1= not reset, 0 = reset. 
    {pADI_GPIO1, PIN1, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},      // ITLA_DIS,        // P1.1    1= enable, 0 = disable
    {pADI_GPIO1, PIN2, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},       // ITLA_OIF_MODSEL, // P1.2    Low to High transition – Reset
    {pADI_GPIO1, PIN3, InOut::OUT, Type::PUSH_PULL, PushPull::PULL, State::HIGH},           // AD5272_RST_N,    // P1.3    1 = not reset, 0 = reset
    {pADI_GPIO1, PIN4, InOut::IN, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},       // ITLA_OIF_SRQ_N   // P1.4    1= No service requested, 0 = request
    {pADI_GPIO1, PIN5, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},       // EN_TEC           // P1.5    1=en,0=dis
    
    {pADI_GPIO2, PIN0, InOut::IN, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},       // LOW_PWR_SLAVE,   // P2.0    0:Lowpwr 1:pwr on
    {pADI_GPIO2, PIN2, InOut::OUT, Type::PUSH_PULL, PushPull::PULL, State::LOW},            // MCU_INT2_SLAVE,  // P2.2    imc_busy  high:busy  low: idle
    {pADI_GPIO2, PIN5, InOut::OUT, Type::PUSH_PULL, PushPull::PULL, State::HIGH},           // AD5274_RST_N,    // P2.5    1 = not reset,  0 = reset
    {pADI_GPIO2, PIN7, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},      // MCU2_SPI2_CS,    // P2.7

    {pADI_GPIO3, PIN0, InOut::IN, Type::PUSH_PULL, PushPull::PULL, State::HIGH},            // MCU_INT_SLAVE,   // P3.0    EXINT
    {pADI_GPIO3, PIN1, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},       // EN_DSP_VDD18,    // P3.1    1 = enable, 0 = disable
    {pADI_GPIO3, PIN2, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},       // EN_N4V,          // P3.2    1 = enable, 0 = disable
    {pADI_GPIO3, PIN3, InOut::OUT, Type::PUSH_PULL, PushPull::PULL, State::HIGH},           // UMOD_SPI_RST,    // P3.3    1 = not reset,  0 = reset
    {pADI_GPIO3, PIN4, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},       // EN_DSP_VDDA,     // P3.4    1 = enable, 0 = disable
    {pADI_GPIO3, PIN5, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},       // EN_5V_RX,        // P3.5    1 = enable, 0 = disable
    {pADI_GPIO3, PIN6, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},       // EN_5V_TX,        // P3.6    1 = enable, 0 = disable
    {pADI_GPIO3, PIN7, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},       // EN_15V,          // P3.7    1 = enable, 0 = disable
    
    {pADI_GPIO4, PIN3, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::HIGH},       // EN_DSP_VDDA12,   // P4.3    1 = enable, 0 = disable, init high to avoid main-mcu self-reset while wrong download
    {pADI_GPIO4, PIN5, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},      // ICR_SD_N,        // P4.5    1= not shut down, 0 = shut down. 
    {pADI_GPIO4, PIN7, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},       // MC_AGC_SEL,      // P4.7    0 = MGC;1/NC =  AGC, not used
    
    {pADI_GPIO5, PIN4, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},       // EN_DSP_VDDM,     // P5.4    1 = enable, 0 = disable
    {pADI_GPIO5, PIN5, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},       // EN_DSP_VDD,      // P5.5    1 = enable, 0 = disable
    {pADI_GPIO5, PIN6, InOut::OUT, Type::PUSH_PULL, PushPull::PULL_NONE, State::LOW},       // EN_4V_DRV,       // P5.6    1 = enable, 0 = disable

};

#endif

Pin::Pin(ID id) {
    _p_port = gpio_cfgs[static_cast<int>(id)].p_port;
    _i_pin = gpio_cfgs[static_cast<int>(id)].i_pin;
    _direction = gpio_cfgs[static_cast<int>(id)].io;
}


void Pin::state(State s) {
    if (State::HIGH == s) {
        DioSetPin(_p_port, _i_pin);
    } else {
        DioClrPin(_p_port, _i_pin);
    }
}


State Pin::state(void) {
    if (InOut::OUT == _direction) {
        if (_p_port->OUT & (_i_pin)){
            return State::HIGH;
        }       
        else {
            return State::LOW;
        }
            
    } else {
    //} else if (InOut::IN == _direction) {
        if (DioRd(_p_port) & (_i_pin))
            return State::HIGH;
        else
            return State::LOW;
    }
}

void GPIO_Initialize() {
    if (a_cfp2::hitless_flag) return;
    assert(sizeof(gpio_cfgs) / sizeof(gpio_cfg_t) == static_cast<int>(ID::ID_MAX));
    // PORT 0, 1 selsect power rail
#if defined(MCU_MAIN)
    DioPwrCfgPin(pADI_GPIO0, PIN0 | PIN1 | PIN2 | PIN3, GPIO_PWR_1VX);//1.8v,DSP-SPI
    DioPwrCfgPin(pADI_GPIO1, PIN2 | PIN3 | PIN4 | PIN5 | PIN6, GPIO_PWR_1VX); //1.8v DSP-IO, PIN7:LINE_LOS TOBE Decided
#elif defined(MCU_ABC)
    DioPwrCfgPin(pADI_GPIO1, PIN0, GPIO_PWR_1VX);  //1.8v DSP-IO
#endif
    for (int i = 0; i < static_cast<int>(ID::ID_MAX); i++) {

        DioCfgPin(gpio_cfgs[i].p_port, gpio_cfgs[i].i_pin, 0); // GPIO mode Refer to Table 204. GPIO Multiplex Table
        if (gpio_cfgs[i].type == Type::OPEN_DRAIN)
            DioOpenDrainPin(gpio_cfgs[i].p_port, gpio_cfgs[i].i_pin, 1);
        
        if (gpio_cfgs[i].io == InOut::IN) { //InOut::IN
            if (gpio_cfgs[i].pull == PushPull::PULL)
                DioPulPin(gpio_cfgs[i].p_port, gpio_cfgs[i].i_pin, 1);
            DioIenPin(gpio_cfgs[i].p_port, gpio_cfgs[i].i_pin, 1);
        } else {    //InOut::OUT
            // if (gpio_cfgs[i].p_port == pADI_GPIO4 ||gpio_cfgs[i].p_port == pADI_GPIO5) {
            //     DioDsPin(gpio_cfgs[i].p_port,gpio_cfgs[i].i_pin,3); //DAC-GPIO set Drive Strength highest 
            // }
            if (gpio_cfgs[i].init == State::HIGH)
                DioSetPin(gpio_cfgs[i].p_port, gpio_cfgs[i].i_pin);
            else
                DioClrPin(gpio_cfgs[i].p_port, gpio_cfgs[i].i_pin);
            DioOenPin(gpio_cfgs[i].p_port, gpio_cfgs[i].i_pin, 1);
        }
    }
}

#if defined(MCU_MAIN)
void adjust_dsp_gpio_polarity() {
    mcu::gpio::Pin gpio0(mcu::gpio::ID::DSP_GPIO0);
    if (mcu::gpio::State::HIGH == gpio0.state()) {
        pADI_GPIO1->POL &= (~(1 << 5)); // Interrupt on falling edge		
    } else {
        pADI_GPIO1->POL |= (1 << 5); // Interrupt on raising edge      
    }
    mcu::gpio::Pin gpio1(mcu::gpio::ID::DSP_GPIO1);
    if (mcu::gpio::State::HIGH == gpio1.state()) {
        pADI_GPIO1->POL &= (~(1 << 6));
    } else {
        pADI_GPIO1->POL |= (1 << 6);
    }
}

void EXT_INT_Initialize() {
    // ExIntSetup(&gExIntSetup);
    // EXTINT1: LINE_LOS
    DioCfgPin(pADI_GPIO1,PIN7,P1_7_GPIO_IRQ1); //LINE_LOS,           // P1.7
    DioIenPin(pADI_GPIO1,PIN7,1);   //enable input 
    EiCfg(EXTINT1, INT_EN, INT_EDGES); //LINE_LOS,           // P1.7
    // NVIC_EnableIRQ(EINT1_IRQn);
    // NVIC_SetPriority(EINT1_IRQn, 5);   //move to  MDIO::Initialize()

    // EXTINT7: TX_DIS
    DioCfgPin(pADI_GPIO4,PIN7,P4_7_GPIO_IRQ7); //TX_DIS,             // P4.7
    DioIenPin(pADI_GPIO4,PIN7,1);   //enable input
    EiCfg(EXTINT7, INT_EN, INT_EDGES); 
    // NVIC_EnableIRQ(EINT7_IRQn);  //move to pins_initial()
    // NVIC_SetPriority(EINT7_IRQn, 5);    //move to  MDIO::Initialize()

    // EXTINT9: MOD_LOPWR
    DioCfgPin(pADI_GPIO3,PIN4,P3_4_GPIO_IRQ9);   //LOW_PWR_MAIN,       // P3.4
    DioIenPin(pADI_GPIO3,PIN4,1);   //enable input
    EiCfg(EXTINT9, INT_EN, INT_EDGES); 
    // NVIC_EnableIRQ(EINT9_IRQn);  //move to pins_initial()
    // NVIC_SetPriority(EINT9_IRQn, 5);    //move to  MDIO::Initialize()

    // PLA ,for LOF
#if HAS_QUICK_LOF
    DioCfgPin(pADI_GPIO1, PIN2, P1_2_PLA6_IN);  //element 6
    DioCfgPin(pADI_GPIO1, PIN3, P1_3_PLA7_IN);  //element 7
    PlaClkCfg(ENUM_PLA_PLA_CLK_BLOCK1_PCLK0, ENUM_PLA_PLA_CLK_BLOCK0_PCLK0);
    PlaConfig(  6,                                                                  // element 6 config: E6=P1_2_PLA6_IN
                (
                (ENUM_PLA_PLA_ELEM_N__MUX0_ELEM0 << BITP_PLA_PLA_ELEM_N__MUX0) |    // element 0(no used)           Mux for Even Element Feedback
                (ENUM_PLA_PLA_ELEM_N__MUX1_ELEM1 << BITP_PLA_PLA_ELEM_N__MUX1) |    // element 1(no used)           Mux for Odd Element Feedback 
                (ENUM_PLA_PLA_ELEM_N__MUX2_EVEN << BITP_PLA_PLA_ELEM_N__MUX2) |     // Even Feedback Mux. ---> A    Mux Between PLA_DINx Register or Even Feedback.
                (ENUM_PLA_PLA_ELEM_N__MUX3_GPIO << BITP_PLA_PLA_ELEM_N__MUX3) |     // GPIO. ---> B                 Mux Between GPIO Bus Input or Odd Feedback Input.
                (ENUM_PLA_PLA_ELEM_N__TBL_B << BITP_PLA_PLA_ELEM_N__TBL) |          //      B,                      Lookup Table Configuration
                ENUM_PLA_PLA_ELEM_N__MUX4_BYPASS                                    // Bypass Output.               Flip Flop Output 
                )                   
            );  
    PlaConfig(  7,                                                                  // element 7 config: E7=P1_3_PLA7_IN
                (
                (ENUM_PLA_PLA_ELEM_N__MUX0_ELEM0 << BITP_PLA_PLA_ELEM_N__MUX0) |    // element 0(no used)           Mux for Even Element Feedback
                (ENUM_PLA_PLA_ELEM_N__MUX1_ELEM1 << BITP_PLA_PLA_ELEM_N__MUX1) |    // element 1(no used)           Mux for Odd Element Feedback 
                (ENUM_PLA_PLA_ELEM_N__MUX2_EVEN << BITP_PLA_PLA_ELEM_N__MUX2) |     // Even Feedback Mux. ---> A    Mux Between PLA_DINx Register or Even Feedback.
                (ENUM_PLA_PLA_ELEM_N__MUX3_GPIO << BITP_PLA_PLA_ELEM_N__MUX3) |     // GPIO. ---> B                 Mux Between GPIO Bus Input or Odd Feedback Input.
                (ENUM_PLA_PLA_ELEM_N__TBL_B << BITP_PLA_PLA_ELEM_N__TBL) |          //      B,                      Lookup Table Configuration
                ENUM_PLA_PLA_ELEM_N__MUX4_BYPASS                                    // Bypass Output.               Flip Flop Output 
                )                   
            );  
    PlaConfig(  8,                                                                  // element 8 config: E8=E6 OR E7
                (
                (ENUM_PLA_PLA_ELEM_N__MUX0_ELEM6 << BITP_PLA_PLA_ELEM_N__MUX0) |    // element 6                    Mux for Even Element Feedback
                (ENUM_PLA_PLA_ELEM_N__MUX1_ELEM7 << BITP_PLA_PLA_ELEM_N__MUX1) |    // element 7                    Mux for Odd Element Feedback 
                (ENUM_PLA_PLA_ELEM_N__MUX2_EVEN << BITP_PLA_PLA_ELEM_N__MUX2) |     // Even Feedback Mux. ---> A    Mux Between PLA_DINx Register or Even Feedback.
                (ENUM_PLA_PLA_ELEM_N__MUX3_ODD << BITP_PLA_PLA_ELEM_N__MUX3) |      // Odd Feedback Mux. ---> B     Mux Between GPIO Bus Input or Odd Feedback Input.
                (ENUM_PLA_PLA_ELEM_N__TBL_FUN_OR << BITP_PLA_PLA_ELEM_N__TBL) |     // A OR B,                      Lookup Table Configuration
                ENUM_PLA_PLA_ELEM_N__MUX4_BYPASS                                    // Bypass Output.               Flip Flop Output 
                )                   
            );                                 
    PlaConfig(  9,                                                                  // element 9 config:  E9=NOT E8
                (
                (ENUM_PLA_PLA_ELEM_N__MUX0_ELEM8 << BITP_PLA_PLA_ELEM_N__MUX0) |    // element 8                    Mux for Even Element Feedback
                (ENUM_PLA_PLA_ELEM_N__MUX1_ELEM7 << BITP_PLA_PLA_ELEM_N__MUX1) |    // element 7(no used)           Mux for Odd Element Feedback 
                (ENUM_PLA_PLA_ELEM_N__MUX2_EVEN << BITP_PLA_PLA_ELEM_N__MUX2) |     // Even Feedback Mux. ---> A    Mux Between PLA_DINx Register or Even Feedback.
                (ENUM_PLA_PLA_ELEM_N__MUX3_ODD << BITP_PLA_PLA_ELEM_N__MUX3) |      // Odd Feedback Mux. ---> B     Mux Between GPIO Bus Input or Odd Feedback Input.
                (ENUM_PLA_PLA_ELEM_N__TBL_NOTA << BITP_PLA_PLA_ELEM_N__TBL) |       // NOT A,                       Lookup Table Configuration
                ENUM_PLA_PLA_ELEM_N__MUX4_BYPASS                                    // Bypass Output.               Flip Flop Output 
                )
            );                                 
    PlaIntCfg(0, 1, 8);  // Index:IRQ0(0),IRQ1(1); en:enable(1),disable(0); src:element8
    // NVIC_SetPriority(PLA0_IRQn, 3); //move to  MDIO::Initialize()
    // NVIC_EnableIRQ(PLA0_IRQn); // move to dsp_bring_up()
#endif

#if HAS_ODCC
    mcu::gpio::adjust_dsp_gpio_polarity();
    pADI_GPIO1->IENA = 0b11 << 5; // Enable External Interrupt A on P1.5(dsp_gpio0:line), P1.6(dsp_gpio1:host)
    NVIC_SetPriority(GPIO_INTA_IRQn, 0);
    NVIC_EnableIRQ(GPIO_INTA_IRQn);
#endif
}

#elif defined(MCU_ABC)

void EXT_INT_Initialize() {
    //PLA_E12_INT FOR MCU_INT,Triggered when MCU_INT_pin= low
    // EXTINT8: //MCU_INT_SLAVE,      // P3.0
    DioCfgPin(pADI_GPIO3,PIN0,P3_0_GPIO_IRQ8);  //MCU_INT_SLAVE,      // P3.0
    DioIenPin(pADI_GPIO3,PIN0,1);               //enable input 
    EiCfg(EXTINT8, INT_EN, INT_FALL);           //MCU_INT_SLAVE,      // P3.0
    NVIC_EnableIRQ(EINT8_IRQn);
    // NVIC_SetPriority(EINT8_IRQn, 1);    //move to main-abc

    //GPIO INT FOR MOD_LOWPWR
    mcu::gpio::Pin lowpwr_s(mcu::gpio::ID::LOW_PWR_SLAVE); //p2.0
    if (mcu::gpio::State::HIGH == lowpwr_s.state()) {
        pADI_GPIO2->POL &= (~(0b1 << 0)); // Interrupt on falling edge		
    } else {
        pADI_GPIO2->POL |= (0b1 << 0); // Interrupt on raising edge      
    }
    pADI_GPIO2->IENA = 0b1 << 0; // Enable External Interrupt A on P2.0(LOW_PWR_SLAVE)
    NVIC_SetPriority(GPIO_INTA_IRQn, 0);
    NVIC_EnableIRQ(GPIO_INTA_IRQn);
    // //PLA_E8_INT for MOD_LOWPWR, triggered when (MOD_LOWPWR_pin=high && PLA_DIN0.bit8 =HIGH)
    // DioCfgPin(pADI_GPIO2, PIN0, P2_0_PLA8_IN);

    // PlaClkCfg(ENUM_PLA_PLA_CLK_BLOCK1_PCLK0, ENUM_PLA_PLA_CLK_BLOCK1_PCLK0);
    // PlaConfig(  8,                                                                  // element 8 config
    //             ((ENUM_PLA_PLA_ELEM_N__MUX0_ELEM0 << BITP_PLA_PLA_ELEM_N__MUX0) |   // element 0(no used)           Mux for Even Element Feedback
    //             (ENUM_PLA_PLA_ELEM_N__MUX1_ELEM1 << BITP_PLA_PLA_ELEM_N__MUX1) |    // element 1(no used)           Mux for Odd Element Feedback 
    //             (ENUM_PLA_PLA_ELEM_N__MUX2_MMR << BITP_PLA_PLA_ELEM_N__MUX2) |      // PLA_DINx Input. ---> A       Mux Between PLA_DINx Register or Even Feedback.
    //             (ENUM_PLA_PLA_ELEM_N__MUX3_GPIO << BITP_PLA_PLA_ELEM_N__MUX3) |     // GPIO Input. ---> B           Mux Between GPIO Bus Input or Odd Feedback Input.
    //             (ENUM_PLA_PLA_ELEM_N__TBL_FUN_AND << BITP_PLA_PLA_ELEM_N__TBL) |    // A AND B,                     Lookup Table Configuration
    //             ENUM_PLA_PLA_ELEM_N__MUX4_BYPASS));                                 // Bypass Output.               Flip Flop Output 

    // PlaIntCfg(0, 1, 8);  // Index:IRQ(0-3); en:enable(1),disable(0); src:element8
    // // NVIC_SetPriority(PLA0_IRQn, 3); //PLA0-->IRQ0-1,PLA1-->IRQ2-3 //move to main-abc
    // NVIC_EnableIRQ(PLA0_IRQn);
    // pADI_PLA->PLA_DIN0 |= (1<<8);    //enable E8_INT by PLA_DINx Input High

#if HAS_IMC_PIN
    set_imc_idle();
#endif  
}

void ABC_Process_Lowpwr(void){
    mcu::gpio::Pin itla_dis(mcu::gpio::ID::ITLA_DIS);
    mcu::gpio::Pin en_n4v(mcu::gpio::ID::EN_N4V);
    mcu::gpio::Pin en_5v_rx(mcu::gpio::ID::EN_5V_RX);
    mcu::gpio::Pin en_5v_tx(mcu::gpio::ID::EN_5V_TX);
    mcu::gpio::Pin en_15v(mcu::gpio::ID::EN_15V);
    mcu::gpio::Pin en_4v_drv(mcu::gpio::ID::EN_4V_DRV);
    mcu::gpio::Pin en_dsp_vdda(mcu::gpio::ID::EN_DSP_VDDA);
    mcu::gpio::Pin en_dsp_vdd18(mcu::gpio::ID::EN_DSP_VDD18);
    mcu::gpio::Pin en_dsp_vdda12(mcu::gpio::ID::EN_DSP_VDDA12);
    mcu::gpio::Pin en_dsp_vddm(mcu::gpio::ID::EN_DSP_VDDM);
    mcu::gpio::Pin en_dsp_vdd(mcu::gpio::ID::EN_DSP_VDD);
    
    itla_dis.state(mcu::gpio::State::LOW);
    en_n4v.state(mcu::gpio::State::LOW);
    en_5v_rx.state(mcu::gpio::State::LOW);
    en_5v_tx.state(mcu::gpio::State::LOW);
    en_15v.state(mcu::gpio::State::LOW);
    en_4v_drv.state(mcu::gpio::State::LOW);
    en_dsp_vdda.state(mcu::gpio::State::LOW);
    en_dsp_vdd18.state(mcu::gpio::State::LOW);
    en_dsp_vdda12.state(mcu::gpio::State::LOW);    
    en_dsp_vddm.state(mcu::gpio::State::LOW);
    en_dsp_vdd.state(mcu::gpio::State::LOW);
    
    //turn off vb_dac
    app::vio::AOUT mod_vbx(app::vio::AOUT::ID::MOD_VBX_DAC);
    app::vio::AOUT mod_vby(app::vio::AOUT::ID::MOD_VBY_DAC);
    mod_vbx.dval(0);
    mod_vby.dval(0);
    //turn-off abc_control.service
    for (int i = 0; i < 6; i++) {
        abc_mzms[i].active(false);
    }
    //clear ad5668 all output
    for(uint8_t i =0;i<8; i++){
        ad5668.dval(i,0);   
    }
}
#endif

#if HAS_IMC_PIN
#if defined(MCU_MAIN)
bool imc_is_busy() {
    mcu::gpio::Pin mcu_int2_main(mcu::gpio::ID::MCU_INT2_MAIN);
    return mcu_int2_main.state() == mcu::gpio::State::HIGH;
}

#elif defined(MCU_ABC)
bool imc_is_busy() {
    mcu::gpio::Pin mcu_int2_abc(mcu::gpio::ID::MCU_INT2_SLAVE);
    return mcu_int2_abc.state() == mcu::gpio::State::HIGH;
}

void set_imc_busy() {
    mcu::gpio::Pin mcu_int2_abc(mcu::gpio::ID::MCU_INT2_SLAVE);
    mcu_int2_abc.state(mcu::gpio::State::HIGH);
}

void set_imc_idle() {
    mcu::gpio::Pin mcu_int2_abc(mcu::gpio::ID::MCU_INT2_SLAVE);
    mcu_int2_abc.state(mcu::gpio::State::LOW);
}
#endif

#endif //end of HAS_IMC_PIN

}  // namespace gpio
}  // namespace mcu


extern "C" {
#if defined(MCU_MAIN)
// LINE_LOS ,Hardware
void Ext_Int1_Handler(void) { 
    EiClr(EXTINT1);
	// mcu::gpio::Pin linelos_n(mcu::gpio::ID::LINE_LOS);
    // mcu::gpio::Pin rx_los_pin(mcu::gpio::ID::RX_LOS);
    // if (mcu::gpio::State::HIGH == linelos_n.state()) {
    //     rx_los_pin.state(mcu::gpio::State::HIGH);
    // } 
	// else {
    //     rx_los_pin.state(mcu::gpio::State::LOW);       
    // }
}
 //TX DIS
void Ext_Int7_Handler(void) {
    EiClr(EXTINT7);
    mcu::gpio::Pin tx_dis(mcu::gpio::ID::TX_DIS);
    if (mcu::gpio::State::HIGH == tx_dis.state()) {
        sys_msa.internal_bits_write(0xb010, 1 << 5, 1 << 5);        //txDisPinState_RO
        task_fsm.post_event(utils::cfpmsa::fsm::FSM::TX_DISs_Asserted);
    } else {
        sys_msa.internal_bits_write(0xb010, 1 << 5, 0 << 5);        //txDisPinState_RO
        task_fsm.post_event(utils::cfpmsa::fsm::FSM::TX_DISs_Deasserted);
    }
}
// LOW PWR
void Ext_Int9_Handler(void) { 
    EiClr(EXTINT9);
    mcu::gpio::Pin low_pwr_m(mcu::gpio::ID::LOW_PWR_MAIN);
    if (mcu::gpio::State::HIGH == low_pwr_m.state()) {
        sys_msa.internal_bits_write(0xb010, 1 << 4, 1 << 4);        //lpwrPinState_RO
        uint16_t i;
        for (i = 0; i < 2000; i++); //delay
        // dsp_canopus.reset_state();
        if (task_fsm.is_HighPowerDown()||task_fsm.is_HighPowerUp()||task_fsm.is_TxOff()) {
            pin_dip.lowpwr_int_ToHiPwrDown(); //goto highPowerDown
        } else if (task_fsm.is_TxTurnOff()||task_fsm.is_TxTurnOn()||task_fsm.is_Ready()) {     
            pin_dip.lowpwr_int_ToTxTurnOff();   //goto tx-turn-off
        }       
        // task_fsm.post_event(utils::cfpmsa::fsm::FSM::MOD_LOPWRs_Asserted);
    } else {
        sys_msa.internal_bits_write(0xb010, 1 << 4, 0 << 4);        //lpwrPinState_RO
        task_fsm.post_event(utils::cfpmsa::fsm::FSM::MOD_LOPWRs_Deasserted);
    }
}
// LOF
bool has_lof_alarm = false;
void PLA0_Int_Handler(void) {
    // bool has_alarm;
    if ((pADI_PLA->PLA_IRQ0 | BITM_PLA_PLA_IRQ0_IRQ0_SRC)== 8) { //Trigger by E8
        has_lof_alarm = true;
        PlaIntCfg(0, 1, 9);  // PLA0_IRQn monitor E9
    } else {    //Trigger by E9
        has_lof_alarm = false;
        PlaIntCfg(0, 1, 8);  // PLA0_IRQn monitor E8
    }

    // app::vio::DIO pin(app::vio::DIO::ID::RX_LOS);
    // quick update the PRG_ALRM1 pin state
    if (app::msa::MSA::internal_read_sub(0xB00A, app::msa::MSA::REG_TYPE::MODULE_VR1) == app::msa::MSA::PRGALRM_RX_LOF) {
        // app::vio::DIO pin(app::vio::DIO::ID::PRG_ALRM1);
        // pin.state(has_lof_alarm ? app::vio::DIO::State::HIGH : app::vio::DIO::State::LOW); // _mutex.acquire in IRQ is forbidden
        pin_dip.notify_set_alm_pin(has_lof_alarm); 
    }
}

void GPIO_INTA_Int_Handler(void) {
    uint8_t uiIntSta = 0;
    uiIntSta = pADI_GPIO1->INT;    
    if (uiIntSta & (0b11 << 5)) {// interrupt expected on P1.5 or P1.6   
        pADI_GPIO1->INT |= (0b11 << 5); // Clear the interrupts       
        // if(!ec::dsp::dsp_is_ready() || !task_fsm.is_Ready()) {
        //     return;
        // }
        mcu::gpio::Pin dsp_gpio0_line(mcu::gpio::ID::DSP_GPIO0);
        mcu::gpio::Pin dsp_gpio1_host(mcu::gpio::ID::DSP_GPIO1);
        mcu::gpio::Pin ber_alarm(mcu::gpio::ID::BER_THD_ALRM);
        if (sys_odcc.ber_alarm_source_is_host()) {
            ber_alarm.state(dsp_gpio1_host.state());
        } else if (sys_odcc.ber_alarm_source_is_line()) {
            ber_alarm.state(dsp_gpio0_line.state());
        }
        mcu::gpio::adjust_dsp_gpio_polarity();
    }
}

#elif defined(MCU_ABC)
//MCU_INT1
void Ext_Int8_Handler(void) {
    // i2cs0.reset();
    // sys_ddbg.initialize();
    // sys_ddbg.restart();
}
// MOD_LOWPWR
void GPIO_INTA_Int_Handler(void) {
    uint8_t uiIntSta = 0;
    uiIntSta = pADI_GPIO2->INT;    
    if (uiIntSta & (0b1 << 0)) {// interrupt expected on P2.0
        pADI_GPIO2->INT |= (0b1 << 0); // Clear the interrupts  
        mcu::gpio::Pin lowpwr_s(mcu::gpio::ID::LOW_PWR_SLAVE); //p2.0    
        if (mcu::gpio::State::HIGH == lowpwr_s.state()) { //MOD_LOPWRs_Asserted
            mcu::gpio::Pin itla_dis(mcu::gpio::ID::ITLA_DIS);
            itla_dis.state(mcu::gpio::State::LOW);
            pADI_GPIO2->POL &= (~(0b1 << 0)); // Interrupt on falling edge		
        } else {    //MOD_LOPWRs_Deasserted
            pADI_GPIO2->POL |= (0b1 << 0); // Interrupt on raising edge      
        }
        
    }
}
//PLA_E8_INT for MOD_LOWPWR, triggered when (MOD_LOWPWR_pin=high && PLA_DIN0.bit8 =HIGH)
// void PLA0_Int_Handler(void) {  
//     pADI_PLA->PLA_DIN0 &= ~(1<<8);      //disable E8_INT by PLA_DINx Input Low
//     // pADI_PLA->PLA_DIN0 |= (1<<8);    //enable E8_INT by PLA_DINx Input High
//     //TODO
// }
#endif
}  //end of extern C

