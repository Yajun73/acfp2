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
#include "mcu_mdio.h"
#include "app_debug.h"
#include "app_cdb.h"
#include "app_msa.h"
#include "app_dip.h"
#include <cassert>
#include <debugio.h>

namespace mcu {
namespace mdio {

#if TIMING_DEBUG
static uint64_t mdio_isr_addr_ticks_used =0;
static uint64_t mdio_isr_read_ticks_used =0;
static uint64_t mdio_isr_write_ticks_used =0;
static uint64_t mdio_isr_inc_addr_ticks_used = 0;
#endif

MDIO_SETUP_t gMdioSetup = 
{
   .mdEn = 1,                                        //MDIO Enable
   .mdDrive = ENUM_MDIO_MDCON_MD_DRV_MD_DRV_PP,        //Enable Open-drain or Push-pull of MDIO Drive
   .mdPhyWidth = ENUM_MDIO_MDCON_MD_PHM_EN_3BITS,    // PHY Address Bit Width = 3bits
   .mdDevAddr = 0x01,                               //device address. Normally 01. 
   .mdPhySel = 0x00,          //0x00:PHYADR, 0x07:softaddr, bit0:2 Selects Expected PHYADR Bits. All the 5 bits PHYADR according to correspond software provided,0:phyaddr 1:softaddr
   .mdSwAddr = 0x06,           //Software Provided PHYADR. 
   .mdPaddrPe= 0x07,        //PADDR[4:0] PE Control.default ,not found to be useful in MdSetup()?
   
//-----------Interrupt ------------     
   .mdPhyNonMatchIen = 0,   //Interrupt Enable for MD_PHYN. Disabled,       PHY Address Not Matching Status
   .mdPhyMatchIen = 0,      //Interrupt Enable for MD_PHYM. Disabled,       PHY Address Matching Status
   .mdDevNonMatchIen = 0,   //Interrupt Enable for MD_DEVN. Disabled        Device Address None Match Status.
   .mdDevMatchIen = 0,      //Interrupt Enable for MD_DEVM. Disabled        Device Address Matching Status.
   .mdReadIen = 1,          //Interrupt Enable for MD_RDF.                  Read Frame Status
   .mdIncReadIen= 1,        //Interrupt Enable for MD_INCF.                 Post Read Increment Address Frame Status.
   .mdAddressIen = 1,       //Interrupt Enable for MD_ADRF.                 Address Frame Status.
   .mdWriteIen = 1,         //Interrupt Enable for MD_WRF.                  Write Frame Status.
   
};

void MDIO::Initialize() {
    NVIC_DisableIRQ(MDIO_IRQn);  //Disable MDIO interrupt source in NVIC.
    //GPIO mux
    DioCfgPin(pADI_GPIO3,PIN5,P3_5_MCK);
    DioCfgPin(pADI_GPIO3,PIN6,P3_6_MDIO);
    DioCfgPin(pADI_GPIO3,PIN0,P3_0_MDADDR0);
    DioCfgPin(pADI_GPIO3,PIN1,P3_1_MDADDR1);
    DioCfgPin(pADI_GPIO3,PIN2,P3_2_MDADDR2);
    // DioCfgPin(pADI_GPIO3,PIN3,P3_3_MDADDR3);
    // DioCfgPin(pADI_GPIO3,PIN4,P3_4_MDADDR4);
    
    MdSetup(&gMdioSetup); 
    NVIC_EnableIRQ(MDIO_IRQn);  //Enable MDIO interrupt source in NVIC.
// set all ISRs priority
    //Interface
    //Interface with outside-client
    NVIC_SetPriority(MDIO_IRQn, 0);     // MDIO,                    17
    //Interface with mcu_slave
    NVIC_SetPriority(I2C0M_IRQn, 0);    //IMC                       25 
    //Interface with Component
    NVIC_SetPriority(UART1_IRQn, 2);    //ITLA                      20
    NVIC_SetPriority(SPI0_IRQn, 2);     //DSP                       21
    NVIC_SetPriority(SPI2_IRQn, 2);     //s25fl064, ad5592          23
    NVIC_SetPriority(I2C2M_IRQn, 2);    //ltc3884,ad5272            29
    //Exint 
    NVIC_SetPriority(EINT1_IRQn, 2);    // LINE_LOS,                2
    NVIC_SetPriority(EINT7_IRQn, 2);    // TX DIS                   8
    NVIC_SetPriority(EINT9_IRQn, 2);    // LOW PWR,                 10

    NVIC_SetPriority(PLA0_IRQn, 2);     // LOF                      30   
    //Timebase
    NVIC_SetPriority(GPT2_IRQn, 2);     // HRC,                     14                                              
    //POLLING-ADC
    NVIC_SetPriority(SEQ_IRQn, 3);      // ADC sample&handle_rx_los 67
    //POLLING
    NVIC_SetPriority(GPT1_IRQn, 4);     // internal PM source       13   
}

}   // namespace mdio
}   // namespace mcu

