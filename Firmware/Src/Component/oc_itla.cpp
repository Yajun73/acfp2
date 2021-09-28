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

#include <string.h>
#include "GptLib.h"
#include "prj_common.h"
#include "app_ddm.h"
#include "app_msa.h"
#include "app_vio.h"
#include "oc_itla.h"
#include "mcu_uart.h"
#include "util_clock.h"
#include "util_apc.h"
#include "util_abc.h"
#include "util_fsm.h"
#include "util_imc.h"
#include "util_rtos.h"
#include "util_log.h"

namespace oc {
namespace itla {
#if ITLA_MUTEX_EN
const osMutexAttr_t ITLA_MUTEX_ATTR = {
    "ITLA",                                // human readable mutex name
    osMutexRecursive | osMutexPrioInherit, // attr_bits
    NULL,                                  // memory for control block
    0U                                     // size for control block
};

ITLA::ITLA(mcu::uart::UART &uart) : _uart{uart}, mutex_{&ITLA_MUTEX_ATTR} {}
#else
ITLA::ITLA(mcu::uart::UART &uart) : _uart{uart} {}
#endif

uint32_t ITLA::send_and_recv() {
    int result;
    uint32_t ret;

    _uart.write(command_, 4);
    memset(response_, 0, 4);
    result = _uart.read(response_, 4);

    uint8_t times = 0;
    bool has_error = false;
    while (result != mcu::uart::UART_RETURN_OK || !bip4(response_, false) || response_[1] != command_[1]) {
#ifdef DEBUG
        if (result == mcu::uart::UART_RETURN_OK) {
            utils::debug::printf("bip4 err!\n");
        }
#endif
        if (times >= 5) {
            has_error = true;
            break;
        }
        times++;

        utils::rtos::delay(1);
        _uart.write(command_, 4);
        memset(response_, 0, 4);
        result = _uart.read(response_, 4);
    }
    ret = has_error ? ITLA_RETURN_ERROR : ((response_[0] << 24) | (response_[1] << 16) | (response_[2] << 8) | response_[3]);
    return ret;
}

bool ITLA::read_is_untrusted() {
    // return task_fsm.is_Ready() && (sys_msa.internal_read(0x9008) >> 3 & 0b111) != 0b111;
    return task_fsm.is_Ready() && (sys_msa.internal_read(0x9008) >> 3 & 0b11) != 0b11; // can read after itla and abc is locked
}

uint32_t ITLA::read(uint8_t regaddr) {
#if !HAS_ITLA
    return 0;
#endif
    mutex_acquire();

    int result;
    uint32_t ret;
    uint16_t retry_times =0;
loop:
    command_[0] = 0x0;
    command_[1] = regaddr;
    command_[2] = command_[3] = 0;
    bip4(command_, true);
    memset(response_, 0, 4);
    
    _uart.write(command_, 4);
    result = _uart.read(response_, 4);
    if (result != mcu::uart::UART_RETURN_OK || !bip4(response_, false) || response_[1] != regaddr) {
        ret = ITLA_RETURN_ERROR; // can not call send_and_recv() to loop for regaddr = 0xB
#ifdef DEBUG
        utils::debug::printf("itla::read error, regaddr=%x \n", regaddr);
#endif          
    } else {
        ret = (response_[0] << 24) | (response_[1] << 16) | (response_[2] << 8) | response_[3];
    }
#if defined(MCU_MAIN)
    if (ret == ITLA_RETURN_ERROR && regaddr!=CMD_RESET_ENABLE) {
        
        sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_UART,1); //flag
        if(retry_times>mcu::uart::UART_CHIP_TRY_COUNT){
#if HAS_LOGGER
            logger.log_OTHER(utils::log::OTHER_ID::OTHER_TYPE_RESET_ITLA_FAIL, retry_times, regaddr);
#endif
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_OTHER, 0xB024, app::msa::FAULT_OTHER, 1, false);
            mutex_release();
            task_fsm.goto_fault(app::msa::FAULT_OTHER_UART_ITLA);
            return ret;
        }
#if HAS_LOGGER
        logger.log_OTHER(utils::log::OTHER_ID::OTHER_TYPE_RESET_ITLA, retry_times, regaddr);
#endif
        retry_times ++;
        reset();
        goto loop;
    }
#endif 

    mutex_release();
    return ret;
}

