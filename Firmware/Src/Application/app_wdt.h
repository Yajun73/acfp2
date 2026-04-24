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