extern "C" {


static int current_register_addr;

//RTOS API is forbidden in ISR priority < 2, #define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY  2
void MDIO_Int_Handler(void) {
    #if TIMING_DEBUG
    uint64_t ticks_start= sys_hrc.current();
    #endif
    int iMdioSta = MdSta(); // Clears interrupt.
    int val;
    app::msa::MSA::REG_TYPE regType;

    if (iMdioSta & BITM_MDIO_MDSTA_MD_WRF) {  //if Write Frame Status
        int adr = MdAdr();
        val = MdRxd();
        if (app::debug::DDB::within(adr)) {
            app::debug::DDB::write(adr, val);
#if HAS_ODCC
        } else if (app::msa::cdb::CDB::within(adr)) {
            app::msa::cdb::CDB::write(adr, val);
#endif
        } else if (app::msa::MSA::REG_TYPE::INVALID_REG != (regType = app::msa::MSA::within(adr))) {
            app::msa::MSA::external_write_sub(adr, val, regType);
        } else {
            app::msa::MSA::write_command_error(adr, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_COMMAND_NOT_VALID, true);   
        }
        #if TIMING_DEBUG
        mcu::mdio::mdio_isr_write_ticks_used = sys_hrc.current() -ticks_start; //116ticks(before), 52-70ticks(optimized)
        #endif
    } else if (iMdioSta & BITM_MDIO_MDSTA_MD_ADRF) {   // if Address Frame Status
        current_register_addr = MdAdr();
        if (app::debug::DDB::within(current_register_addr)) {
            val = app::debug::DDB::read(current_register_addr);
#if HAS_ODCC
        } else if (app::msa::cdb::CDB::within(current_register_addr)) {
            val = app::msa::cdb::CDB::read(current_register_addr);
#endif
        } else if (app::msa::MSA::REG_TYPE::INVALID_REG != (regType = app::msa::MSA::within(current_register_addr))) {
            val = app::msa::MSA::external_read_sub(current_register_addr, regType);
        } else {
            val = 0;
        }
        MdTxd(val);
        #if TIMING_DEBUG
        mcu::mdio::mdio_isr_addr_ticks_used = sys_hrc.current() -ticks_start; //70ticks, must less than 20+11us
        #endif
    } else if (iMdioSta & BITM_MDIO_MDSTA_MD_INCF) {//if Post Read Increment Address Frame Status
        current_register_addr++;
        if (app::debug::DDB::within(current_register_addr)) {
            val = app::debug::DDB::read(current_register_addr);
#if HAS_ODCC
        } else if (app::msa::cdb::CDB::within(current_register_addr)) {
            val = app::msa::cdb::CDB::read(current_register_addr);
#endif
        } else if (app::msa::MSA::REG_TYPE::INVALID_REG != (regType = app::msa::MSA::within(current_register_addr))) {
            val = app::msa::MSA::external_read_sub(current_register_addr, regType);
        } else {
            val = 0;
        }
        MdTxd(val);
        #if TIMING_DEBUG
        mcu::mdio::mdio_isr_inc_addr_ticks_used = sys_hrc.current() -ticks_start; //50ticks, must less than 20+11us
        #endif

    } else if (iMdioSta & BITM_MDIO_MDSTA_MD_RDF) { //if Read Frame Status
        #if TIMING_DEBUG
        mcu::mdio::mdio_isr_read_ticks_used = sys_hrc.current() -ticks_start;  //5ticks
        #endif
        // do all COR register bits.
        // sys_msa.cor(MdAdr());
    } else { // do nothing
        return;
    }
}

} //end of extern "C"
