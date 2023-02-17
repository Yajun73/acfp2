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
#include "prj_common.h"
#include <cassert>
#include <cmath>
#include <cstring>
#include <debugio.h>
#include "ADuCM410.h"
#include "FreeRTOS.h"
#include "DioLib.h"
#include "FeeLib.h"
#include "IntLib.h"
#include "task.h"
#include "GptLib.h"

#include "app_vio.h"
#include "mcu_adc.h"
#include "mcu_dac.h"
#include "mcu_flash.h"
#include "mcu_i2c.h"
#include "bd_ad527x.h"
#include "util_crc.h"
#include "util_version.h"
#include "util_clock.h"
#include "util_debug.h"
#include "util_fsm.h"
#include "util_imc.h"
#include "util_rtos.h"

#if defined(MCU_MAIN) 
#include "app_ddm.h"
#include "app_debug.h"
#include "app_odcc.h"
#include "app_msa.h"
#include "app_dip.h"
#include "app_pm.h"
#include "app_polling.h"
#include "ec_dsp.h"
#include "ec_dsp_canopus.h"
#include "ec_dsp_deneb.h"
#include "oc_cdm.h"
#include "oc_itla.h"
#include "bd_ad5592.h"
#include "bd_s25fl064.h"
#include "bd_ltc3884.h"
#include "mcu_mdio.h"
#include "util_log.h"
#include "util_apc.h"
#include "util_trace_tone.h"
#elif defined(MCU_ABC)
#include "bd_cdmdrv.h"
#include "bd_ad5668.h"
#include "util_abc.h"
#endif

using namespace ec::dsp; // in order to solve register.cpp include m200.h

