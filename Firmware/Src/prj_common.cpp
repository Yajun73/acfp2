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
extern "C" void Swap_and_Reset(uint8_t)  __attribute__ ((section(".Swap_and_Reset_load")));
extern "C" void Swap_and_Reset(uint8_t cmd){
    if(1==cmd){
        pADI_FLASH->FEECON1 &= ~BITM_FLASH_FEECON1_SWAPPROGRAMCODE; //swap to A
    }else {
        pADI_FLASH->FEECON1 |= BITM_FLASH_FEECON1_SWAPPROGRAMCODE; //swap to B
    }
    // if (pADI_FLASH->FEECON1 & BITM_FLASH_FEECON1_SWAPPROGRAMCODE) { //swap judge
    //     pADI_FLASH->FEECON1 &= ~BITM_FLASH_FEECON1_SWAPPROGRAMCODE;
    // } else {
    //     pADI_FLASH->FEECON1 |= BITM_FLASH_FEECON1_SWAPPROGRAMCODE;
    // }
    pADI_FLASH->FEEKEY = 0;

    __NOP();
    __NOP();
    __NOP();
    
    // __ASM("b.w #0x16c");
    __ASM("b.w #0x1ec");
    while(1){

    }
}
extern "C" void Trial_Run(void) {

    if(a_cfp2::trial_run_swap_flag){
        uint8_t cmd = a_cfp2::trial_run_swap_flag;
        a_cfp2::trial_run_swap_flag = 0;
        if(mcu::flash::FLASH::STA_VALID_VALUE == *((uint32_t *)(mcu::flash::FLASH::INACTIVE_IMAGE_VALID_ADDRESS))){
            //Clears enabled caches
            pADI_CACHE->KEY = 0xF123F456;
            pADI_CACHE->SETUP &= ~BITM_CC_SETUP_CCEN;//disable icache
            pADI_CACHE->KEY = 0;

            pADI_FLASH->FEEKEY = 0xF123F456;

            Swap_and_Reset(cmd);
        }
    }
}

// extern "C" void wait(){
//     __NOP();
// }
namespace a_cfp2 {
    
#if defined(MCU_MAIN)
static const osMutexAttr_t GLOBAL_I2C_ATTR = {
   "I2C",                                 // human readable mutex name
   osMutexRecursive | osMutexPrioInherit,  // attr_bits
   NULL,                                   // memory for control block
   0U                                      // size for control block
};

utils::rtos::mutex main_i2c0_mutex{&GLOBAL_I2C_ATTR};
utils::rtos::mutex main_i2c2_mutex{&GLOBAL_I2C_ATTR};

static const osMutexAttr_t GLOBAL_SPI_ATTR = {
   "SPI",                                 // human readable mutex name
   osMutexRecursive | osMutexPrioInherit,  // attr_bits
   NULL,                                   // memory for control block
   0U                                      // size for control block
};
utils::rtos::mutex main_spi0_mutex{&GLOBAL_SPI_ATTR};
utils::rtos::mutex main_spi2_mutex{&GLOBAL_SPI_ATTR};

static const osMutexAttr_t GLOBAL_EFLASH_ATTR = {
   "EFLASH",                                 // human readable mutex name
   osMutexRecursive | osMutexPrioInherit,  // attr_bits
   NULL,                                   // memory for control block
   0U                                      // size for control block
};
utils::rtos::mutex eflash_mutex{&GLOBAL_EFLASH_ATTR};
static const osMutexAttr_t GLOBAL_EFELOG_ATTR = {
   "EFELOG",                                 // human readable mutex name
   osMutexRecursive | osMutexPrioInherit,  // attr_bits
   NULL,                                   // memory for control block
   0U                                      // size for control block
};
utils::rtos::mutex efelog_mutex{&GLOBAL_EFELOG_ATTR};
static const osMutexAttr_t GLOBAL_ELOG_ATTR = {
   "ELOG",                                 // human readable mutex name
   osMutexRecursive | osMutexPrioInherit,  // attr_bits
   NULL,                                   // memory for control block
   0U                                      // size for control block
};
utils::rtos::mutex elog_mutex{&GLOBAL_ELOG_ATTR};
#elif defined(MCU_ABC)// MCU_ABC
static const osMutexAttr_t GLOBAL_I2C_ATTR = {
   "I2C",                                 // human readable mutex name
   osMutexRecursive | osMutexPrioInherit,  // attr_bits
   NULL,                                   // memory for control block
   0U                                      // size for control block
};

utils::rtos::mutex abc_i2c0_mutex{&GLOBAL_I2C_ATTR};
utils::rtos::mutex abc_i2c2_mutex{&GLOBAL_I2C_ATTR};

// static const osMutexAttr_t GLOBAL_SPI_ATTR = {
//    "SPI",                                 // human readable mutex name
//    osMutexRecursive | osMutexPrioInherit,  // attr_bits
//    NULL,                                   // memory for control block
//    0U                                      // size for control block
// };
// utils::rtos::mutex abc_spi0_mutex{&GLOBAL_SPI_ATTR};
// utils::rtos::mutex abc_spi2_mutex{&GLOBAL_SPI_ATTR};
#endif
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

bool trial_run_state_flag __attribute__((section(".state_trialrun"))) = false;
// bool trial_run_swap_flag __attribute__((section(".state_trialrun"))) = false;
uint8_t trial_run_swap_flag __attribute__((section(".state_trialrun"))) = NO_SWAP;    //0:no swap ,1:to A, 2: to B
}  // namespace a_cfp2

extern "C" uint32_t __state_load_start__, __state_start__, __state_end__;
extern "C" uint32_t __state_size__;
extern "C" void InitializeUserMemorySections(void) {
    if (!a_cfp2::hitless_flag) {
        extern uint32_t __state_hitless_start__, __state_hitless_end__, __state_hitless_size__;
        memset((void*)&__state_hitless_start__, 0, (size_t)&__state_hitless_size__);
        a_cfp2::hitless_state.magic_word = a_cfp2::HITLESS_MAGIC_WORD;
        a_cfp2::hitless_state.magic_version = a_cfp2::HITLESS_MAGIC_VERSION;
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
    __NOP();

    InitializeUserMemorySections();

    __NOP();
    utils::rtos::kernel::init();
    mcu::gpio::GPIO_Initialize();

    __ASM("NOP");
}