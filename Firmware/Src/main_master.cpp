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
 * @file app_master.cpp
 * @author Yajun Hu (yajun.hu@neophotonics.com)
 * @brief CFP2-DCO MCU-Main entry
 * @version 0.1
 * @date 2018-12-07
 *
 * @copyright Copyright (c) 2018
 *
 */

#include <DmaLib.h>
#include <FreeRTOS.h>
#include "ADuCM410.h"
#include <cstring>
#include <task.h>
#include "ClkLib.h"
#include "WdtLib.h"
#include "UrtLib.h"

#include "mcu_adc.h"
#include "mcu_dac.h"
#include "mcu_flash.h"
#include "mcu_gpio.h"
#include "mcu_i2c.h"
#include "mcu_mdio.h"
#include "mcu_spi.h"
#include "mcu_uart.h"

#include "bd_ad5592.h"
#include "bd_ad527x.h"
#include "bd_ltc3884.h"
#include "bd_s25fl064.h"

#include "ec_dsp.h"
#include "ec_dsp_canopus.h"
#include "ec_dsp_deneb.h"
#include "oc_cdm.h"
#include "oc_itla.h"

#include "util_clock.h"
#include "util_debug.h"
#include "util_imc.h"
#include "util_rtos.h"
#include "util_crc.h"
#include "util_apc.h"
#include "util_trace_tone.h"
#include "util_log.h"
#include "util_fsm.h"

#include "app_vio.h"
#include "app_ddm.h"
#include "app_debug.h"
#include "app_cdb.h"
#include "app_dip.h"
#include "app_pm.h"
#include "app_polling.h"
#include "app_odcc.h"
#include "app_wdt.h"
#include "prj_common.h"



// utils::clock::rtc sys_rtc;
utils::clock::hrc sys_hrc(pADI_GPT2);
mcu::i2c::I2C_BasicMaster i2cm0{pADI_I2C0};
mcu::i2c::I2C_BasicMaster i2cm2{pADI_I2C2};
mcu::spi::SPI_BasicMaster spim0{pADI_SPI0};
mcu::spi::SPI_BasicMaster spim2{pADI_SPI2};
mcu::uart::UART uart1{pADI_UART1};
mcu::adc::ADC_Sequencer mcu_adc;
mcu::dac::VDAC mcu_vdac;
mcu::flash::FLASH mcu_flash;
static const osMutexAttr_t GLOBAL_I2C0_ATTR = {
   "I2C0",                                 // human readable mutex name
   osMutexRecursive | osMutexPrioInherit,  // attr_bits
   NULL,                                   // memory for control block
   0U                                      // size for control block
};

static const osMutexAttr_t GLOBAL_I2C2_ATTR = {
   "I2C2",                                 // human readable mutex name
   osMutexRecursive | osMutexPrioInherit,  // attr_bits
   NULL,                                   // memory for control block
   0U                                      // size for control block
};

utils::rtos::mutex a_cfp2::main_i2c0_mutex{&GLOBAL_I2C0_ATTR};
utils::rtos::mutex a_cfp2::main_i2c2_mutex{&GLOBAL_I2C2_ATTR};

static const osMutexAttr_t GLOBAL_SPI0_ATTR = {
   "SPI0",                                 // human readable mutex name
   osMutexRecursive | osMutexPrioInherit,  // attr_bits
   NULL,                                   // memory for control block
   0U                                      // size for control block
};
static const osMutexAttr_t GLOBAL_SPI2_ATTR = {
   "SPI2",                                 // human readable mutex name
   osMutexRecursive | osMutexPrioInherit,  // attr_bits
   NULL,                                   // memory for control block
   0U                                      // size for control block
};
utils::rtos::mutex a_cfp2::main_spi0_mutex{&GLOBAL_SPI0_ATTR};
utils::rtos::mutex a_cfp2::main_spi2_mutex{&GLOBAL_SPI2_ATTR};
#if HAS_EFLASH
static const osMutexAttr_t GLOBAL_EFLASH_ATTR = {
   "EFLASH",                                 // human readable mutex name
   osMutexRecursive | osMutexPrioInherit,  // attr_bits
   NULL,                                   // memory for control block
   0U                                      // size for control block
};
utils::rtos::mutex a_cfp2::eflash_mutex{&GLOBAL_EFLASH_ATTR};
static const osMutexAttr_t GLOBAL_EFELOG_ATTR = {
   "EFELOG",                                 // human readable mutex name
   osMutexRecursive | osMutexPrioInherit,  // attr_bits
   NULL,                                   // memory for control block
   0U                                      // size for control block
};
utils::rtos::mutex a_cfp2::efelog_mutex{&GLOBAL_EFELOG_ATTR};
static const osMutexAttr_t GLOBAL_ELOG_ATTR = {
   "ELOG",                                 // human readable mutex name
   osMutexRecursive | osMutexPrioInherit,  // attr_bits
   NULL,                                   // memory for control block
   0U                                      // size for control block
};
utils::rtos::mutex a_cfp2::elog_mutex{&GLOBAL_ELOG_ATTR};
#endif 
bd::dsp::LTC3884 ltc3884 __attribute__((section(".state_hitless"))){i2cm2, a_cfp2::main_i2c2_mutex, 0x60};
bd::aio::AD527X ad5272{i2cm2, a_cfp2::main_i2c2_mutex, 0x5e, false, 20000.0f};

