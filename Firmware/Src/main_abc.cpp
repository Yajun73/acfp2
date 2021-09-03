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

/**
 * @file app_abc.cpp
 * @author Yajun Hu (yajun.hu@neophotonics.com)
 * @brief CFP2-DCO MCU-ABC entry
 * @version 0.1
 * @date 2018-12-07
 *
 * @copyright Copyright (c) 2018
 *
 */

#include <FreeRTOS.h>
#include <task.h>

#include "mcu_gpio.h"
#include "mcu_i2c.h"
#include "mcu_spi.h"
#include "mcu_adc.h"
#include "mcu_dac.h"
#include "mcu_flash.h"
#include "util_clock.h"
#include "util_debug.h"
#include "util_rtos.h"
#include "util_imc.h"
#include "util_abc.h"

#include "bd_ad5668.h"
#include "bd_ad527x.h"
#include "bd_cdmdrv.h"

#include "app_debug.h"
#include "app_vio.h"

#include "prj_common.h"

// utils::clock::rtc sys_rtc;
utils::clock::hrc sys_hrc(pADI_GPT2);

mcu::i2c::I2C_BasicSlave i2cs0{pADI_I2C0, utils::imc::IMC_SLAVE_ADDR};
mcu::i2c::I2C_BasicMaster i2cm2{pADI_I2C2};
mcu::spi::SPI_BasicMaster spim0{pADI_SPI0};
mcu::spi::SPI_BasicMaster spim2{pADI_SPI2};
mcu::adc::ADC_Sequencer mcu_adc;
mcu::dac::VDAC mcu_vdac;
mcu::flash::FLASH mcu_flash;

utils::abc::Timer abc_tmr;
utils::abc::Servo abc_servo;
utils::abc::MZ_Controller_PID abc_mzms[6]{{0}, {1}, {2}, {3}, {4}, {5}};
// utils::abc::MZ_Controller_ButterFly abc_mzms_bf[6]{{0}, {1}, {2}, {3}, {4}, {5}};
utils::abc::ABC_Controller abc_control;
utils::abc::ABC_polling abc_polling;

static const osMutexAttr_t GLOBAL_I2C_ATTR = {
   "I2C",                                 // human readable mutex name
   osMutexRecursive | osMutexPrioInherit,  // attr_bits
   NULL,                                   // memory for control block
   0U                                      // size for control block
};

utils::rtos::mutex a_cfp2::abc_i2c0_mutex{&GLOBAL_I2C_ATTR};
utils::rtos::mutex a_cfp2::abc_i2c2_mutex{&GLOBAL_I2C_ATTR};

// static const osMutexAttr_t GLOBAL_SPI_ATTR = {
//    "SPI",                                 // human readable mutex name
//    osMutexRecursive | osMutexPrioInherit,  // attr_bits
//    NULL,                                   // memory for control block
//    0U                                      // size for control block
// };
// utils::rtos::mutex abc_spi0_mutex{&GLOBAL_SPI_ATTR};
// utils::rtos::mutex abc_spi2_mutex{&GLOBAL_SPI_ATTR};

bd::cdm::Driver cdm_driver{spim0, mcu::gpio::ID::MCU2_SPI0_CS};
bd::aio::AD5668 ad5668{spim2, mcu::gpio::ID::MCU2_SPI2_CS};

// bd::aio::AD5274 ad5274{i2cm1, 0x5e};
bd::aio::AD527X ad5274{i2cm2, a_cfp2::abc_i2c2_mutex, 0x5e, true, 100000.0f}; 

app::debug::DDB sys_ddbg;

const uint32_t page0_checksum __attribute__((section(".signature"))) = 0xffffffff;

int main(int argc, char *argv[]) {
    uint8_t firstDownload = mcu_flash.keys_init_first_downloaded();
    mcu_flash.image_state_init();
    // set all ISRs priority
    //Timebase, used by interface, highest
    NVIC_SetPriority(GPT2_IRQn, 1);     // HRC,             14
    //Interface with mcu_master
    NVIC_SetPriority(I2C0S_IRQn, 0);    // imc              24
    //Interface
    //Interface with Component
    NVIC_SetPriority(SPI0_IRQn, 2);     //cdm               21
    NVIC_SetPriority(SPI2_IRQn, 2);     //ad5668            23
    NVIC_SetPriority(I2C2M_IRQn, 2);    //ad5274(vga)       29
    //EXint 
    NVIC_SetPriority(EINT8_IRQn, 2);    //MCU_INT1          9
    // NVIC_SetPriority(PLA0_IRQn, 2);     // LOWpwr           30
    //Timebase
    NVIC_SetPriority(GPT2_IRQn, 3);     // HRC,             14
    //Polling-ADC
    NVIC_SetPriority(SEQ_IRQn, 3);      //adc               67
    //Polling                                                                                                                               
    NVIC_SetPriority(GPT1_IRQn, 4);     
    NVIC_SetPriority(GPT0_IRQn, 1);         // ABC_dither sampling rate    13
    
    NVIC_SetPriority(DMA_TRIG0_IRQn,3);     //DMA DAC
    NVIC_SetPriority(DMA_ADC_IRQn,3);       //DMA ADC

    mcu::gpio::EXT_INT_Initialize();
#ifdef DEBUG    
    utils::debug::printf("CFP2-DCO MCU-ABC\n");
#endif    
    utils::rtos::kernel::start();
}

