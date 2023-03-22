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
#include "app_odcc.h"

#if defined(MCU_MAIN) 
#include "app_ddm.h"
#include "app_debug.h"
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

#if TIMING_DEBUG
static uint64_t pm_ticks_used;
#endif

void PM::spin() {

#ifdef DEBUG
    utils::debug::printf("PM enter.\n");
    static utils::debug::Profiling p;
#endif
    utils::rtos::thread::threadStartReleaseMutex();
    uint64_t epoch = epoch = ::sys_hrc.current();
    uint64_t span;
    uint32_t flags;

    while (true) {
        if (osOK == _mq.get(&flags, nullptr, osWaitForever)) {
            _breath_ticks ++;
            switch (flags) {
            case pm_int:
                if (task_fsm.is_Ready() && !sys_msa.DISABLE_PM()) {
                    #if TIMING_DEBUG
                    uint64_t tick_start = sys_hrc.current();
                    #endif
                    sys_msa.stat_pm_over_interval();
                                        
                    if (ec::dsp::dsp_is_ready()) {
                        dsp_canopus.TriggerMonitors(); // manual trigger
#ifdef HAS_DSP_DELAY                        
                        utils::rtos::delay(200); // DSP_DELAY
#endif                        
                    }

                    #ifdef STRESS_TEST
                    #warning "stress-test"
                    // fill_ph_dac();
                    // sys_msa.prgAlrm_process();
                    if(itla.is_power_on()) {
                        itla.refreshRegister();
                    }
                    continue;
                    #endif

                    MSA::internal_write_bit(0xB01D, 2, 0); // clear complete status
                    sys_msa.val_b01d.bit.pmIntervalComplete_RO = 0;
                    #ifdef DEBUG
                        p.start();
                    #endif
                    // sys_msa.performance_monitoring();
                    sys_ddm.PerformanceMonitor();
                    sys_ddm.TestPatternStat();
                    #ifdef DEBUG
                        p.end(10, 0x9ce4, 0x9ce5); //551~558ms
                    #endif

                    MSA::set_status_latch_bit(0xB01D, 2, 0xB023, 2, 1, false);

                    sys_msa.val_b01d.bit.pmIntervalComplete_RO = 1;
                    sys_msa.val_b023.bit.pmIntervalCompleteLatch_RO = 1; 

                    #ifdef DEBUG
                    static uint64_t pm_last_time = 0;
                    static uint32_t pm_count = 0;
                    app::msa::print_loop_time(&pm_last_time, &pm_count, "pm", 60);
                    #endif
                    #if TIMING_DEBUG
                    pm_ticks_used = sys_hrc.gettime_diff(tick_start);
                    #endif
                }
                break;
            }
        }
    }
}

PM::PM() : utils::ActiveObject{"PM", osPriorityBelowNormal, PM_STACKSIZE}, _mq{1, 4, nullptr} {
}

PMTimer::PMTimer() : _clk_sec{mcu::gpio::ID::CLK_SEC} {
    GptLd(pADI_GPT1, 2441); //2441: 1s, 12207: 5s
    GptCfg(pADI_GPT1, ENUM_TMR_CON_CLK_PCLK0, ENUM_TMR_CON_PRE_DIV32768,
        BITM_TMR_CON_MOD | BITM_TMR_CON_ENABLE);
    // NVIC_SetPriority(GPT1_IRQn, 5);
    _enable = false;
}

void PMTimer::enable() {
    NVIC_EnableIRQ(GPT1_IRQn);
    count = 0;
    _enable = true;
}

void PMTimer::disable() {
    NVIC_DisableIRQ(GPT1_IRQn);
    _enable = false;
}

void PMTimer::isr(void) {
    uint64_t t;
#if HAS_ODCC
    #if 0
    if (total_seconds >= 24 * 3600) {
        total_seconds = 0;
        pin_dip.update_operation_time();
    }
    #endif

#endif    
    if (count % (sys_msa.pmInterval + 1) == 0) {
        task_pm.pm_int_set();
    }
    count++;
    // total_seconds ++;
}

//void PMTimer::interval(uint8_t val) {
//}

//uint8_t PMTimer::interval() {
//}

} // namespace msa
} // namespace app

extern "C" {
void GP_Tmr1_Int_Handler(void) {
    pm_timer.isr();
}
}
