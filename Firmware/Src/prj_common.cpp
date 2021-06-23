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
 * @brief common helper functions for a_cfp2eo project.
 *
 */

#include "ClkLib.h"
#include "FeeLib.h"
#include "WdtLib.h"

#include <cstring>
#include "util_debug.h"
#include "util_rtos.h"
#include "prj_common.h"
#include "mcu_flash.h"
#include "mcu_gpio.h"

// extern "C" void Trial_Run(void)  __attribute__ ((section(".Trial_Run_load")));
extern "C" void Swap_and_Reset(void)  __attribute__ ((section(".Swap_and_Reset_load")));
extern "C" void Swap_and_Reset(void){
    
    if (pADI_FLASH->FEECON1 & (1 << 3)) { //swap judge
        pADI_FLASH->FEECON1 &= ~(1 << 3);
    } else {
        pADI_FLASH->FEECON1 |= 1 << 3;
    }
    pADI_FLASH->FEEKEY = 0;

    __NOP();
    __NOP();
    __NOP();
    
    // __ASM("b.w #0x18c");
    __ASM("b.w #0x1ec");
    while(1){

    }
}
extern "C" void Trial_Run(void) {
    uint32_t trialRunFlag = *(uint32_t *)(mcu::flash::FLASH::INACTIVE_IMAGE_TRIAL_ADDRESS);
    if (0x5a5a5a5a == trialRunFlag) {
        uint32_t flash0_key1 = *(uint32_t *)mcu::flash::FLASH::K1B0_ADDR;
        uint32_t flash0_key2 = *(uint32_t *)mcu::flash::FLASH::K2B0_ADDR;
        uint32_t flash1_key1 = *(uint32_t *)mcu::flash::FLASH::K1B1_ADDR;
        uint32_t flash1_key2 = *(uint32_t *)mcu::flash::FLASH::K2B1_ADDR;
        if ((flash1_key1 != 0xFFFFFFFF) && (flash1_key1 > flash0_key1) && (0xFFFFFFFF == flash1_key2)) {
            while(FeeSta() & BITM_FLASH_FEESTA_CMDBUSY);//wait busy
            FeePErs(mcu::flash::FLASH::INACTIVE_IMAGE_TRIAL_ADDRESS);
            while(FeeSta() & BITM_FLASH_FEESTA_CMDBUSY);//wait busy
            //Clears enabled caches
            pADI_CACHE->KEY = 0xF123F456;
            pADI_CACHE->SETUP &= ~BITM_CC_SETUP_CCEN;//disable icache
            pADI_CACHE->KEY = 0;

            pADI_FLASH->FEEKEY = 0xF123F456;

            Swap_and_Reset();
            // if (pADI_FLASH->FEECON1 & (1 << 3)) { //swap judge
            //     pADI_FLASH->FEECON1 &= ~(1 << 3);
            // } else {
            //     pADI_FLASH->FEECON1 |= 1 << 3;
            // }
            // pADI_FLASH->FEEKEY = 0;

            // __NOP();
            // __NOP();
            // __NOP();
            
            // __ASM("b.w #0x18c");
            // while(1){

            // }
        }
    }
}

// extern "C" void wait(){
//     __NOP();
// }
namespace a_cfp2 {
uint16_t reset_state;

void Reset_State(void) {
    reset_state = pADI_ALLON->RSTSTA;
    pADI_ALLON->RSTSTA = 0x000f;

    pADI_ALLON->RSTKEY = 0x2009;
    pADI_ALLON->RSTKEY = 0x0426;
    pADI_ALLON->RSTCFG = 0x0000;
}

bool hitless_flag = false;
hitless_t hitless_state __attribute__((section(".state_hitless")));

void image_copy(void) {

}

// void increase_log_page(void) {
//     uint32_t active_log = *(uint32_t *)a_cfp2::INACTIVE_IMAGE_LOG_ADDRESS;

//     FeePErs(a_cfp2::INACTIVE_IMAGE_LOG_ADDRESS);
//     while (FeeSta() & BITM_FLASH_FEESTA_CMDBUSY)
//         ;
//     if (0xffffffff == active_log) active_log = 0;
//     FeeWr(INACTIVE_IMAGE_LOG_ADDRESS, active_log+8*1024);   
// }

void commit_image(bool active, bool trial) {

}

void run_inactive_image(uint8_t mode) {
    commit_image(false, true);
    if ( mode == 0x01 /* Hitless */ ) {
        // a_cfp2::hitless_state.magic_word = a_cfp2::HITLESS_MAGIC_WORD;
        NVIC_SystemReset();
    } else if ( mode == 0x00 /* Hitful */ ) {
    #if defined(MCU_MAIN)
        mcu::gpio::Pin rstn{mcu::gpio::ID::INNER_RST1};
        rstn.state(mcu::gpio::State::LOW);
    #endif
    }
}

// namespace version {

// extern "C" uint32_t __vectors_end__;
// constexpr uint32_t IMAGE_MAGIC_WORD = 0x20171103;

// bool image_exists(uint32_t baseaddr) {
//     return *reinterpret_cast<uint32_t *>(
//                baseaddr + reinterpret_cast<uint32_t>(&__vectors_end__) -
//                0x00000000 - 4) == IMAGE_MAGIC_WORD;
// }

// uint32_t image_version(uint32_t baseaddr) {
//     return *reinterpret_cast<uint32_t *>(
//         baseaddr + reinterpret_cast<uint32_t>(&__vectors_end__) - 0x00000000 -
//         8);
// }

// }  // namespace version

}  // namespace a_cfp2