uint32_t ITLA::write(uint8_t regaddr, uint16_t regval) {
#if !HAS_ITLA
    return 0;
#endif
    mutex_acquire();

    if (regaddr == CMD_CHANNEL) {
        app::msa::MSA::internal_write_bit(0x9008, 3, 0);
        app::msa::MSA::internal_write_bit(0x9009, 1, 0);
    }

#ifdef DEBUG
    utils::debug::printf("itla::write,regaddr=%x,regval=%x\n", regaddr, regval);
#endif

    uint32_t ret;
    uint16_t retry_times =0;
loop:
    command_[0] = 0x1;
    command_[1] = regaddr;
    command_[2] = regval >> 8;
    command_[3] = regval & 0xff;
    bip4(command_, true);
    // memset(response_, 0, 4);

    ret = send_and_recv();
#ifdef DEBUG
    if (ret == ITLA_RETURN_ERROR) {
        utils::debug::printf("itla::write ERROR!,regaddr=%x,regval=%x\n", regaddr, regval);
    }
#endif
#if defined(MCU_MAIN)
    if (ret == ITLA_RETURN_ERROR && regaddr!=CMD_RESET_ENABLE) {
        
        sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_UART,1); //flag
        if(retry_times>mcu::uart::UART_CHIP_TRY_COUNT){
#if HAS_LOGGER
            logger.log_OTHER(utils::log::OTHER_ID::OTHER_TYPE_RESET_ITLA_FAIL, retry_times, regaddr);
#endif
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_OTHER, 0xB024, app::msa::FAULT_OTHER, 1, false);
            mutex_release();
            task_fsm.goto_fault(app::msa::FAULT_OTHER_UART_ITLA);
            return ret;
        }
#if HAS_LOGGER
        logger.log_OTHER(utils::log::OTHER_ID::OTHER_TYPE_RESET_ITLA, retry_times, regaddr);
#endif
        retry_times ++;
#if 0 
        if(oc::itla::ITLA::CMD_FCF1_R == regaddr){
            reset();    //only reset while first writing
        }
#endif
        reset();
        goto loop;
    }
#endif 
    mutex_release();
    return ret;
}

bool ITLA::bip4(uint8_t *command, bool insert) {
    uint8_t bip_8 = (command[0] & 0x0f) ^ command[1] ^ command[2] ^ command[3];
    uint8_t bip_4 = bip_8 ^ (bip_8 << 4);
    if (insert) {
        command[0] = (command[0] & 0x0f) | (bip_4 & 0xf0);
    }
    if ((command[0] & 0xf0) == (bip_4 & 0xf0))
        return true;
    else
        return false;
}

bool ITLA::check_resp_valid(uint32_t ret) {
    if (!((ret >> 24) & 0x03)) { // status filed is 0, OK
        return true;
    } else {
        return false;
    }
}

bool ITLA::wip(void) {
    auto regv = read(oc::itla::ITLA::CMD_WIP) & 0xffff;
    return 0x10 != regv && 0x00 != regv;
}

void ITLA::wait_wip(uint16_t timeout_secs) {
    uint64_t lastTime = sys_hrc.current();
    while (wip()) {
        if (abs(sys_hrc.current() - lastTime) > timeout_secs * utils::clock::hrc::TICKS_PER_S) {
                app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_OTHER, 0xB024, app::msa::FAULT_OTHER, 1, false);
                task_fsm.goto_fault(app::msa::FAULT_OTHER_UART_ITLA);
                return;
            }
        utils::rtos::delay(1);
    }
}
void ITLA::reset(){
    // app::vio::DIO itla_rst_n(app::vio::DIO::ID::ITLA_OIF_RST_N);
    // itla_rst_n.state(app::vio::DIO::State::LOW);
    // sys_hrc.wait_us(10000);
    // itla_rst_n.state(app::vio::DIO::State::HIGH);
    // sys_hrc.wait_us(10000);
    app::vio::DIO itla_rst_n(app::vio::DIO::ID::ITLA_OIF_MODSEL);
    itla_rst_n.state(app::vio::DIO::State::LOW);
    sys_hrc.wait_us(10000);
    itla_rst_n.state(app::vio::DIO::State::HIGH);
    sys_hrc.wait_us(10000);
    itla_rst_n.state(app::vio::DIO::State::LOW);
    sys_hrc.wait_us(10000);
}
void ITLA::change_channel(int channel, int grid) {
    app::vio::AOUT rx_voa(app::vio::AOUT::ID::RX_VOA_DAC);
    rx_voa.aval(0); // turn off RXVOA
    sys_msa.internal_write(0x9007, 0);
    sys_msa.internal_bits_write(0x9009, 0b1111 << 2, 0); // clear bit 5-2

    int local_channel = 1;
    if (6250 == grid) {
        local_channel = grid * (channel - 1) / 100 + 1;
    } else {
        local_channel = channel;
    }
    write(CMD_CHANNEL, local_channel);

    // while (wip()); // wait itla ready
    rx_voa.aval(sys_ddm.rx_voa_turnon_vol); // turn on RXVOA
}

