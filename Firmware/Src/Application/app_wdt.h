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
#pragma once

#include <cstddef>
#include "util_ao.h"
#include <WdtLib.h>

#define WDT_EN 1

namespace app {
namespace wdt {

// constexpr int TRIGGER_SWT_NO_BREATH_COUNT = 3;
class WDT : public utils::ActiveObject {//performance monitor
  public:
      WDT();
      ~WDT() = default;


      void WdtEnable(bool en) { WdtGo(en);   }
      void WdtLoad(uint16_t val) { WdtLd(val); }
      void WdtReload() { WdtRefresh(); } 

      void init(); 
      void wdg_enable(bool en) { 
        _wdg_en = en;  
      }
      bool wdg_enable() { return _wdg_en; }    

      void wdg_feed_enable(bool en) { 
        _wdg_feed_en = en;  
      }
      bool wdg_feed_enable() { return _wdg_feed_en; }   

      void delay(uint16_t val) { _delay = val; } 
      void task_check_en(uint8_t val) { _task_check_en = val; }

  private:
      static constexpr int WDT_STACKSIZE = 1024;
      void spin(void);
      uint16_t _breath_ticks;
      bool _wdg_en;
      bool _wdg_feed_en;
      uint16_t _delay; // 10s feed interval
      uint16_t _time_out; //30s feed max interval
      uint16_t _task_check_en;
      uint32_t _tasks_breath_ticks[16];
      uint8_t _no_breath_count[16];

          
};



}  // namespace wdt
}  // namespace app

extern app::wdt::WDT wdt_task;