extern "C" uint32_t __state_load_start__, __state_start__, __state_end__;
extern "C" uint32_t __state_size__;
extern "C" void InitializeUserMemorySections(void) {
    if (a_cfp2::hitless_flag) {
    } else {
        extern uint32_t __state_hitless_start__, __state_hitless_end__, __state_hitless_size__;
        memset((void*)&__state_hitless_start__, 0, (size_t)&__state_hitless_size__);
        a_cfp2::hitless_state.magic_word = a_cfp2::HITLESS_MAGIC_WORD;
        a_cfp2::hitless_state.magic_version = a_cfp2::HITLESS_MAGIC_VERSION;
        memcpy(&__state_start__, &__state_load_start__,
               (size_t)&__state_size__);
    }

    extern uint32_t __buffer_start__,__buffer_end__,__buffer_size__;
    memset((void*)&__buffer_start__,0,(size_t)&__buffer_size__); 
}


extern "C" void device_init(void) {
    // wait();
    WdtGo(false);
    a_cfp2::Reset_State();
#if 0
    pADI_CACHE->KEY = 0xF123F456;
    // pADI_CACHE->SETUP &= ~BITM_CC_SETUP_CCEN;//disable icache
    pADI_CACHE->SETUP |= BITM_CC_SETUP_CCEN;//enable icache

#endif
    CLK_SETUP_t gClkSetup = {
        //--------- configuration ---------
        .pllEn = 1,
        .rootClkMux = ENUM_CLOCK_CLKCON0_CLKMUX_SPLL,
//        .rootClkMux = ENUM_CLOCK_CLKCON0_CLKMUX_HFOSC,
        .analogClkMux = ENUM_CLOCK_CLKCON0_ANACLKMUX_HFOSC,
        // #ifdef ADUCM410_S1_SW_PK
        //   .analogRootClkMux = ENUM_CLOCK_CLKCON0_ANAROOTCLKMUX_OSC16,
        // #endif
        //-----------------Clock Divider -------------
        .hclkDiv = ENUM_CLOCK_CLKCON1_CDHCLK_DIV1, //ENUM_CLOCK_CLKCON1_CDHCLK_DIV2,
        .pclk0Div = ENUM_CLOCK_CLKCON1_CDPCLK0_DIV2,
        .pclk1Div = ENUM_CLOCK_CLKCON1_CDPCLK1_DIV2,
        // #ifdef ADUCM410_S1_SW_PK
        //   .analogDiv = ENUM_CLOCK_CLKCON1_CDADCCLK_DIV1,
        // #endif

        .clockOff = 0x00000000,  // all clock on

        //---------Interrupt------------
        .pllIntEn = 0,  // 0 - disalbe interrrupt related to PLL

        //-------TEST CLOCK -------
        //.clkOutput = ENUM_CLOCK_CLKCON0_CLKOUT_SPLL_CLK,
        .clkOutput = ENUM_CLOCK_CLKCON0_CLKOUT_CORE,
    };
    ClkSetup(&gClkSetup);
//    ClkMuxCfg(ENUM_CLOCK_CLKCON0_CLKMUX_SPLL);

//    FeeMErs(1);
//    while (FeeSta() & BITM_FLASH_FEESTA_CMDBUSY)
//          ;
//    for(int i=0;i<100000;i++);
    int i = 0;
    while(i<100000){//wait for clk stable
        i++;
    }

    if ( a_cfp2::HITLESS_MAGIC_WORD == a_cfp2::hitless_state.magic_word &&
         a_cfp2::HITLESS_MAGIC_VERSION == a_cfp2::hitless_state.magic_version &&
         0 == (a_cfp2::reset_state & 0x3)) {
        a_cfp2::hitless_flag = true;        
    } else {
        a_cfp2::hitless_flag = false;
    }

#if 0
    pADI_CACHE->KEY = 0xF123F456;
    // pADI_CACHE->SETUP &= ~BITM_CC_SETUP_CCEN;//disable icache
    pADI_CACHE->SETUP |= BITM_CC_SETUP_CCEN;//enable icache
#endif
    Trial_Run();
    // wait();
    utils::rtos::kernel::init();
    mcu::gpio::GPIO_Initialize();

    __ASM("NOP");
}