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
#include "app_wdt.h"
#include "util_rtos.h"
#include "prj_common.h"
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
#include "util_fsm.h"
#include "util_apc.h"
#include "util_trace_tone.h"
#include "app_cdb.h"
#elif defined(MCU_ABC)
#include "app_debug.h"
#include "bd_cdmdrv.h"
#include "bd_ad5668.h"
#include "util_abc.h"
#endif

namespace app {
namespace wdt {



WDT_SETUP_t gWdtSetup = 
{
    .load = 0xFFFF, 
    .stopWhenSleep = 0,  //keep counting when CPU sleep 
    .intEn = 0, //reset when WDT reach 0
    .mode = ENUM_WDT_CON_MDE_PERIODIC, //reload value when reach 0, useful in interrupt mode
    .clkDiv2En = 0,
    .prescale = ENUM_WDT_CON_PRE_DIV256,
    .windowEn = 0, //window feature disabled
    .windowMinLoad = 0,
};

#if defined(MCU_MAIN) 
WDT::WDT()
   :utils::ActiveObject{"WDT", osPriorityHigh1, WDT_STACKSIZE} {
    _breath_ticks = 0;
    _wdg_en = true;
    _wdg_feed_en = true;
    _delay = 5; // 5/10s feed interval
    _time_out = 20; //20/30s feed max interval limit
    _task_check_en = 0x3f7; //all enable:0b11111111111(0x7ff), dis fsm&pdip: 0b01111110111(0x3f7)
    _tasks_breath_ticks[16] = {0};
    _no_breath_count[16] = {0}; 
   }

void WDT::init() {
    // _time_out = sys_msa.internal_read(0xD818);  
    // _delay = sys_msa.internal_read(0xD819);     //feed interval
    // #if WDT_EN
    // _wdg_en = (sys_msa.internal_read(0xD81A) & 0x01) ? true:false;
    // #else
    // _wdg_en = false;
    // #endif
    // _wdg_feed_en = (sys_msa.internal_read(0xD81A) & 0x02) ? true:false;
    // _task_check_en = sys_msa.internal_read(0xD81B);

    WdtSetup(&gWdtSetup);    
    WdtLoad(_time_out * 125); // 125 = 1/(1/32/1000*256), 32k,256div   
    WdtEnable(_wdg_en);   
}
void WDT::spin() {
    utils::debug::printf("WDT Start.\n");
    // vTaskDelay(10); //wait other task breath
    while (true) {  
        vTaskDelay((uint32_t)(_delay * 1000));   
        if (_wdg_feed_en) {
            WdtReload(); // feed watchdog 
        }

        if (_task_check_en) {    
            uint8_t index = _breath_ticks % 11;  
            uint16_t ticks = 0;
            if (task_fsm.is_Steady()) {
                switch(index) {
                    case 0: { //  polling task
                        ticks = task_polling.breath_ticks();
                    } break;
                    case 1: { //  polling_slow task
                        ticks = task_polling_slow.breath_ticks();
                    } break;
                    case 2: { // PM task
                        ticks = task_pm.breath_ticks();
                        if(_task_check_en & (1<<(index+1))) {
                            task_fsm.breath_trigger(); // trigger breath for next checking task
                        }
                    } break;
                    case 3: { // FSM task
                        ticks = task_fsm.breath_ticks();
                    } break;
                    case 4: { // APC task
                        ticks = apc.breath_ticks();
                    } break;
                    case 5: { // APC-SOA task
                        ticks = apc_soa.breath_ticks();
                    } break;
                    case 6: { // TEC task
                        ticks = oc_cdm.tec.breath_ticks();
                    } break;
                    case 7: { // DIP task
                        ticks = task_dip.breath_ticks();
                    } break;
                    case 8: { // DDB task
                        ticks = sys_ddbg.breath_ticks();
                    } break;
                    case 9: { // CDB task
                        ticks = sys_cdb.breath_ticks();
                        if(_task_check_en & (1<<(index+1))) {
                            pin_dip.breath_trigger(); // trigger breath for next checking task
                        }
                    } break;
                    case 10: { // PDIP task
                        ticks = pin_dip.breath_ticks();
                    } break;
                    default: break;
                    
                }
                if(index ==2) {
                    _task_check_en &= ~(1<<2);
                    _task_check_en |= (pm_timer.is_enable()<<2);
                }
                if(_task_check_en & (1<<index)) {
                    if(ticks != _tasks_breath_ticks[index]) {
                        _no_breath_count[index] = 0;
                    } else {
                        if(++(_no_breath_count[index]) >= 4) {  //breath timeout: 4*11*_delay(s) = 220s
                            // software reset
                            sys_msa.internal_write_bit(0x9223, index, 1); //record reset
                            NVIC_SystemReset();  //hitless reset
                        }    
                    }
                    _tasks_breath_ticks[index] = ticks;
                }
            }      
        }
        _breath_ticks++;
        if(_breath_ticks >=11) {
            _breath_ticks = 0;
        }       
              
    }
}
#elif defined(MCU_ABC)
WDT::WDT()
//    : utils::ActiveObject{"WDT", osPriorityHigh, WDT_STACKSIZE} {WdtSetup(&gWdtSetup);}
   :utils::ActiveObject{"WDT", osPriorityHigh1, WDT_STACKSIZE} {
    _breath_ticks = 0;
    _wdg_en = true;
    _wdg_feed_en = true;
    _delay = 5; // 5/10s feed interval
    _time_out = 20; //20/30s feed max interval
    _task_check_en = 0x7; //0b111
    _tasks_breath_ticks[16] = {0};
    _no_breath_count[16] = {0}; 
   }

void WDT::init() {
    // _wdg_en = true;
    // _wdg_feed_en = true;
    // _task_check_en = 0b11; // enable ABC_CTRL/ABC_POLL task monitoring

    WdtSetup(&gWdtSetup);    
    WdtLoad(_time_out * 125); // 125 = 1/(1/32/1000*256)   
    WdtEnable(_wdg_en);   
}
void WDT::spin() {
    // vTaskDelay(10); //wait other task breath
    while (true) {   
        vTaskDelay((uint32_t)(_delay * 1000));  
        if (_wdg_feed_en) {
            WdtReload(); // feed watchdog 
        }
        if (_task_check_en) {  
            uint8_t index = _breath_ticks % 11;  
            uint16_t ticks = 0;
            
            switch(index) {
                case 0: { //  ABC_CTRL task
                    ticks = abc_control.breath_ticks();
                } break;
                case 1: { //  ABC_POLL task
                    ticks = abc_polling.breath_ticks();
                } break;
                case 2: { // DDB task
                    ticks = sys_ddbg.breath_ticks();
                } break;
                default: break;
            }
            if(_task_check_en & (1<<index)) {
                if(ticks != _tasks_breath_ticks[index]) {
                    _no_breath_count[index] = 0;
                } else {
                    if(++(_no_breath_count[index]) >= 4) { //breath timeout: 4*11*_delay(s) = 220s
                        // software reset
                        abc_polling.write_bit_msa(0x922A, index, 1);
                        NVIC_SystemReset();
                    }    
                }
                _tasks_breath_ticks[index] = ticks;
            }
   
        }
        _breath_ticks++;
        if(_breath_ticks >=11) {
            _breath_ticks = 0;
        }      
              
    }
}
#endif


}  // namespace wdt
}  // namespace app

