#pragma once

#include "app_vio.h"
#include "mcu_gpio.h"
#include "util_ao.h"
#include "util_debug.h"
#include <stdint.h>

namespace app {
namespace msa {

class PM : public utils::ActiveObject { //PM TICK
  public:
    static constexpr uint32_t pm_int = 0x00000002UL;
    PM();
    inline __attribute__((always_inline)) uint32_t pm_int_set() {
        uint32_t val = pm_int;
        return _mq.put(&val, 0, 0);
    }
    uint16_t breath_ticks(void) { return _breath_ticks; }

  private:
    void spin(void);
    static constexpr int PM_STACKSIZE = 8 * 256;
    utils::rtos::message_queue _mq;
    uint16_t _breath_ticks = 0;
};

class PMTimer {
  public:
    PMTimer();
    void enable();
    bool is_enable() {return _enable;}
    void disable();
    void isr(void);
    void interval(uint8_t val);
    uint8_t interval();
    uint16_t count = 0;
    // uint32_t total_seconds;
    mcu::gpio::Pin _clk_sec;
    bool _enable;
};

} // namespace msa
} // namespace app

extern app::msa::PM task_pm;
extern app::msa::PMTimer pm_timer;