namespace app {
namespace msa {

DIP_QUEUE dip_queue;

bool DIP_QUEUE::enqueue(uint8_t action, uint16_t addr, uint16_t val, uint16_t old_val) {
    app::msa::MSA::internal_write_bit(0xB050, 15, 0); //TODO: flow control
    _queue[_rear].action = action;
    _queue[_rear].addr = addr;
    _queue[_rear].val = val;
    _queue[_rear].old_val = old_val;
    _size++;
    _rear = (_rear + 1) % DIP_QUEUE_CAPACITY;
    return true;
}

DIP_ITEM *DIP_QUEUE::dequeue() {
    if (is_empty()) {
        return NULL;
    }
    DIP_ITEM *item;
    item = &_queue[_front];
    _front = (_front + 1) % DIP_QUEUE_CAPACITY;
    _size--; //TODO:move out after set data[]  
    return item;
}

void DIP::write(uint16_t addr, uint16_t val, uint16_t old_val) {
    if (dip_queue.is_full()) {
        app::msa::MSA::internal_write(addr, old_val);
        app::msa::MSA::write_command_error(addr, val, 1 << mcu::mdio::COMMAND_ERROR_STATUS_MDIO_WRITE_DONE_WHILE_MODULE_BUSY, true);
        return;
    }
    dip_queue.enqueue(WRITE_ACTION, addr, val, old_val);
}

void DIP::spin() {

    utils::rtos::thread::threadStartReleaseMutex();
    uint16_t data[4];

    while (true) {
        _breath_ticks ++;
        if (!dip_queue.is_empty()) {
            DIP_ITEM *item = dip_queue.dequeue();
            assert(item != NULL);
            data[0] = item->action;
            data[1] = item->addr;
            data[2] = item->val;
            data[3] = item->old_val;
            if (WRITE_ACTION == data[0]) {
#ifdef DEBUG
                utils::debug::printf("mdio_write,addr=%x,val=%x\n", data[1], data[2]);
#endif
                // app::msa::MSA::internal_write_bit(0xB050, 15, 0);
                if (lookup_regCb(data[1], data[2], data[3])) {
                    sys_msa.internal_write_bit(0xB050, 14, 0); // Clear command error status
                }
                // sys_msa.internal_write_bit(0xB050, 15, 1);
                // sys_msa.internal_write_bit(0xB054, 15, 1);
                if (dip_queue.is_empty()) {
                    app::msa::MSA::internal_write_bit(0xB050, 15, 1);
                    app::msa::MSA::internal_write_bit(0xB054, 15, 1);
                }
            }

        } else {
            utils::rtos::delay(1);
        }
    }
}

// DIP::DIP() {
// }
DIP::DIP() : utils::ActiveObject{"DIP", osPriorityHigh, DIP_STACKSIZE} {
}
void PIN_DIP::lowpwr_int_ToHiPwrDown() {
    uint16_t data[4];
    data[0] = LPWR_INT_ACTION;
    data[1] = 0;
    data[2] = 0;
    data[3] = 0;
    _mq.put(data, 0, 0);
}

void PIN_DIP::lowpwr_int_ToTxTurnOff() {
    uint16_t data[4];
    data[0] = LPWR_INT_ACTION;
    data[1] = 1;
    data[2] = 0;
    data[3] = 0;
    _mq.put(data, 0, 0);
}

void PIN_DIP::fault_int() {
    uint16_t data[4];
    data[0] = LPWR_INT_ACTION;
    data[1] = 2;
    data[2] = 0;
    data[3] = 0;
    _mq.put(data, 0, 0);
}

void PIN_DIP::notify_set_alm_pin(bool en) {
    uint16_t data[4];
    data[0] = SET_ALM_PIN_ACTION;
    data[1] = en ? 1 : 0;
    data[2] = 0;
    data[3] = 0;
    _mq.put(data, 0, 0);
}

void PIN_DIP::update_operation_time() {
    uint16_t data[4];
    data[0] = UPDATE_OP_TIME_ACTION;
    data[1] = 0;
    data[2] = 0;
    data[3] = 0;
    _mq.put(data, 0, 0);
}

void PIN_DIP::breath_trigger() {
    uint16_t data[4];
    data[0] = BREATH_TRIGGER_ACTION;
    data[1] = 0;
    data[2] = 0;
    data[3] = 0;
    _mq.put(data, 0, 0);    
}

void PIN_DIP::update_module_alarm_temp_time() {
    uint16_t data[4];
    data[0] = UPDATE_ALRM_TEMP_TIME_ACTION;
    data[1] = 0;
    data[2] = 0;
    data[3] = 0;
    _mq.put(data, 0, 0);
}

#if MDIO_TIMING_OPTIMIZE
void PIN_DIP::lookup_cb(uint16_t addr, uint16_t val, uint16_t oldVal) {
    uint16_t data[4];
    data[0] = LOOKUP_CB_ACTION;
    data[1] = addr;
    data[2] = val;
    data[3] = oldVal;
    _mq.put(data, 0, 0);
}
#endif

void PIN_DIP::spin() {

    utils::rtos::thread::threadStartReleaseMutex();
    uint16_t data[4];
    while (true) {
        if (osOK == _mq.get(data, nullptr, osWaitForever)) {
            if (LPWR_INT_ACTION == data[0]) {
                sys_msa.dis_vcc_detect = false;
#if !DEBUG_FAULT_HOLDON_POWER

                app::vio::DIO psen(app::vio::DIO::ID::EN_PS);
                psen.state(app::vio::DIO::State::LOW); // shutdown EN_PS

                app::vio::DIO en_icr_n(app::vio::DIO::ID::EN_3V3_ICR);
                en_icr_n.state(app::vio::DIO::State::LOW);// Poweroff ICR

                app::vio::DIO en_drv_n(app::vio::DIO::ID::EN_3V3_DRV);
                en_drv_n.state(app::vio::DIO::State::LOW);// Poweroff CDM_DRV

                app::vio::DIO en_tec_n(app::vio::DIO::ID::EN_3V3_TEC);
                en_tec_n.state(app::vio::DIO::State::LOW);// Poweroff CDM_TEC

                app::vio::AOUT soa_dac(app::vio::AOUT::ID::SOA_DAC);
                soa_dac.aval(0);
                #if ITLA_RST_LOWPWR
                itla.power_down();
                #endif
                imc_abc_mcu.ABC_Process_Lowpwr();   //shutdown 2nd switch in slave-mcu
#endif
                sys_msa.DISABLE_POLLING(true);
                sys_msa.DISABLE_PM(true);
                task_polling.restart();
                task_polling_slow.restart();

                task_pm.restart();
                task_fsm.restart();
                dip_queue.empty();
                ec::dsp::reset_state();
                task_dip.restart();
                // p_debug.start();
                sys_msa.internal_write_bit(0xB050, 15, 1); // avoid 0xb050.15 = 0 when cb_xxxx does not return

                utils::rtos::delay(2);
                if (0 == data[1]) { // lowpwr_int_ToHiPwrDown
                    task_fsm.to_state(&utils::cfpmsa::fsm::state_HighPowerDown, true);
                } else if (1 == data[1]) { // lowpwr_int_ToTxTurnOff
                    task_fsm.to_state(&utils::cfpmsa::fsm::state_TxTurnOff, true);
                } else if (2 == data[1]) {  //fault_int
                    task_fsm.to_state(&utils::cfpmsa::fsm::state_Fault, true);
                }

                sys_msa.DISABLE_POLLING(false);
                sys_msa.DISABLE_PM(false);
            } // 
            if (SET_ALM_PIN_ACTION == data[0]) {
                app::vio::DIO pin(app::vio::DIO::ID::PRG_ALRM1);
                pin.state(data[1] == 1 ? app::vio::DIO::State::HIGH : app::vio::DIO::State::LOW);
            }
            #if HAS_ODCC
            if (UPDATE_OP_TIME_ACTION == data[0]) {
                sys_odcc.update_module_operation_time();
            }
            #endif
            #if HAS_WDT_BREATH
            if (BREATH_TRIGGER_ACTION == data[0]) {
                _breath_ticks++;
            }            
            #endif
            if (UPDATE_ALRM_TEMP_TIME_ACTION == data[0]) {
                sys_ddm.update_module_alarm_temp_time();
            }
            #if MDIO_TIMING_OPTIMIZE
            if (LOOKUP_CB_ACTION == data[0]) {
                uint16_t addr = data[1];
                uint16_t val = data[2];
                uint16_t oldVal = data[3];
                if (app::msa::lookup_regCb_only(addr, val, oldVal)) {
                    task_dip.write(addr, val, oldVal);
                }
            }
            #endif
        }
    }
}

// PIN_DIP::PIN_DIP() : _mq{1, 8, nullptr} {
// }
PIN_DIP::PIN_DIP() : utils::ActiveObject{"PDIP", osPriorityHigh1, PIN_DIP_STACKSIZE}, _mq{1, 8, nullptr} {
}
} // namespace msa
} // namespace app