void ITLA::deInitialize() {
    // initialized = false;
}

void ITLA::Initialize() {
    // app::vio::DIO itla_rst_n(app::vio::DIO::ID::ITLA_OIF_RST_N);
    // itla_rst_n.state(app::vio::DIO::State::HIGH);
    // utils::rtos::delay(1000);
    // TODO: RST// DELAY(1000)
    app::vio::DIO itla_dis(app::vio::DIO::ITLA_DIS);
    itla_dis.state(app::vio::DIO::State::LOW);
    utils::rtos::delay(100);
    task_fsm.point(151);
    auto minMHz = app::msa::MSA::getNvrMinLaserFrequency();
    uint16_t minTHz = (uint16_t)(minMHz / 1000000.0f);
    uint16_t min100MHz = (uint16_t)(minMHz / 100.0f - minTHz * 10000);
    uint16_t minMHz_67 = (uint16_t)(minMHz - minTHz * 1000000 - min100MHz * 100);

    write(oc::itla::ITLA::CMD_FCF1_R, minTHz);
    write(oc::itla::ITLA::CMD_FCF2_R, min100MHz);
    write(oc::itla::ITLA::CMD_FCF3_R, minMHz_67);
    task_fsm.point(152);
    app::msa::cb_B400_sub(sys_msa.internal_read(0xb400), sys_msa.internal_read(0xb400));

    sys_ddm.itla_default_power =  read(oc::itla::ITLA::CMD_OPSH);
    write(oc::itla::ITLA::CMD_PWR, sys_ddm.itla_default_power);
    utils::rtos::delay(100);
    task_fsm.point(153);
    write(oc::itla::ITLA::CMD_FINE_TUNE_FREQUENCY, sys_msa.internal_read(0xb430));
    task_fsm.point(154);
    itla_dis.state(app::vio::DIO::State::HIGH);
    task_fsm.point(155);
    sys_ddm.itla_thz = getTHz();
    if (sys_ddm.itla_thz < 0.001) {
        sys_ddm.itla_thz = (float)(minMHz / 1000000.0f);
    }
    task_fsm.point(156);
    uint32_t uInt32Value = read(oc::itla::ITLA::CMD_AGE);
    if (uInt32Value != ITLA_RETURN_ERROR) {
        sys_msa.internal_write(0x92BF, uInt32Value & 0xFFFF);
    }
}

uint32_t ITLA::getMHz() {
    uint16_t THz = (0xFFFF & read(oc::itla::ITLA::CMD_LF1_R));
    uint16_t GHz = (0xFFFF & read(oc::itla::ITLA::CMD_LF2_R));
    uint16_t MHz = (0xFFFF & read(oc::itla::ITLA::CMD_LF3_R));
    return 1000000 * THz + 100 * GHz + MHz;
}

uint32_t ITLA::getGHz() {
    return getMHz() / 1000;
}

float ITLA::getTHz() {
    return getMHz() / 1000000.0f;
}

void ITLA::refreshRegister() {
    uint16_t THz = (0xFFFF & read(oc::itla::ITLA::CMD_LF1_R));
    uint16_t GHz = (0xFFFF & read(oc::itla::ITLA::CMD_LF2_R));
    uint16_t MHz = (0xFFFF & read(oc::itla::ITLA::CMD_LF3_R));

    sys_msa.internal_write(0xB450, THz);
    sys_msa.internal_write(0xB460, (uint16_t)(GHz * 2 + MHz / 50)); // (GHz/10 + MHz/1000) * 20

    sys_msa.internal_write(0xB470, THz);
    sys_msa.internal_write(0xB480, (uint16_t)(GHz * 2 + MHz / 50));
}

void ITLA::getCaseTemperatures() {
    if (read_is_untrusted()) {
        return;
    }

    uint8_t data_len = read(oc::itla::ITLA::CMD_Module_Temperatures_R);
    uint16_t temp_diode = read(0xB) & 0xffff; // read one data, unit: 100c
    uint32_t uInt32Value = read(0xB);
    if (uInt32Value == ITLA_RETURN_ERROR) {
#ifdef DEBUG
        utils::debug::printf("CMD_Module_Temperatures_R error \n");
#endif
        return;
    }
    uint16_t temp_case = uInt32Value & 0xffff; // read another data
    // sys_msa.internal_write(0x90b8, (int16_t)(((int16_t)temp_case) * 256.0f / 100.0f));
    // sys_msa.internal_write(0x9094, (int16_t)(((int16_t)temp_case) * 256.0f / 100.0f));
    sys_msa.internal_write(0x904A, (int16_t)(((int16_t)temp_case) * 256.0f / 100.0f));
}

} // namespace itla
} // namespace oc