bd::flash::S25FL064 s25fl064(spim2, a_cfp2::main_spi2_mutex, mcu::gpio::ID::MCU1_SPI2_CS2);
bd::aio::AD5592 ad5592_u28 __attribute__((section(".state_hitless")))(spim2, a_cfp2::main_spi2_mutex, mcu::gpio::ID::MCU1_SPI2_CS1, REF_OUT3V, 0xf0, 0x0f, 0, 0);
bd::aio::AD5592 ad5592_u59 __attribute__((section(".state_hitless")))(spim2, a_cfp2::main_spi2_mutex, mcu::gpio::ID::MCU1_SPI2_CS3, REF_INTER2V5, 0b111<<3, 0b11<<6 , 0, 0b111);

utils::imc::IMC_Master imc_master{i2cm0, a_cfp2::main_i2c0_mutex};
utils::imc::IMC_ABC imc_abc;
utils::imc::IMC_UPGRADE imc_upgrade;
utils::imc::IMC_FLASH imc_flash;
utils::imc::IMC_ABC_MCU imc_abc_mcu;
app::ddm::DDM sys_ddm __attribute__((section(".state_hitless")));

app::debug::DDB sys_ddbg;
app::msa::MSA sys_msa;

#if HAS_ODCC
app::msa::cdb::CDB sys_cdb;
app::odcc::ODCC sys_odcc __attribute__((section(".buffer")));
#endif

app::msa::DIP task_dip;
app::msa::PIN_DIP pin_dip;

app::msa::POLLING task_polling;
app::msa::POLLING_SLOW task_polling_slow;

app::msa::PM task_pm;

app::msa::PMTimer pm_timer;

utils::cfpmsa::fsm::State_Fault utils::cfpmsa::fsm::state_Fault{&task_fsm};
utils::cfpmsa::fsm::State_Reset utils::cfpmsa::fsm::state_Reset{&task_fsm};
utils::cfpmsa::fsm::State_Initialize utils::cfpmsa::fsm::state_Initialize{&task_fsm};
utils::cfpmsa::fsm::State_LowPower utils::cfpmsa::fsm::state_LowPower{&task_fsm};
utils::cfpmsa::fsm::State_HighPowerUp utils::cfpmsa::fsm::state_HighPowerUp{&task_fsm};
utils::cfpmsa::fsm::State_TxOff utils::cfpmsa::fsm::state_TxOff{&task_fsm};
utils::cfpmsa::fsm::State_TxTurnOn utils::cfpmsa::fsm::state_TxTurnOn{&task_fsm};
utils::cfpmsa::fsm::State_Ready utils::cfpmsa::fsm::state_Ready{&task_fsm};
utils::cfpmsa::fsm::State_TxTurnOff utils::cfpmsa::fsm::state_TxTurnOff{&task_fsm};
utils::cfpmsa::fsm::State_HighPowerDown utils::cfpmsa::fsm::state_HighPowerDown{&task_fsm};

utils::cfpmsa::fsm::FSM task_fsm;

utils::ctrl::APC apc __attribute__((section(".state_hitless")));
utils::ctrl::APC_SOA apc_soa __attribute__((section(".state_hitless")));

#if TRACE_TONE_EN   
utils::ctrl::TraceTone trace_tone;
#endif

ec::dsp::Deneb_DSP dsp_deneb;
ec::dsp::Canopus_DSP dsp_canopus;

oc::cdm::CDM oc_cdm __attribute__((section(".state_hitless")));
oc::itla::ITLA itla __attribute__((section(".state_hitless"))){uart1};

#if HAS_LOGGER
utils::log::Recorder logger;
#endif
#if HAS_WDT_BREATH
app::wdt::WDT wdt_task;
utils::imc::IMC_WDT imc_wdt;
#endif
// utils::debug::Profiling p_debug;
const uint32_t page0_checksum __attribute__((section(".signature"))) = 0xffffffff;

int main(int argc, char *argv[]) {
   utils::debug::printf("CFP2-DCO MCU-Main\n");
   // sys_ddm.initializeAll();//move to DDM()
   uint8_t firstDownload = mcu_flash.keys_init_first_downloaded();
    
   sys_msa.image_state_init();
   sys_msa.regs_init();
   sys_hrc.wait_us(1000);

   UrtIntSta(pADI_UART1);
   UrtFifoClr(pADI_UART1, BITM_UART_FCR_RFCLR|BITM_UART_FCR_TFCLR);
   UrtRx(pADI_UART1);

   mcu::gpio::EXT_INT_Initialize();
   mcu::mdio::MDIO::Initialize();
#if HAS_WDT_BREATH
   wdt_task.init();
#endif
   app::msa::MSA::internal_write(0xb050, 1 << 15); // placed at the end after MDIO is ready
   // sys_ddm.init_hardware_version_id();
   utils::rtos::kernel::start();
}
